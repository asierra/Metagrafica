/*
       File:  PDFDisplay.cpp
              PDF output backend using libharu (vendored).
MetaGrafica:  Human descriptive language to generate publication quality
              graphics.
     Author:  Alejandro Aguilar Sierra, UNAM
*/
#include "PDFDisplay.h"
#include "markers.h"
#include "brace.h"    // braceSegments/bracePlaced: geometría de la llave, única para los tres
#include "font_lmmath_ttf.h"   // Latin Modern Math subset (g_lmmath_ttf / _len)
#include "font_nimbus_ttf.h"   // Nimbus Roman ×4 (subset CP1252), en lugar de Times-*
#include "hpdf_font.h"         // HPDF_Dict y HPDF_Stream, para la tabla ToUnicode
#include "text_parser.h"       // cmmiUnicode(): byte cmmi -> Unicode
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using std::string;

static void hpdf_error_handler(HPDF_STATUS error_no, HPDF_STATUS detail_no, void *user) {
  // No poder abrir la salida es error del USUARIO, no de libharu: mismo mensaje
  // que EPS y SVG. libharu pasa el errno como detalle (hpdf_streams.c, fuera de
  // Windows CE), y `user` es el filename que le dio start(). Antes salía como
  // «Error de libharu 0x1017 (detalle 0x0002)».
  if (error_no == HPDF_FILE_OPEN_ERROR && user)
    abortOutputOpen(*static_cast<const std::string *>(user), (int)detail_no);
  // El primer error deja el documento inválido: todo lo posterior falla en
  // cascada (0x1025 INVALID_DOCUMENT). No tiene sentido continuar, así que
  // abortamos de inmediato con el error real en vez de inundar la salida.
  fprintf(stderr, "Error de libharu 0x%04X (detalle 0x%04X): "
                  "no se puede generar el PDF.\n",
          (unsigned)error_no, (unsigned)detail_no);
  exit(EXIT_FAILURE);
}

/* Descompone un entero RGB empaquetado en componentes [0,1]. */
static void int2rgb(int c, double &r, double &g, double &b) {
  b = (c & 0xff) / 255.0f;
  g = ((c >> 8)  & 0xff) / 255.0f;
  r = ((c >> 16) & 0xff) / 255.0f;
}

/*
  Aproxima un arco elíptico (o circular) con segmentos cúbicos de Bézier.
  Funciona para cualquier dirección (barrido positivo = CCW, negativo = CW)
  y para elipses con rx != ry.
*/
// continuePath: si YA hay un path abierto, el arco se une a el con un LineTo en
// vez de abrir un subpath nuevo con MoveTo. Es la semantica del operador `arc` de
// PostScript, que EPS hereda gratis y aqui hay que reproducir a mano porque PDF no
// tiene arcos (se aproximan con beziers).
//
// No es cosmetico: en un `compound` (§9.4) el ClosePath del recorte cierra el
// ULTIMO subpath. Con el arco separado, cerraba el arco por su propio hueco — en
// fig2-1 eso tapaba con una recta la entrada del cuerpo negro, que es justo el
// hueco que la figura ilustra. Con el arco unido, el cierre va del final del arco
// al inicio de la polilinea, como en EPS.
//
// Recibe el MARCO de la elipse imagen (centro + semidiámetros conjugados, §4.5):
// el arco se calcula sobre el CÍRCULO unitario y cada punto de control se mapea
// con P(a,b) = C + u·a + v·b. Como las Béziers son invariantes afines, eso es
// exacto para rotación, reflejo, escala anisótropa y shear — sin decidir ejes ni
// ángulos, que es de donde salían los bugs de los otros dos backends.
static void arc_bezier(HPDF_Page page,
                       double Cx, double Cy, double ux, double uy, double vx, double vy,
                       double startDeg, double endDeg, bool continuePath = false) {
  const double PI = (double)M_PI;
  double startRad = startDeg * PI / 180.0;
  double endRad   = endDeg   * PI / 180.0;
  double sweep    = endRad - startRad;

  int numSegs = (int)ceil(fabs(sweep) / (PI * 0.5));
  if (numSegs < 1) numSegs = 1;
  double segSweep = sweep / numSegs;
  double alpha = (4.0 / 3.0) * tan(segSweep / 4.0);

  auto map = [&](double a, double b, double &px, double &py) {
    px = Cx + ux * a + vx * b;
    py = Cy + uy * a + vy * b;
  };

  double t = startRad;
  double ax = cos(t), ay = sin(t);
  double px, py;
  map(ax, ay, px, py);
  if (continuePath) HPDF_Page_LineTo(page, px, py);
  else              HPDF_Page_MoveTo(page, px, py);

  // Barrido CERO: el arco no dibuja nada, pero SÍ deja la pluma en su punto de
  // inicio — es lo que hacen los otros dos backends (PostScript `arc` con
  // start==end añade el punto; SVG omite el comando `A` de extremos idénticos y
  // conserva el `M`/`L`). El punto tiene que emitirse ANTES de salir: sin él el
  // path queda vacío y el `Stroke` de quien llama aborta con INVALID_GMODE
  // (0x1051), o sea que un arco degenerado tumbaba el PDF entero. Y no es un caso
  // exótico: es la salida natural de recortar un arco por visibilidad, que
  // significa «no se ve nada», un resultado legítimo y no un error del autor.
  if (sweep == 0.0) return;

  for (int i = 0; i < numSegs; i++) {
    double tn = t + segSweep;
    double bx = cos(tn), by = sin(tn);
    double p1x, p1y, p2x, p2y, p3x, p3y;
    map(ax - alpha * ay, ay + alpha * ax, p1x, p1y);
    map(bx + alpha * by, by - alpha * bx, p2x, p2y);
    map(bx, by, p3x, p3y);
    HPDF_Page_CurveTo(page, p1x, p1y, p2x, p2y, p3x, p3y);
    t = tn; ax = bx; ay = by;
  }
}

/* ------------------------------------------------------------------ */

PDFDisplay::PDFDisplay(string f) : filename(f) {
  dvx = 10;
  dvy = 10;
}

void PDFDisplay::start() {
  // Escala y tamaño de página exactos (§3.2), sin el +0.5 de V1.
  dvx = dvx * cm_to_point;
  dvy = dvy * cm_to_point;

  pdf  = HPDF_New(hpdf_error_handler, &filename);
  // Flujos comprimidos (FlateDecode): contenido de página, fuente embebida y su
  // CIDToGIDMap. Sin esto una figura pesaba ~10× más (el mapa de LM Math son
  // 128 KB casi todo ceros). ⚠️ Antes de AddPage: la página toma el filtro al
  // crearse. La Capa 3 de test/run.sh lee una copia inflada (tools/pdfinflate.py).
  HPDF_SetCompressionMode(pdf, HPDF_COMP_ALL);
  page = HPDF_AddPage(pdf);
  HPDF_Page_SetWidth(page,  dvx);
  HPDF_Page_SetHeight(page, dvy);

  // Embeber Latin Modern Math (subset griego, vendorizado) y habilitar la ruta
  // Unicode: el griego del modo matemático se dibuja por su codepoint Unicode con
  // esta fuente Computer Modern, igual en cualquier host y coherente con EPS/SVG.
  HPDF_UseUTFEncodings(pdf);
  lmmath_face = HPDF_LoadTTFontFromMemory(pdf, g_lmmath_ttf, g_lmmath_ttf_len, HPDF_TRUE);
  if (!lmmath_face)
    fprintf(stderr, "Advertencia: no se pudo cargar Latin Modern Math vendorizado\n");

  // Semilla mundo→dispositivo (§3.1): isométrica por default, en la base.
  pushWorldMatrix();
}

void PDFDisplay::end() {
  HPDF_SaveToFile(pdf, filename.c_str());
  HPDF_Free(pdf);
  pdf  = nullptr;
  page = nullptr;
}

/* ------------------------------------------------------------------ */
/* Colores                                                              */
/* Deben llamarse en PAGE_DESCRIPTION, nunca en PATH_OBJECT.           */
/* ------------------------------------------------------------------ */

void PDFDisplay::applyFillColor() {
  if (dspstate.fillcolor > 0) {
    double r, g, b;
    int2rgb(dspstate.fillcolor, r, g, b);
    HPDF_Page_SetRGBFill(page, r, g, b);
  } else {
    HPDF_Page_SetGrayFill(page, dspstate.fillgray);
  }
}

void PDFDisplay::applyStrokeColor() {
  if (dspstate.linecolor > 0) {
    double r, g, b;
    int2rgb(dspstate.linecolor, r, g, b);
    HPDF_Page_SetRGBStroke(page, r, g, b);
  } else {
    HPDF_Page_SetGrayStroke(page, dspstate.linegray);
  }
}

/* Aplica fill y stroke color antes de iniciar un path. */
void PDFDisplay::prepareDraw() {
  if (dspstate.fill) applyFillColor();
  applyStrokeColor();
}

/* Abre un GSave (una sola vez por path) cuando el relleno es con patrón. Debe
   invocarse en PAGE_DESCRIPTION, antes de construir el path: libharu no permite
   GSave en PATH_OBJECT y, a diferencia de PostScript, q/Q no preservan el path
   actual, así que el recorte debe quedar contenido entre GSave/GRestore que
   envuelven toda la construcción del path. */
void PDFDisplay::ensurePatternGSave() {
  if (dspstate.fill && (!dspstate.hatch.empty() || !dspstate.gradient.empty()) && !clip_pending) {
    HPDF_Page_GSave(page);
    clip_pending = true;
  }
}

/* Recorta al path actual y lo rellena con líneas de tramado. Asume el path ya
   construido (PATH_OBJECT) y el GSave abierto por ensurePatternGSave().
   Reproduce el enfoque del EPS (clip + líneas) porque libharu no expone
   patrones de mosaico nativos. Usa el operador W (clip), que no consume el
   path: W S dibuja el contorno y fija el recorte (outlinefill); W n solo
   recorta. Las líneas cubren todo el bbox y el recorte las limita a la forma. */
void PDFDisplay::hatchCurrentPath() {
  HPDF_Page_ClosePath(page);
  HPDF_Page_Clip(page);
  if (dspstate.outlinefill)
    HPDF_Page_Stroke(page);   // W S: contorno (color de línea) + recorte
  else
    HPDF_Page_EndPath(page);  // W n: solo recorte

  // Las líneas de tramado son trazos: se pintan con el color de relleno.
  if (dspstate.fillcolor > 0) {
    double r, g, b;
    int2rgb(dspstate.fillcolor, r, g, b);
    HPDF_Page_SetRGBStroke(page, r, g, b);
  } else {
    HPDF_Page_SetGrayStroke(page, dspstate.fillgray);
  }

  const FillPattern &fp = dspstate.hatch;
  double cx = (xmin + xmax) / 2, cy = (ymin + ymax) / 2;
  double ddx = xmax - xmin, ddy = ymax - ymin;
  double D = sqrtf(ddx * ddx + ddy * ddy);  // diagonal: cubre el bbox a cualquier ángulo
  if (D <= 0) D = 1;
  for (const HatchLine &h : fp) {
    if (h.gap <= 0) continue;
    // Dirección visual de las líneas = 90 - ángulo, misma semántica que el
    // prólogo hatch* del EPS (0=vertical, 90=horizontal, 45/135 diagonales).
    double th = (90.0f - h.angle) * (double)M_PI / 180.0f;
    double ux = cosf(th), uy = sinf(th);   // a lo largo de la línea
    double px = -uy, py = ux;              // perpendicular: paso entre líneas
    int N = (int)(D / (2 * h.gap)) + 1;
    for (int k = -N; k <= N; k++) {
      double ox = cx + k * h.gap * px, oy = cy + k * h.gap * py;
      HPDF_Page_MoveTo(page, ox - (D / 2) * ux, oy - (D / 2) * uy);
      HPDF_Page_LineTo(page, ox + (D / 2) * ux, oy + (D / 2) * uy);
    }
  }
  HPDF_Page_Stroke(page);
}

/* §4.14: recorta al path actual y lo rellena con el degradado vigente.

   ⚠️ POR MALLA DE TRIÁNGULOS, y no por el sombreado axial del estándar, porque
   libharu SOLO implementa el tipo 4 (HPDF_SHADING_FREE_FORM_TRIANGLE_MESH; su
   propio header dice «the only defined option»). No expone los tipos 2 (axial)
   ni 3 (radial). Para un degradado LINEAL da igual el resultado —un tramo entre
   dos paradas es exactamente un cuadrilátero con interpolación de Gouraud, que
   es lineal en el plano—, y por eso este backend no pierde nada. Es la razón
   técnica, no estética, por la que el degradado RADIAL está diferido: ese sí
   habría que aproximarlo con un abanico de triángulos.

   Cada tramo entre paradas consecutivas es un cuadrilátero (dos triángulos) que
   cruza el eje de lado a lado; el recorte lo limita a la forma real. Los dos
   cuadriláteros PLANOS de los extremos reproducen el `/Extend [true true]` del
   EPS, que el tipo 4 no tiene: sin ellos, un redondeo en el borde dejaría una
   franja sin pintar. */
void PDFDisplay::gradientCurrentPath() {
  const std::vector<GradientStop> &st = dspstate.gradient.stops;
  if (st.size() < 2) return;

  HPDF_Page_ClosePath(page);
  HPDF_Page_Clip(page);
  if (dspstate.outlinefill)
    HPDF_Page_Stroke(page);   // W S: contorno (color de línea) + recorte
  else
    HPDF_Page_EndPath(page);  // W n: solo recorte

  double x0, y0, x1, y1;
  gradientAxis(x0, y0, x1, y1);
  const double ax = x1 - x0, ay = y1 - y0;
  const double len = sqrt(ax * ax + ay * ay);
  if (len <= 0) return;
  const double ux = ax / len, uy = ay / len;   // a lo largo del eje
  // Semiancho perpendicular: la diagonal del bbox cubre la forma a cualquier
  // ángulo con holgura, y el recorte se encarga del resto.
  const double ddx = xmax - xmin, ddy = ymax - ymin;
  const double H = sqrt(ddx * ddx + ddy * ddy) + 1.0;
  const double px = -uy * H, py = ux * H;

  struct Vtx { double x, y; int color; };
  std::vector<Vtx> vs;
  // Un cuadrilátero = dos triángulos independientes (bandera 0 en cada vértice:
  // el tipo 4 arranca triángulo nuevo con cada vértice sin conexión).
  auto quad = [&](double ta, int ca, double tb, int cb) {
    const double Ax = x0 + ax * ta, Ay = y0 + ay * ta;
    const double Bx = x0 + ax * tb, By = y0 + ay * tb;
    vs.push_back({Ax - px, Ay - py, ca});
    vs.push_back({Ax + px, Ay + py, ca});
    vs.push_back({Bx + px, By + py, cb});
    vs.push_back({Ax - px, Ay - py, ca});
    vs.push_back({Bx + px, By + py, cb});
    vs.push_back({Bx - px, By - py, cb});
  };

  const double ext = (H + len) / len;             // cuánto sobresalir, en unidades de t
  quad(-ext, st.front().color, 0.0, st.front().color);          // /Extend inicial
  for (size_t i = 0; i + 1 < st.size(); i++)
    quad(st[i].at, st[i].color, st[i + 1].at, st[i + 1].color);
  quad(1.0, st.back().color, 1.0 + ext, st.back().color);       // /Extend final

  // ⚠️ El bbox del sombreado se calcula sobre los VÉRTICES YA CONSTRUIDOS, no
  // sobre el bbox del path. El tipo 4 codifica cada coordenada como entero de 32
  // bits contra el rango de /Decode, y una coordenada FUERA de ese rango no se
  // recorta: ENVUELVE. Los cuadriláteros de /Extend, que por definición se salen
  // de la forma, reaparecían por el otro lado encima de la figura y la pintaban
  // plana del color del extremo — el degradado entero se veía de un solo color.
  double bx0 = vs[0].x, bx1 = vs[0].x, by0 = vs[0].y, by1 = vs[0].y;
  for (const Vtx &v : vs) {
    if (v.x < bx0) bx0 = v.x;
    if (v.x > bx1) bx1 = v.x;
    if (v.y < by0) by0 = v.y;
    if (v.y > by1) by1 = v.y;
  }

  HPDF_Shading sh = HPDF_Shading_New(pdf, HPDF_SHADING_FREE_FORM_TRIANGLE_MESH,
                                     HPDF_CS_DEVICE_RGB,
                                     (HPDF_REAL)bx0, (HPDF_REAL)bx1,
                                     (HPDF_REAL)by0, (HPDF_REAL)by1);
  if (!sh) return;
  for (const Vtx &v : vs)
    HPDF_Shading_AddVertexRGB(sh, HPDF_FREE_FORM_TRI_MESH_EDGEFLAG_NO_CONNECTION,
                              (HPDF_REAL)v.x, (HPDF_REAL)v.y,
                              (HPDF_UINT8)((v.color >> 16) & 0xff),
                              (HPDF_UINT8)((v.color >> 8) & 0xff),
                              (HPDF_UINT8)(v.color & 0xff));

  HPDF_Page_SetShading(page, sh);
}

/* ------------------------------------------------------------------ */
/* Estado gráfico                                                       */
/* ------------------------------------------------------------------ */

void PDFDisplay::save()    { HPDF_Page_GSave(page);    }
void PDFDisplay::restore() { HPDF_Page_GRestore(page); }

// Ámbito de estado (§7.1/§7.5): envuelve el ámbito en q/Q (GSave/GRestore) para que
// el estado de dispositivo emitido dentro (SetLineWidth/SetDash/color/fuente) se
// restaure al salir, igual que en EPS. Sin esto un `line_width=`/`dash=` por-primitiva
// se filtraría al exterior. GSave/GRestore son legales aquí: GS_PUSHSTATE/POPSTATE se
// emiten entre primitivas (modo page-description), nunca dentro de un path.
void PDFDisplay::pushDrawState() {
  HPDF_Page_GSave(page);
  Display::pushDrawState();
}

void PDFDisplay::popDrawState() {
  HPDF_Page_GRestore(page);
  Display::popDrawState();
}

// Ver EPSDisplay::plainStroke. Siempre dentro de un GSave/GRestore.
void PDFDisplay::plainStroke() {
  if (dspstate.line_cap != 0)  HPDF_Page_SetLineCap(page, HPDF_BUTT_END);
  if (dspstate.line_join != 0) HPDF_Page_SetLineJoin(page, HPDF_MITER_JOIN);
}

void PDFDisplay::applyDash() {
  const std::vector<double> &d = dspstate.dash_array;
  if (d.empty()) {
    HPDF_Page_SetDash(page, nullptr, 0, 0);
    return;
  }
  std::vector<HPDF_REAL> buf(d.begin(), d.end());
  HPDF_Page_SetDash(page, buf.data(), (HPDF_UINT)buf.size(), 0);
}

void PDFDisplay::applyLineCap() {
  HPDF_Page_SetLineCap(page, (HPDF_LineCap)dspstate.line_cap);
}

void PDFDisplay::applyLineJoin() {
  HPDF_Page_SetLineJoin(page, (HPDF_LineJoin)dspstate.line_join);
}

void PDFDisplay::setLineWidth(double l) {
  dspstate.line_width_pt = l;
  dspstate.line_width_set = true;
  HPDF_Page_SetLineWidth(page, l);
}

void PDFDisplay::setLineColor(int lc) {
  Display::setLineColor(lc);
  applyStrokeColor();
}

/* ------------------------------------------------------------------ */
/* Paths                                                                */
/* ------------------------------------------------------------------ */

void PDFDisplay::moveto_nopath(double x, double y) {
  // Solo actualiza posición para texto; no inicia un path
  // (HPDF_Page_MoveTo pondría la página en PATH_OBJECT, bloqueando BeginText)
  inkPoint(x, y);
  cur_x = x; cur_y = y;
}

void PDFDisplay::moveto(double x, double y) {
  inkPoint(x, y);
  cur_x = x; cur_y = y;
  // En un path abierto el estado gráfico ya se fijó en setOpenPath(); libharu
  // prohíbe cambiarlo en modo path-construction, así que aquí solo se extiende.
  if (!dspstate.openpath) {
    set_limits(x, y, x, y);
    ensurePatternGSave();
    prepareDraw();
  } else
    adjust_limits(x, y, x, y);
  HPDF_Page_MoveTo(page, x, y);
  openpath_empty = false;                   // el path ya tiene punto
}

void PDFDisplay::rmoveto(double x, double y) {
  // Se usa para reposicionar sub/superíndices dentro de una línea de texto.
  // Solo mueve el cursor de texto: HPDF_Page_MoveTo iniciaría un path y el
  // siguiente text() fallaría con GMODE al fijar color de relleno.
  cur_x += x; cur_y += y;
  adjust_limits(cur_x, cur_y, cur_x, cur_y);
}

void PDFDisplay::lineto(double x, double y) {
  inkPoint(x, y);
  cur_x = x; cur_y = y;
  adjust_limits(x, y, x, y);
  HPDF_Page_LineTo(page, x, y);
}

void PDFDisplay::rlineto(double x, double y) {
  cur_x += x; cur_y += y;
  adjust_limits(cur_x, cur_y, cur_x, cur_y);
  HPDF_Page_LineTo(page, cur_x, cur_y);
}

void PDFDisplay::curveto(double x1, double y1, double x2, double y2,
                         double x3, double y3) {
  inkPoint(x1, y1);
  inkPoint(x2, y2);
  inkPoint(x3, y3);
  cur_x = x3; cur_y = y3;
  // El bbox de la curva queda acotado por sus puntos de control.
  adjust_limits(x1, y1, x1, y1);
  adjust_limits(x2, y2, x2, y2);
  adjust_limits(x3, y3, x3, y3);
  HPDF_Page_CurveTo(page, x1, y1, x2, y2, x3, y3);
}

void PDFDisplay::line(double x1, double y1, double x2, double y2) {
  inkPoint(x1, y1);
  inkPoint(x2, y2);
  prepareDraw();
  HPDF_Page_MoveTo(page, x1, y1);
  HPDF_Page_LineTo(page, x2, y2);
  HPDF_Page_Stroke(page);
}

void PDFDisplay::stroke() {
  if (dspstate.openpath) return;
  // Colores ya aplicados por prepareDraw() antes de construir el path.
  // En PDF fill y stroke son colores independientes: se usa FillStroke
  // en lugar del truco gsave/fill/grestore del driver EPS.
  if (dspstate.fill) {
    if (!dspstate.gradient.empty()) {
      gradientCurrentPath();
      if (clip_pending) { HPDF_Page_GRestore(page); clip_pending = false; }
      return;
    }
    if (!dspstate.hatch.empty()) {
      hatchCurrentPath();
      if (clip_pending) { HPDF_Page_GRestore(page); clip_pending = false; }
      return;
    }
    // NO se cierra a mano. El operador B de PDF (FillStroke) equivale a pintar
    // dos veces el mismo path: con f, que cierra los subtrayectos ABIERTOS de
    // forma implicita para rellenar, y con S, que traza el path TAL CUAL. Es
    // exactamente lo que hace EPS con `gsave closepath fill grestore stroke`
    // (grestore devuelve el path de ANTES del closepath, asi que el trazo sale
    // abierto).
    //
    // Con el ClosePath explicito, `outlinefill` contorneaba tambien la CUERDA DE
    // CIERRE: en franck_condon eso pintaba una raya negra a lo largo de cada
    // linea de nivel, que en EPS y SVG no esta. Un GI_POLYGON no se ve afectado
    // porque se cierra por su cuenta en Polyline::draw.
    if (dspstate.outlinefill)
      HPDF_Page_FillStroke(page);
    else
      HPDF_Page_Fill(page);
  } else {
    HPDF_Page_Stroke(page);
  }
}

void PDFDisplay::closepath() {
  if (dspstate.openpath) return;
  HPDF_Page_ClosePath(page);
}

void PDFDisplay::setOpenPath(bool op) {
  Display::setOpenPath(op);
  openpath_empty = op;                       // aún sin punto; el 1er trazo hará MoveTo
  if (op) {
    set_limits(1e10, 1e10, -1e10, -1e10);  // reinicia bbox del path (como EPS)
    // libharu prohíbe cambiar el estado gráfico (color, gsave) en modo
    // path-construction, así que se fija UNA vez aquí, antes de acumular. Las
    // primitivas dentro del path abierto lo omiten (solo extienden el path).
    ensurePatternGSave();
    prepareDraw();
  } else
    stroke();
}

/* ------------------------------------------------------------------ */
/* Primitivos                                                           */
/* ------------------------------------------------------------------ */

void PDFDisplay::rect(double x1, double y1, double x2, double y2) {
  // Las 4 esquinas en coords de mundo, transformadas individualmente: soporta
  // rotación/shear (§4.4). El orden preserva el sentido (esquina invertida refleja).
  double px[4] = {x1, x2, x2, x1};
  double py[4] = {y1, y1, y2, y2};
  for (int i = 0; i < 4; i++)
    inkPoint(px[i], py[i]);
  double minx = px[0], maxx = px[0], miny = py[0], maxy = py[0];
  for (int i = 1; i < 4; i++) {
    if (px[i] < minx) minx = px[i];
    if (px[i] > maxx) maxx = px[i];
    if (py[i] < miny) miny = py[i];
    if (py[i] > maxy) maxy = py[i];
  }
  if (!dspstate.openpath) {
    set_limits(minx, miny, maxx, maxy);
    ensurePatternGSave();
    prepareDraw();
  } else
    adjust_limits(minx, miny, maxx, maxy);
  HPDF_Page_MoveTo(page, px[0], py[0]);
  openpath_empty = false;                   // el path ya tiene punto
  HPDF_Page_LineTo(page, px[1], py[1]);
  HPDF_Page_LineTo(page, px[2], py[2]);
  HPDF_Page_LineTo(page, px[3], py[3]);
  HPDF_Page_ClosePath(page);
  // En un path abierto solo se acumula; el cierre y relleno ocurren en CLPT.
  if (dspstate.openpath) return;
  if (dspstate.fill && !dspstate.gradient.empty()) {
    gradientCurrentPath();
    if (clip_pending) { HPDF_Page_GRestore(page); clip_pending = false; }
  } else if (dspstate.fill && !dspstate.hatch.empty()) {
    hatchCurrentPath();
    if (clip_pending) { HPDF_Page_GRestore(page); clip_pending = false; }
  } else if (dspstate.fill && dspstate.outlinefill)
    HPDF_Page_FillStroke(page);
  else if (dspstate.fill)
    HPDF_Page_Fill(page);
  else
    HPDF_Page_Stroke(page);
}

void PDFDisplay::fracRule(double dy, double len, double lw) {
  // Raya de \frac (plan_frac.md). cur_x/cur_y ya están en coords de dispositivo
  // (variables propias, no las toca GSave/GRestore), así que la pluma se preserva sin
  // más. Se traza con el color de TRAZO = color del texto (linecolor), igual que EPS.
  HPDF_Page_GSave(page);
  HPDF_Page_SetLineWidth(page, lw);
  plainStroke();
  applyStrokeColor();
  HPDF_Page_MoveTo(page, cur_x, cur_y + dy);
  HPDF_Page_LineTo(page, cur_x + len, cur_y + dy);
  HPDF_Page_Stroke(page);
  HPDF_Page_GRestore(page);
}

void PDFDisplay::penSegment(double dx1, double dy1, double dx2, double dy2, double lw) {
  // Como fracRule, con los dos extremos libres y sin tocar la pluma.
  HPDF_Page_GSave(page);
  HPDF_Page_SetLineWidth(page, lw);
  plainStroke();
  applyStrokeColor();
  HPDF_Page_MoveTo(page, cur_x + dx1, cur_y + dy1);
  HPDF_Page_LineTo(page, cur_x + dx2, cur_y + dy2);
  HPDF_Page_Stroke(page);
  HPDF_Page_GRestore(page);
}

void PDFDisplay::arc(double x, double y, double w, double h,
                     double startAng, double endAng) {
  if (h == 0) h = w;
  // continúa el path solo si YA hay un punto: un compound cuyo PRIMER trazo es el
  // arco tiene openpath=true pero ningún cursor todavía, así que hay que abrir con
  // MoveTo (no LineTo) o libharu da INVALID_GMODE.
  const bool continuePath = dspstate.openpath && !openpath_empty;
  openpath_empty = false;

  double Cx, Cy, ux, uy, vx, vy;
  mt.ellipse_frame(x, y, w, h, Cx, Cy, ux, uy, vx, vy);
  noteInk(Cx - hypot(ux, vx), Cy - hypot(uy, vy));
  noteInk(Cx + hypot(ux, vx), Cy + hypot(uy, vy));

  // Bounding box EXACTO de la elipse completa (antes eran las normas de columna,
  // que bajo shear o rotación con escala anisótropa quedaban cortas).
  const double hw = hypot(ux, vx), hh = hypot(uy, vy);
  if (!dspstate.openpath) {
    set_limits(Cx - hw, Cy - hh, Cx + hw, Cy + hh);
    ensurePatternGSave();
    prepareDraw();
  } else
    adjust_limits(Cx - hw, Cy - hh, Cx + hw, Cy + hh);
  arc_bezier(page, Cx, Cy, ux, uy, vx, vy, startAng, endAng, continuePath);
  stroke();
}

void PDFDisplay::dot(double x, double y, double r) {
  // r = RADIO del marcador (§4.6). Relleno (disco) o contorno (círculo abierto)
  // según el estado: dot(r)=disco; dot(r,color=c) sin fill=abierto.
  inkPoint(x, y);
  HPDF_Page_GSave(page);
  if (dspstate.fill) {
    applyFillColor();            // en PAGE_DESCRIPTION, antes del path
    HPDF_Page_Circle(page, x, y, r);
    HPDF_Page_Fill(page);
  } else {
    applyStrokeColor();
    HPDF_Page_SetLineWidth(page, dspstate.line_width_pt);
    HPDF_Page_Circle(page, x, y, r);
    HPDF_Page_Stroke(page);
  }
  HPDF_Page_GRestore(page);
}

void PDFDisplay::marker(double x, double y, const MarkerShape &shape, double size, double dirx, double diry) {
  // Marcadores físicos (§4.11): forma en unidades de dispositivo (size), en cada
  // subtrayecto de markers.h. Orientación: tangente EN MUNDO (dirx,diry)
  // transformada por el marco (dos puntos), ángulo visual en dispositivo (respeta
  // stretch). Rellenable (cuadrado/rombo/flecha) -> Fill; no-rellenable (cruz/x)
  // -> Stroke, igual convención que dot.
  double ax = x, ay = y;
  inkPoint(ax, ay);
  double angle = 0;
  if (dirx != 0 || diry != 0) {
    double bx = x + dirx, by = y + diry;
    mt.transform(bx, by);
    angle = atan2(by - ay, bx - ax);
  }
  double ca = cos(angle), sa = sin(angle);
  bool doFill = shape.fillable && dspstate.fill;
  for (const auto &sub : shape.subpaths) {
    if (sub.empty()) continue;
    HPDF_Page_GSave(page);
    // El color (y el ancho de trazo) se fija en PAGE_DESCRIPTION, ANTES de
    // iniciar el path (MoveTo lo pasa a PATH_OBJECT), igual que dot().
    if (doFill) {
      applyFillColor();
    } else {
      applyStrokeColor();
      HPDF_Page_SetLineWidth(page, dspstate.line_width_pt);
      // Ver SVGDisplay::marker: 5.5 le da punta a la flecha sin sacarle púas a
      // las lengüetas. Va dentro del GSave/GRestore que envuelve cada subtrayecto,
      // así que no se escapa al resto del dibujo.
      HPDF_Page_SetMiterLimit(page, 5.5);
      plainStroke();
    }
    bool first = true;
    for (const auto &u : sub) {
      double dx = ax + size * (u.x * ca - u.y * sa);
      double dy = ay + size * (u.x * sa + u.y * ca);
      if (first) { HPDF_Page_MoveTo(page, dx, dy); first = false; }
      else       HPDF_Page_LineTo(page, dx, dy);
    }
    if (markerSubpathIsLoop(sub)) HPDF_Page_ClosePath(page);
    if (doFill) HPDF_Page_Fill(page);
    else        HPDF_Page_Stroke(page);
    HPDF_Page_GRestore(page);
  }
}

void PDFDisplay::brace(double x0, double y0, double x1, double y1,
                       double depth, double tip) {
  // Ver EPSDisplay::brace: los extremos van a dispositivo y la geometría sale de
  // brace.h, la misma para los tres. Una llave siempre se traza, nunca se rellena.
  double ax = x0, ay = y0, bx = x1, by = y1;
  inkPoint(ax, ay);
  inkPoint(bx, by);
  point st;
  std::vector<BraceSeg> segs = bracePlaced(ax, ay, bx, by, depth, tip, st);
  if (segs.empty())
    return;
  HPDF_Page_GSave(page);
  // Color y ancho ANTES de abrir el path: MoveTo pasa la página a PATH_OBJECT y
  // ahí ya no se admiten (mismo orden que dot() y marker()).
  applyStrokeColor();
  HPDF_Page_SetLineWidth(page, dspstate.line_width_pt);
  HPDF_Page_MoveTo(page, st.x, st.y);
  for (const auto &s : segs) {
    noteInk(s.to.x, s.to.y);
    if (s.curve)
      HPDF_Page_CurveTo(page, s.c1.x, s.c1.y, s.c2.x, s.c2.y, s.to.x, s.to.y);
    else
      HPDF_Page_LineTo(page, s.to.x, s.to.y);
  }
  HPDF_Page_Stroke(page);
  HPDF_Page_GRestore(page);
}

/* ------------------------------------------------------------------ */
/* Texto                                                                */
/* ------------------------------------------------------------------ */

void PDFDisplay::setFontSize(double fz) {
  // ⚠️ NO toques aquí `dspstate.fontFace` (ver el comentario gemelo en
  // EPSDisplay::setFontSize): es la cara AMBIENTE, no un dirty flag del dispositivo, y
  // borrarla dejaba en Times-Roman todo el texto posterior a un cambio de tamaño.
  // Aquí ni siquiera hay nada que forzar: text() fija fuente y tamaño en CADA dibujo
  // (HPDF_Page_SetFontAndSize), leyendo el tamaño vigente.
  if (fz == dspstate.fontSize) return;
  Display::setFontSize(fz);
}

void PDFDisplay::setFontFace(FontFace face) {
  // El estado LÓGICO se fija siempre; el guard que sigue solo evita rehacer el trabajo
  // del dispositivo.
  Display::setFontFace(face);

  // ⚠ El guard va contra `dev_face` (la cara del DISPOSITIVO) y no contra
  // dspstate.fontFace: push/popDrawState restauran dspstate, pero `current_font` es un
  // miembro nuestro y el q/Q de libharu no lo toca, así que al salir de un bloque el
  // estado lógico volvía a la cara de fuera mientras el dispositivo seguía con la de
  // dentro — y el guard, viendo dspstate ya restaurado, NO re-seleccionaba. Efecto:
  // `text("$E$/n(nota)")` sacaba la 2ª línea en itálico math y la dejaba puesta para
  // los textos siguientes (TextBlock::draw sí acota cada renglón con push/pop; el que
  // no cooperaba era este guard). Es la misma familia que el bug de font_size en EPS,
  // resuelto igual: un caché de dispositivo fuera de dspstate.
  if (face == dev_face) return;
  dev_face = face;

  const char* fname    = nullptr;
  const char* encoding = "WinAnsiEncoding";

  switch (face) {
  // FN_SYMBOL: los glifos salen de LM Math por la ruta UTF-8 en text() (P1). Esto
  // es solo el RESPALDO degradado: si el subset vendorizado no cargó (aviso en
  // start()), al menos sale algo con el Symbol base-14 en vez de nada.
  case FN_SYMBOL:            fname = "Symbol";  encoding = nullptr; break;
  case FN_TEX_CMMI:
    // Base latina del math itálico; el griego se resuelve por Unicode en text().
    fname = "Times-Italic";
    break;
  default:
    // Caras de texto: la tabla compartida con EPS (psFontName). Antes este switch
    // olvidaba la Courier negrita itálica, que caía a Times-Roman.
    fname = psFontName(face);
    if (!fname) fname = "Times-Roman";
  }

  cur_fname    = fname;
  cur_enc      = encoding;
  current_font = nullptr;          // se resuelve en textFont(), si llega a usarse
}

HPDF_Font PDFDisplay::textFont() {
  if (!current_font && cur_fname)
    current_font = getFont(cur_fname, cur_enc);
  return current_font;
}

// Las base-14 Times-* no se incrustan nunca (libharu no puede: no trae sus
// programas), y las revistas exigen fuentes incrustadas. Se sustituyen por Nimbus
// Roman, su clon métrico —mismos anchos que las AFM con que mide text.cpp, así que no
// se mueve ninguna caja—, que libharu recorta a los glifos usados al guardar.
HPDF_Font PDFDisplay::getFont(const char* fname, const char* enc) {
  static const struct { const char* base14; const unsigned char* data; unsigned len; }
  nimbus[4] = {
    { "Times-Roman",      g_nimbus_regular_ttf,    g_nimbus_regular_ttf_len    },
    { "Times-Italic",     g_nimbus_italic_ttf,     g_nimbus_italic_ttf_len     },
    { "Times-Bold",       g_nimbus_bold_ttf,       g_nimbus_bold_ttf_len       },
    { "Times-BoldItalic", g_nimbus_bolditalic_ttf, g_nimbus_bolditalic_ttf_len },
  };
  for (int i = 0; i < 4; i++) {
    if (strcmp(fname, nimbus[i].base14) != 0) continue;
    if (!nimbus_face[i])            // un fallo de carga aborta en hpdf_error_handler
      nimbus_face[i] = HPDF_LoadTTFontFromMemory(pdf, nimbus[i].data, nimbus[i].len, HPDF_TRUE);
    return strcmp(enc, "UTF-8") == 0 ? getUnicodeFont(nimbus_face[i])
                                     : HPDF_GetFont(pdf, nimbus_face[i], enc);
  }
  return HPDF_GetFont(pdf, fname, enc);
}

// Una fuente Unicode, con la tabla ToUnicode corregida: es la que consultan copiar y buscar.
// La de libharu usa `begincidrange`, que en una ToUnicode no es válido, así que el lector
// copiaba el código tal cual: bien casi siempre, e invisible en las itálicas matemáticas,
// que se piden por su alias U+E000 (ver utf8 en drawText). Aquí el alias vuelve a su letra.
// El dibujo no depende de esta tabla.
HPDF_Font PDFDisplay::getUnicodeFont(const char *face) {
  HPDF_Font f = HPDF_GetFont(pdf, face, "UTF-8");
  if (!f || !unicode_fonts.insert(f).second) return f;    // ya corregida
  HPDF_Dict tabla = (HPDF_Dict)HPDF_Dict_GetItem(f, "ToUnicode", HPDF_OCLASS_DICT);
  if (!tabla || !tabla->stream) return f;

  // Un rango no puede cruzar de byte alto. Las dos fuentes caen por debajo de U+3000; que no
  // falte ningún símbolo lo comprueba tools/simbolos.py.
  const int altos = 0x30;
  string t = "/CIDInit /ProcSet findresource begin\n12 dict begin\nbegincmap\n"
             "/CIDSystemInfo << /Registry (Adobe) /Ordering (UCS) /Supplement 0 >> def\n"
             "/CMapName /Adobe-Identity-UCS def\n/CMapType 2 def\n"
             "1 begincodespacerange\n<0000> <FFFF>\nendcodespacerange\n";
  t += std::to_string(altos + 1) + " beginbfrange\n";
  for (int h = 0; h < altos; h++) {
    char b[64];
    snprintf(b, sizeof b, "<%02X00> <%02XFF> <%02X00>\n", h, h, h);
    t += b;
  }
  t += "<E000> <E033> <D835DC34>\nendbfrange\n"       // U+1D434…1D467 en UTF-16
       "endcmap\nCMapName currentdict /CMap defineresource pop\nend\nend\n";
  HPDF_MemStream_FreeData(tabla->stream);
  HPDF_Stream_WriteStr(tabla->stream, t.c_str());
  return f;
}

// La Nimbus vigente con la codificación UTF-8 de libharu (la misma que ya usa LM Math):
// es otro objeto de fuente (Type0, con su propio subset), así que solo se crea si un
// texto lo pide. Devuelve nullptr para Helvetica/Courier, que aún no se incrustan.
HPDF_Font PDFDisplay::nimbusUTF8() {
  if (!cur_fname || strncmp(cur_fname, "Times-", 6) != 0) return nullptr;
  return getFont(cur_fname, "UTF-8");
}

void PDFDisplay::text(string s) {
  // Si aún no se fijó NINGUNA fuente (cur_fname null), un `show` no dibuja nada.
  // Pasa cuando el primer texto del documento hereda la cara ambiente (FN_NOFACE)
  // —rótulos de axis/numbers/grid— y nunca se fijó una fuente con `font`: Text::draw
  // omite setFontFace para FN_NOFACE. Fija la cara lógica vigente, o Times-Roman por
  // default (mismo remedio que el guard dev_size<0 de EPSDisplay::text).
  if (!cur_fname)
    setFontFace(dspstate.fontFace != FN_NOFACE ? dspstate.fontFace : FN_TIMES_ROMAN);
  if (!cur_fname) return;

  double size = dspstate.fontSize * relfontsize;

  // FN_TEX_CMMI: el griego se traduce a su codepoint Unicode (cmmiUnicode) y se
  // dibuja con Latin Modern Math por la ruta UTF-8 (mismos glifos CM que EPS/SVG);
  // los latinos (no están en la tabla) caen a Times-Italic como aprox. de math
  // itálico. Un run puede MEZCLAR ambos (p.ej. "\Delta V"): se parte en segmentos
  // homogéneos, cada uno con su fuente, para que el byte griego no caiga en
  // Times-Italic (= ¢) ni el ASCII en LM Math (= .notdef). Igual criterio que EPS/SVG.
  // P1 (2026-07-20): FN_SYMBOL toma la MISMA ruta. Sus bytes salen todos de
  // map_symbol, así que no hay mezcla que partir: se traducen enteros por
  // symbolUnicode() y se dibujan con LM Math.
  struct Seg { HPDF_Font font; string txt; };
  std::vector<Seg> segs;
  // UTF-8 correcto para cualquier codepoint del BMP. Antes se emitían SIEMPRE
  // 3 bytes: para el griego (U+0391..U+03F5, que cabe en 2) eso produce
  // secuencias OVERLONG —inválidas en UTF-8 estricto, aunque libharu las
  // aceptaba—, y con los símbolos habría llegado hasta U+003A. Se corrige de
  // paso; el griego cambia de bytes pero no de píxeles (verificado).
  auto utf8 = [](unsigned int cp) {
    string u;
    // libharu no puede con el plano suplementario: HPDF_UNICODE es de 16 bits y su
    // decodificador convierte en ESPACIO todo lo que pase de U+FFFF. Las letras
    // latinas de math (U+1D434..U+1D467) se piden por su ALIAS en la zona de uso
    // privado, que el subset vendorizado mapea al mismo glifo (font_lmmath_ttf.h).
    // Es lo que hacia que en PDF faltaran las letras de las formulas mientras el
    // griego y los digitos salian bien: esos caben en el BMP.
    if (cp >= 0x1D434 && cp <= 0x1D467) cp = 0xE000 + (cp - 0x1D434);
    if (cp < 0x80) {
      u += (char)cp;
    } else if (cp < 0x800) {
      u += (char)(0xC0 | (cp >> 6));
      u += (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
      u += (char)(0xE0 | (cp >> 12));
      u += (char)(0x80 | ((cp >> 6) & 0x3F));
      u += (char)(0x80 | (cp & 0x3F));
    } else {
      // 4 bytes: el plano de italica matematica (U+1D434/U+1D44E, P2) esta
      // FUERA del BMP, asi que sin esta rama las letras latinas de math se
      // truncarian.
      u += (char)(0xF0 | (cp >> 18));
      u += (char)(0x80 | ((cp >> 12) & 0x3F));
      u += (char)(0x80 | ((cp >> 6) & 0x3F));
      u += (char)(0x80 | (cp & 0x3F));
    }
    return u;
  };
  if (dspstate.fontFace == FN_SYMBOL && lmmath_face) {
    const auto &su = symbolUnicode();
    string u;
    for (unsigned char c : s) {
      auto it = su.find(c);
      u += it != su.end() ? utf8(it->second) : string(1, (char)c);
    }
    segs.push_back({ getUnicodeFont(lmmath_face), u });
  } else if (dspstate.fontFace == FN_TEX_CMMI) {
    const auto &cu = cmmiUnicode();
    // cu incluye ahora las letras ASCII (P2), asi que este predicado significa
    // "esta en LM Math", no solo "es griego".
    auto isGreek = [&](unsigned char c) { return lmmath_face && cu.count(c) > 0; };
    size_t i = 0, n = s.size();
    while (i < n) {
      bool greek = isGreek((unsigned char)s[i]);
      size_t j = i;
      while (j < n && isGreek((unsigned char)s[j]) == greek) j++;
      if (greek) {
        string u;                          // UTF-8 de cada codepoint griego
        for (size_t k = i; k < j; k++)
          u += utf8(cu.at((unsigned char)s[k]));
        segs.push_back({ getUnicodeFont(lmmath_face), u });
      } else {
        segs.push_back({ getFont("Times-Italic", "WinAnsiEncoding"), s.substr(i, j - i) });
      }
      i = j;
    }
  } else {
    // Texto corrido: las RANURAS 1..28 de kExtraTextGlyphs se traducen a su byte
    // en WinAnsiEncoding, que es la codificacion con la que se piden las base-14
    // aqui. CP1252 tiene casi todos esos glifos (comillas, rayas, puntos
    // suspensivos...). Los que no —el signo menos, fraction, dotlessi,
    // Lslash/lslash— van, con las Times, por la ruta UTF-8 de la MISMA Nimbus
    // incrustada, que sí los trae (2026-11-24). Con Helvetica/Courier,
    // que aún se nombran sin incrustar, no hay cómo pedirlos: el menos cae a la raya
    // corta (aprox. habitual, 556 contra 584 de ancho medido) y el resto a espacio.
    // El run va ENTERO por esa ruta, no partido: un trozo aparte sería otro `Tj` y
    // otro BT/ET por cada signo, y el texto dejaría de contarse igual que en EPS y SVG
    // (Capa 3, invariante (a)).
    bool fueraWinAnsi = false;
    for (unsigned char c : s) {
      if (c == 0 || c >= 32) continue;
      const ExtraGlyph *e = extraGlyphForSlot(c);
      if (e && !e->winansi) { fueraWinAnsi = true; break; }
    }
    HPDF_Font utf = fueraWinAnsi ? nimbusUTF8() : nullptr;
    string t;
    for (unsigned char c : s) {
      const ExtraGlyph *e = (c > 0 && c < 32) ? extraGlyphForSlot(c) : nullptr;
      if (utf) {
        // Latin-1 (incluidos los acentos, bytes >= 0xA0) es su propio codepoint.
        t += utf8(e ? e->codepoint : (c > 0 && c < 32 ? ' ' : c));
      } else if (c > 0 && c < 32) {
        if (e && !e->winansi && e->codepoint != 0x2212) {
          // EPS y SVG sí lo dibujan, así que callarlo sería perder una letra solo aquí.
          static bool avisado[32];
          if (!avisado[c])
            fprintf(stderr, "Aviso: el PDF no puede dibujar U+%04X en sans-serif ni monoespaciada; "
                    "queda un espacio. Usa font \"roman\", o SVG o EPS\n", e->codepoint);
          avisado[c] = true;
        }
        t += e && e->winansi ? (char)e->winansi
           : (e && e->codepoint == 0x2212) ? (char)0x96 : ' ';
      } else {
        t += (char)c;
      }
    }
    segs.push_back({ utf ? utf : textFont(), t });
  }

  // El texto debe usar el color de trazo (linecolor), no el fill color de shapes.
  // En PDF modo 0 (fill), SetRGBFill controla el color del texto.
  if (dspstate.linecolor > 0) {
    double r, g, b; int2rgb(dspstate.linecolor, r, g, b);
    HPDF_Page_SetRGBFill(page, r, g, b);
  } else {
    HPDF_Page_SetGrayFill(page, dspstate.linegray);
  }

  // §19: los glifos honran la rotación de la matriz de MUNDO (`rotate 90 text(...)`).
  // Ángulo = dirección del eje x transformado por mt; la pluma (px,py) y el avance
  // van a lo largo de la línea base ROTADA (cos,sin). ang≈0 → cc=1,ss=0 → horizontal.
  double ox = 0, oy = 0, ux = 1, uy = 0;
  mt.transform(ox, oy); mt.transform(ux, uy);
  double ang = atan2(uy - oy, ux - ox);
  double cc = cos(ang), ss = sin(ang);

  // Dibuja los segmentos en secuencia, avanzando la pluma por la línea base. La
  // alineación center/right se aplica por-segmento (multi-run centrado ya era
  // aproximado; caso raro).
  for (const Seg &seg : segs) {
    HPDF_Page_SetFontAndSize(page, seg.font, size);
    double tw = HPDF_Page_TextWidth(page, seg.txt.c_str());
    double off = 0;
    if (dspstate.text_align == 1)      off = -tw / 2.0f;
    else if (dspstate.text_align == 2) off = -tw;
    double px = cur_x + off * cc, py = cur_y + off * ss;   // inicio sobre la base rotada
    HPDF_Page_BeginText(page);
    HPDF_Page_SetTextMatrix(page, cc, ss, -ss, cc, px, py);
    HPDF_Page_ShowText(page, seg.txt.c_str());
    HPDF_Page_EndText(page);
    cur_x = px + tw * cc;                   // avanza por la línea base
    cur_y = py + tw * ss;
  }

  // Restaurar fill color para shapes posteriores
  applyFillColor();
}

/* ------------------------------------------------------------------ */
/* Transformaciones                                                     */
/* ------------------------------------------------------------------ */

// Solo la rama MTLC; la contabilidad MTST vive en Display

void PDFDisplay::deviceTranslate(double x, double y) {
  // Vector en unidades de mundo → puntos, igual que en EPS/SVG.
  HPDF_Page_Concat(page, 1, 0, 0, 1, x * sx, y * sy);
}

void PDFDisplay::deviceScale(double x, double y) {
  HPDF_Page_Concat(page, x, 0, 0, y, 0, 0);
}

void PDFDisplay::deviceShear(double, double) {
  fprintf(stderr, "PDFDisplay: shear MTLC no implementado\n");
}

void PDFDisplay::deviceRotate(double angle) {
  double rad = angle * (double)M_PI / 180.0f;
  double c = cos(rad), s = sin(rad);
  // Un giro de 90° tiene coseno CERO, pero cos(pi/2) en punto flotante da
  // 6.123e-17. Se redondea, y no es cosmética: (a) la matriz exacta de un cuarto
  // de vuelta es `0 1 -1 0`, así que redondear ACERCA al valor verdadero en vez de
  // alejarse; y (b) ese 6.123e-17 era la ÚNICA diferencia entre la salida de Linux
  // y la de Windows en todo el corpus —68 de 72 archivos ya eran idénticos byte a
  // byte—, porque quien lo imprime es HPDF_FToA (hpdf_utils.c), que saca el número
  // de decimales de un log10() y emite con modff en float: hereda la libm de cada
  // plataforma, y glibc daba 21 decimales donde msvcrt daba 20.
  // El umbral es holgado: los ceros de verdad quedan a ~1e-16, y un giro de 1e-10
  // grados no existe en ninguna figura. (Aquí la referencia es 1: c y s viven en
  // [-1,1]. El mismo criterio, con la escala de la matriz como referencia, es lo
  // que aplica EPSDisplay a los términos del arco.)
  c = snap_zero(c, 1.0);
  s = snap_zero(s, 1.0);
  // Se rota alrededor de la posición actual de la pluma (cur_x, cur_y), no del
  // origen, para preservar ese punto igual que `rotate` en PostScript/EPS y que
  // el <g rotate(a,cx,cy)> de SVGDisplay. Sin esto, el texto rotado (p.ej. una
  // etiqueta de eje colocada con XYPP+RTLC) se posiciona con MoveTextPos en el
  // sistema ya rotado y aterriza fuera de la página. La traslación (e,f) deja
  // fijo (cur_x, cur_y).
  double e = cur_x * (1 - c) + s * cur_y;
  double f = cur_y * (1 - c) - s * cur_x;
  HPDF_Page_Concat(page, c, s, -s, c, e, f);
}
// deviceInitMatrix: sin override — no hay "defaultmatrix" en un stream PDF

void PDFDisplay::deviceClip(const Path &p, bool bezier) {
  HPDF_Page_MoveTo(page, p[0].x, p[0].y);
  if (bezier)
    for (size_t i = 1; i + 2 < p.size(); i += 3)
      HPDF_Page_CurveTo(page, p[i].x, p[i].y, p[i+1].x, p[i+1].y, p[i+2].x, p[i+2].y);
  else
    for (size_t i = 1; i < p.size(); i++)
      HPDF_Page_LineTo(page, p[i].x, p[i].y);
  HPDF_Page_ClosePath(page);
  HPDF_Page_Clip(page);
  HPDF_Page_EndPath(page);
}
