/*
       File:  display.h
              Display is the final output of the graphics. In this file
              we define its abstract base class, properties and methods.
MetaGrafica:  Human descriptive language to generate publication quality
              Display in PostScript.
Copyright (c) 1988-2026 Alejandro Aguilar Sierra (algsierra@gmail.com)
Antecedents: Version 0.0 1988 Pascal and Assembler, first published paper. 
			 Version 1.0 1991 C, first published book.
			 Version 2.0 1999-2024 C++ STL, EPS only, three published books. 
			 
 This file is part of MetaGrafica.
 Licensed under the GNU General Public License v3.0 (see LICENSE file).
*/

#if !defined(MG_DISPLAY_H)
#define MG_DISPLAY_H

#include <stdio.h>

#include <cmath>

#include <stack>
#include <string>
#include <vector>

class MetaGrafica;
struct MarkerShape;   // markers.h; el backend la consulta en marker()

constexpr double point_to_cm =  0.03527777777777;
constexpr double cm_to_point = 28.34645669291339;

// No se pudo abrir el archivo de salida: un solo mensaje para los tres backends,
// con la razón en español (`err` es un errno). Termina con exit(1). EPS y SVG lo
// llaman al fallar su fopen; PDF, desde el manejador de errores de libharu, que
// en HPDF_FILE_OPEN_ERROR entrega el errno como detalle. El caso más común —el
// directorio no existe— lo ataja antes main.cpp, sin gastar la compilación.
[[noreturn]] void abortOutputOpen(const std::string &filename, int err);

#include "primitives.h"
#include "text.h"
#include "structures.h"


/** 
   Important information relevant to the graphics output.
 */
struct DisplayState {
  // path under creation?
  bool openpath = false;

  // Grosor en PUNTOS tipográficos (no en unidades de 0.2 pt de V1).
  double line_width_pt = 1.0;
  // ¿Se fijó explícitamente el grosor? Distingue el default (1.0 pt, el del
  // dispositivo PS/PDF cuando nunca se llama LWIDTH) de un LWIDTH 0 explícito.
  bool line_width_set = false;
  // Patrón de guiones: longitudes on/off alternadas en pt. Vacío = línea continua.
  // Única fuente de verdad del patrón; ver Display::dashArrayForIndex().
  std::vector<double> dash_array;
  // 0 butt, 1 round, 2 square. Dormido en V1: ninguna ruta lo invoca todavía.
  int line_cap = 0;
  // 0 miter, 1 round, 2 bevel. Dormido en V1: ninguna ruta lo invoca todavía.
  int line_join = 0;
  double linegray = 0.0;
  int linecolor = 0;

  double fontSize = 10;
  FontFace fontFace = FN_NOFACE;
  int text_align = 0;
  int text_valign = 0;
  // Separación de `side=` (§4.8), en pt de la página. Se suma al corrimiento de valign.
  double text_dx = 0, text_dy = 0;
  double textgray = 0.0;

  // objects should be filled?
  bool fill = false;
  // §4.11: familias de tramado activas (una o más HatchLine); vacío = relleno
  // sólido. Reemplaza el índice entero FPATRN (ver Display::setHatch).
  FillPattern hatch;
  // §4.14: paradas del degradado vigente; vacío = relleno sólido o tramado.
  // Excluyente con `hatch` (ver Display::setHatch/setGradient).
  Gradient gradient;
  bool outlinefill = false;
  double fillgray = 0.0;
  int fillcolor = 0;
};

/**
   Abstract base class for physical output.
 */
class Display {
public:
  Display() {
    dvx = 10;
    dvy = 10;
  }

  virtual ~Display() = default;

  virtual void start()=0;

  virtual void end()=0;

  virtual void moveto_nopath(double, double)=0;

  virtual void moveto(double, double)=0;

  virtual void rmoveto(double, double)=0;

  virtual void lineto(double, double)=0;

  virtual void rlineto(double, double)=0;

  virtual void line(double, double, double, double)=0;

  virtual void arc(double x, double y, double rx, double ry, double startAng, double arcAng)=0;

  virtual void dot(double x, double y, double r)=0;

  // Dibuja un marcador físico (§4.11 marcadores): ancla transformada por el marco,
  // forma en unidades de dispositivo (tamaño `size`). (dirx,diry) es la tangente
  // EN MUNDO para orientar la forma; el backend la lleva a dispositivo por `mt`
  // (así respeta stretch y el flip); (0,0) = sin orientar. Relleno o contorno
  // según el estado y si la forma es rellenable. La forma (subtrayectos en caja
  // unitaria) la resuelve el llamador: builtin (markers.h) o struct del usuario (§B).
  virtual void marker(double x, double y, const MarkerShape &shape, double size, double dirx, double diry) = 0;

  // Llave extensible (plan_llaves.md). Los dos puntos del VANO van en mundo y los
  // transforma el backend; `depth` es la profundidad de la cúspide en PT y `tip`
  // (0..1) su posición a lo largo del vano.
  //
  // ⚠️ Es virtual —y no se compone con moveto/lineto/curveto— por la misma razón
  // que `marker`: esas tres transforman sus argumentos por el marco, y la llave
  // tiene que construirse YA EN DISPOSITIVO. Si el vano se estirara con la
  // ventana, los ganchos se estirarían con él, que es justo lo que la geometría de
  // brace.h existe para impedir. El backend transforma los dos extremos y arma los
  // tramos ahí; la geometría es de brace.h y no se reimplementa en ninguno.
  virtual void brace(double x0, double y0, double x1, double y1,
                     double depth, double tip) = 0;

  virtual void rect(double x1, double y1, double x2, double y2)=0;

  // Raya horizontal para composición de fórmulas (la barra de \frac). Desde la pluma
  // actual, con desplazamiento vertical `dy` (device, positivo = arriba), longitud
  // `len` y grosor `lw` (device). NO altera la pluma. Existe como primitiva propia
  // porque el path-builder del SVG no compone con la pluma simulada por movimientos
  // relativos (rmoveto/rlineto): cada backend la resuelve en su modelo nativo — el
  // currentpoint de PS, cur_x/cur_y en PDF/SVG. (plan_frac.md, Paso 4.)
  virtual void fracRule(double dy, double len, double lw)=0;
  // Segmento relativo a la PLUMA, que no la mueve. Es `fracRule` generalizado a un
  // trazo cualquiera, y existe porque la tipografía de MG dibuja lo que TeX también
  // dibuja en vez de tomarlo de la fuente: la raya de \frac es un rule, y un acento
  // (\hat, \vec) son dos o tres segmentos. Un acento combinante no serviría aunque
  // estuviera en el subset — tiene avance CERO y se posiciona con las tablas
  // GPOS/MATH de la fuente, y MG no tiene motor de shaping: habría que escribir el
  // posicionado igual. Ver `Accent::draw`.
  virtual void penSegment(double dx1, double dy1, double dx2, double dy2, double lw)=0;

  virtual void curveto(double x1, double y1, double x2, double y2, double x3, double y3)=0;

  virtual void structureDefBegin(std::string name)=0;

  virtual void structureDefEnd()=0;

  void structure(const std::string &name);   // rama común de los backends; en Display.cpp

  virtual void stroke()=0;

  // Cierra el subtrayecto en construcción (une el último punto con el inicial).
  // Lo usa la polilínea cerrada (§4.1, closed=true) antes del stroke final, para
  // que la costura sea una esquina real y no un traslape. El relleno (polygon)
  // ya cierra por su cuenta en stroke(), así que no la necesita.
  virtual void closepath()=0;

  // Transformaciones: la rama MTST es contabilidad común de la máquina de
  // estado; la rama MTLC se delega al hook device* de cada backend. Otros
  // valores de PredefinedMatrix no tienen efecto aquí (los maneja el parser).
  void translate(double x, double y, PredefinedMatrix pdmt=MTLC) {
    if (pdmt == MTLC) deviceTranslate(x, y);
    else if (pdmt == MTST) mtst.translate(x, y);
  }

  void scale(double x, double y, PredefinedMatrix pdmt=MTLC) {
    if (pdmt == MTLC) deviceScale(x, y);
    else if (pdmt == MTST) mtst.scale(x, y);
  }

  void shear(double x, double y, PredefinedMatrix pdmt=MTLC) {
    if (pdmt == MTLC) deviceShear(x, y);
    else if (pdmt == MTST) mtst.shear(x, y);
  }

  void rotate(double angle, PredefinedMatrix pdmt=MTLC) {
    if (pdmt == MTLC) deviceRotate(angle);
    else if (pdmt == MTST) mtst.rotate(angle);
  }

  void compose(Matrix m, PredefinedMatrix pdmt=MTLC) {
    if (pdmt == MTST) mtst = mtst * m;
  }

  void init_matrix(PredefinedMatrix pdmt=MTLC) {
    if (pdmt == MTLC) deviceInitMatrix();
    else if (pdmt == MTST) mtst.initialize();
  }

  void setDimension(double x, double y) { dvx = x; dvy = y; }

  /// Ventana de mundo del documento (§3.1). Default: cuadrado unitario.
  void setWindow(double x0, double y0, double dx, double dy) {
    wwx = x0; wwy = y0; wwdx = dx; wwdy = dy;
  }

  /// stretch=true: escala por-eje al rectángulo exacto (marco de datos §13.7);
  /// default false = escala isométrica *meet* (§3.1). El front-end V1 lo dejaba
  /// en false; el V3 lo activa desde world_window ... stretch=true.
  void setStretchMode(bool b) { stretch_mode = b; }

  /// Diagnóstico de lienzo en blanco (§3.1). Lo llama MetaGrafica::draw tras
  /// end(); ver el comentario de `inkPoint` para qué se mide y por qué.
  void warnIfOffCanvas() const;
  bool hasInk() const { return has_ink; }

  /// Aviso de ventana desproporcionada (2026-11-28): world_window escrita en las
  /// unidades de los DATOS. Lo llama MetaGrafica::draw, junto al anterior.
  void warnIfWindowMismatch() const;

  void setPlumePosition(point &p) { pp = p; }
  void getPlumePosition(point &p) { p = pp; }
  virtual void setOpenPath(bool op) { dspstate.openpath = op; }
  
  bool isFilled() const { return dspstate.fill; }
  void setFilled(bool m) { dspstate.fill = m; }
  void setOutlineFill(bool m) { dspstate.outlinefill = m; }
  
  // Traduce el índice de patrón (V1: LPATRN n) al arreglo on/off en puntos.
  // Única fuente de verdad para los cinco patrones clásicos; V2 la reutiliza
  // para sus alias ("dashed", "dotted", ...). idx 0 -> línea continua
  static std::vector<double> dashArrayForIndex(int idx) {
    switch (idx) {
      case 1:  return {8, 2};
      case 2:  return {4, 2};
      case 3:  return {1, 1};
      case 4:  return {4, 2, 1, 2};
      case 5:  return {4, 2, 1, 2, 1, 2};   
      case 6:  return {2, 2};
      default: return {};
    }
  }

  virtual void setLineStyle(int ls) {
    dspstate.dash_array = dashArrayForIndex(ls);
    applyDash();
  }
  virtual void setLineCap(int c) { dspstate.line_cap = c; applyLineCap(); }
  virtual void setLineJoin(int j) { dspstate.line_join = j; applyLineJoin(); }
  virtual void setLineWidth(double lw)=0;
  void setLineGray(double lg) { dspstate.linegray = lg; }
  virtual void setLineColor(int lc) { dspstate.linecolor = lc; }
  int getLineColor() const { return dspstate.linecolor; }

  // Nota: estos setters ya NO tocan outlinefill. En V1 un valor de relleno
  // negativo activaba el contorno; en V3 el contorno es estado explícito
  // (GS_OUTLINEFILL/GS_NOOUTLINEFILL, §4.11) o la convención color= por-primitiva.
  // Reintroducir el signo aquí clobbea ese estado según el orden de emisión.

  // §4.11: fija el patrón de tramado activo (una o más familias), ya construido
  // por el parser (HatchAttr). Reemplaza el setFillPattern(int) por índice: el
  // patrón viaja completo, sin pasar por una tabla restringida.
  // Tramado y gradiente son LA MISMA ranura conceptual —cómo se rellena un área
  // cuando no es de un color plano—, así que fijar uno apaga el otro: gana el
  // último, que es la regla de los registros de estilo (§7.5, un atributo
  // por-primitiva pisa la sentencia de estado ambiente y se restaura al salir).
  // Darlos JUNTOS en la misma primitiva sí es error, y lo caza el parser: ahí no
  // hay orden que interpretar, solo una contradicción.
  void setHatch(const FillPattern &fp) { dspstate.hatch = fp; dspstate.gradient = Gradient(); }
  void setGradient(const Gradient &g) { dspstate.gradient = g; dspstate.hatch.clear(); }


  void setFillGray(double fg) {
    dspstate.fillgray = fabs(fg);
    dspstate.fillcolor = 0;
  }

  void setFillColor(int fc) {
    dspstate.fillcolor = abs(fc);
    dspstate.fillgray = 0.0;
  }

  virtual void text(std::string)=0;

  virtual void setFontFace(FontFace face) { dspstate.fontFace = face; }
  FontFace getFontFace() const { return dspstate.fontFace; }
  // Devuelve la cara AMBIENTE (lógica) sin tocar el dispositivo. La cara que
  // selecciona un trozo de texto es LOCAL AL TROZO y no debe sobrevivirlo: sin esto,
  // un run de `$…$` dejaba `dspstate.fontFace` en LM Math para el resto del documento
  // y el siguiente texto que heredara la ambiente —los rótulos de axis/numbers/legend,
  // que nacen FN_NOFACE— salía en matemática. Repro: un `text("$x$")` antes de un
  // `plot` teñía el eje entero, marcas incluidas. Es logical-only A PROPÓSITO (no pasa
  // por setFontFace): el dispositivo ya quedó con la cara del trozo, que es correcta, y
  // re-emitirla aquí sería una selección de fuente por cada texto sin nada que dibujar.
  void restoreAmbientFace(FontFace f) { dspstate.fontFace = f; }
  // Cara AMBIENTE de la línea de texto en curso: la que tenía el dispositivo antes
  // de dibujar ningún trozo. TextLine::draw la fija al empezar y la limpia al
  // acabar; Text::draw la usa para resolver sus trozos FN_NOFACE ("hereda la cara
  // ambiente"). Hace falta guardarla porque para cuando un trozo se dibuja, la cara
  // vigente ya puede ser la de un trozo anterior (un run de `$…$`), que no es la
  // ambiente. Ver el comentario largo en TextLine::draw.
  void setInheritedFace(FontFace f) { inheritedFace = f; }
  FontFace getInheritedFace() const { return inheritedFace; }
  virtual void setFontSize(double p) { dspstate.fontSize = p; }
  double getFontSize() const { return dspstate.fontSize; }
  // ⚠️ Tampoco aquí se invalida la cara ambiente (era la tercera copia del mismo
  // patrón, retirada el 2026-08-30 con las dos de setFontSize). Sobraba por partida
  // doble: el guard de EPSDisplay::setFontFace ya incluye `relfontsize` en el tamaño
  // que compara, PDF y SVG fijan el tamaño en cada dibujo, y el único llamador
  // (Text::draw) fija la cara acto seguido.
  void setRelFontSize(double rfz) {
    if (rfz == relfontsize)
      return;
    relfontsize = rfz;
  }

  void setTextAlign(int a) { dspstate.text_align = a; }
  int getTextAlign() const { return dspstate.text_align; }
  void setTextOffsetX(double d) { dspstate.text_dx = d; }
  void setTextOffsetY(double d) { dspstate.text_dy = d; }
  double getTextOffsetX() const { return dspstate.text_dx; }
  void setTextValign(int a) { dspstate.text_valign = a; }
  int getTextValign() const { return dspstate.text_valign; }

  // Desplazamiento vertical de la pluma (unidades de dispositivo, y hacia arriba)
  // para materializar valign: mueve el ancla del texto respecto de la línea base.
  // Fracciones de la altura de fuente calibradas a ojo (no métricas reales), como
  // el centrado horizontal de §4.8. Fuente única de las constantes: la usan tanto
  // la ruta de texto compuesto (TextLine::draw) como la de texto simple (Text::draw).
  double valignShift() const {
    const double dy = dspstate.text_dy;          // de `side=`, que siempre fija valign
    switch (dspstate.text_valign) {
    case 1: return dy - 0.70 * dspstate.fontSize;   // top: el texto cuelga bajo la pluma
    case 2: return dy - 0.30 * dspstate.fontSize;   // middle: centro ≈ media altura de caja
    case 3: return dy + 0.20 * dspstate.fontSize;   // bottom: la base sube, el pie en la pluma
    default: return 0.0;                         // 0 = baseline (sin desplazamiento)
    }
  }

  void setMGContext(MetaGrafica* mg) { mg_context = mg; }

  virtual void save() = 0;
  virtual void restore() = 0;

  // Contabilidad de matrices, común a todos los backends
  void pushMatrix(Matrix &m)             { mtstack.push(mt); mt *= m; }
  void pushMatrix(PredefinedMatrix pdmt) { if (pdmt == MTST) { mtstack.push(mtst); mt *= mtst; } }
  // V3: apila/restaura el estado de dibujo COMPLETO (color, grosor, fill, …),
  // igual que structure(), para el ámbito de estado de los bloques (§7.1) y de los
  // atributos por-primitiva (§7.5). Restaura el estado LÓGICO (dspstate). Los
  // backends que además emiten estado al DISPOSITIVO de forma ansiosa (EPS
  // setlinewidth/setdash, PDF SetLineWidth/SetDash) SOBREESCRIBEN estos métodos
  // para envolver el ámbito en gsave/grestore (q/Q), y así el estado de dispositivo
  // también se restaure al salir —si no, un `line_width=`/`dash=` por-primitiva se
  // filtraría al exterior en EPS/PDF aunque no en SVG (que relee dspstate por path).
  virtual void pushDrawState() { dsstack.push(dspstate); }
  virtual void popDrawState() { if (!dsstack.empty()) { dspstate = dsstack.top(); dsstack.pop(); } }

  /// Recorte (§4.15): acota también el estado de dibujo, como un bloque. El path llega en
  /// mundo; los backends lo reciben ya en dispositivo.
  void clipBegin(const Path &world, bool bezier) {
    pushDrawState();
    Path p = world;
    InkBox b;
    for (point &q : p) {
      mt.transform(q.x, q.y);
      b.add(q.x, q.y);
    }
    if (!inkclip.empty()) b.meet(inkclip.top());
    inkclip.push(b);
    deviceClip(p, bezier);
  }
  void clipEnd() {
    deviceClipEnd();
    if (!inkclip.empty()) inkclip.pop();
    popDrawState();
  }

  void saveMatrix(PredefinedMatrix pdmt) { if (pdmt == MTST) mtstack.push(mtst); }
  void popMatrix() {
    if (mtstack.empty()) {
      fprintf(stderr, "Error: pila de matrices vacía (restore sin save previo)\n");
      return;
    }
    mt = mtstack.top();
    mtstack.pop();
  }
  void popMatrix(PredefinedMatrix pdmt) {
    if (pdmt != MTST) return;
    if (mtstack.empty()) {
      fprintf(stderr, "Error: pila de matrices vacía (restore sin save previo)\n");
      return;
    }
    mtst = mtstack.top();
    mtstack.pop();
  }

protected:
  /// Semilla mundo→dispositivo (§3.1): p ↦ o + s·(p − wm). Los backends la
  /// aplican en start() después de convertir dvx/dvy a puntos. Default
  /// isométrico *meet*: escala uniforme al mayor factor que hace caber la
  /// ventana en el canvas, sobrante repartido como margen centrado.
  /// stretch=true reproduce el estiramiento por eje de V1 (lo usará el
  /// traductor); no hay compensaciones por primitiva en ningún modo.
  void pushWorldMatrix() {
    sx = dvx / wwdx;
    sy = dvy / wwdy;
    double ox = 0, oy = 0;
    if (!stretch_mode) {
      sx = sy = (sx < sy) ? sx : sy;
      ox = (dvx - sx * wwdx) / 2;
      oy = (dvy - sy * wwdy) / 2;
    }
    Matrix m;
    m.translate(ox, oy);
    m.scale(sx, sy);
    m.translate(-wwx, -wwy);
    pushMatrix(m);
  }

  /// Hooks de la rama MTLC: solo la parte específica del dispositivo.
  /// El backend no ve (ni puede corromper) la pila de matrices.
  virtual void deviceTranslate(double x, double y) = 0;
  virtual void deviceScale(double x, double y) = 0;
  virtual void deviceShear(double x, double y) = 0;
  virtual void deviceRotate(double angle) = 0;
  virtual void deviceInitMatrix() {}

  /// Recorta al trayecto, en coordenadas de dispositivo, dentro del gsave de
  /// pushDrawState. deviceClipEnd solo hace falta donde el recorte es un elemento que se cierra.
  virtual void deviceClip(const Path &p, bool bezier) = 0;
  virtual void deviceClipEnd() {}

  /// Hooks de emisión del estilo de línea. No-op por defecto: SVG no los
  /// necesita (lee dspstate al construir el atributo de estilo del elemento).
  /// EPS y PDF los sobre-escriben para emitir de inmediato al backend nativo.
  virtual void applyDash() {}
  virtual void applyLineCap() {}
  virtual void applyLineJoin() {}

  /// Output Device properties

  // Dimensions of the vision port in cms
  double dvx, dvy;

  // Bounding box del path actual, en coordenadas de dispositivo. Se usa para
  // barrer líneas de tramado dentro del área rellena. Común a EPS y (futuro)
  // PDF; SVG no lo necesita (el <pattern> teja y recorta solo).
  double xmin = 0, xmax = 0, ymin = 0, ymax = 0;
  void set_limits(double x1, double y1, double x2, double y2) {
    xmin = x1;
    xmax = x2;
    ymin = y1;
    ymax = y2;
  }
  void adjust_limits(double x1, double y1, double x2, double y2) {
    if (x1 < xmin) xmin = x1;
    if (x2 > xmax) xmax = x2;
    if (y1 < ymin) ymin = y1;
    if (y2 > ymax) ymax = y2;
  }

  /// Eje del gradiente vigente (§4.14) para el path EN CURSO, en coordenadas de
  /// dispositivo: los dos extremos del segmento a lo largo del cual van las
  /// paradas. Común a los tres backends, que es lo que hace que coincidan sin
  /// que ninguno reproduzca a mano el criterio de otro.
  ///
  /// El eje pasa por el centro del bbox del path y su semilongitud es la
  /// semi-extensión de ese bbox PROYECTADA sobre la dirección del ángulo,
  /// |hw·ux| + |hh·uy|. En forma cerrada y para cualquier ángulo: así las paradas
  /// 0 y 1 caen exactamente en los bordes de la figura, sin franja muerta ni
  /// recorte, tanto a 0° como a 37°.
  void gradientAxis(double &x0, double &y0, double &x1, double &y1) const {
    const double a = dspstate.gradient.angle * M_PI / 180.0;
    const double ux = std::cos(a), uy = std::sin(a);
    const double cx = (xmin + xmax) / 2, cy = (ymin + ymax) / 2;
    const double h = std::fabs((xmax - xmin) / 2 * ux) + std::fabs((ymax - ymin) / 2 * uy);
    x0 = cx - h * ux;  y0 = cy - h * uy;
    x1 = cx + h * ux;  y1 = cy + h * uy;
  }

  /// Cobertura de la página: caja, en coordenadas de DISPOSITIVO (pt, y hacia
  /// arriba en los tres backends), que encierra todo lo que dejó tinta. A
  /// diferencia de xmin/xmax de arriba —que es del path EN CURSO y se reinicia
  /// con cada `newpath`, para barrer el tramado— esta acumula el documento
  /// entero y sobrevive a end().
  ///
  /// Existe para UN diagnóstico: la figura que compila limpia y sale en blanco
  /// porque todo cayó fuera del lienzo. No hay error que dar —el compilador
  /// dibujó bien lo que se le pidió— y por eso el síntoma se confunde con un bug
  /// del motor. Es el tropiezo nº 1 de `docs/referencia.md` §14, y hasta ahora
  /// nada lo detectaba: `plot(box=(2,1.5,15,9.5))` sin declarar `world_window`
  /// pone la caja en unidades de mundo sobre la ventana default (el cuadrado
  /// unitario), sale un archivo válido y vacío, y el usuario no tiene ni un
  /// número al que agarrarse.
  double inkx0 = 0, inky0 = 0, inkx1 = 0, inky1 = 0;
  bool has_ink = false;

  struct InkBox {
    double x0 = 1e30, y0 = 1e30, x1 = -1e30, y1 = -1e30;
    void add(double x, double y) {
      if (x < x0) x0 = x;
      if (x > x1) x1 = x;
      if (y < y0) y0 = y;
      if (y > y1) y1 = y;
    }
    void meet(const InkBox &o) {
      if (o.x0 > x0) x0 = o.x0;
      if (o.y0 > y0) y0 = o.y0;
      if (o.x1 < x1) x1 = o.x1;
      if (o.y1 < y1) y1 = o.y1;
    }
  };
  /// Cajas de los recortes abiertos: lo que cae fuera no deja tinta.
  std::stack<InkBox> inkclip;

  /// Registra un punto de DISPOSITIVO en la cobertura.
  void noteInk(double dx, double dy) {
    if (!inkclip.empty()) {
      const InkBox &b = inkclip.top();
      if (b.x0 > b.x1 || b.y0 > b.y1) return;
      dx = dx < b.x0 ? b.x0 : dx > b.x1 ? b.x1 : dx;
      dy = dy < b.y0 ? b.y0 : dy > b.y1 ? b.y1 : dy;
    }
    if (!has_ink) { inkx0 = inkx1 = dx; inky0 = inky1 = dy; has_ink = true; return; }
    if (dx < inkx0) inkx0 = dx;
    if (dx > inkx1) inkx1 = dx;
    if (dy < inky0) inky0 = dy;
    if (dy > inky1) inky1 = dy;
  }

  /// mundo→dispositivo para un punto que SÍ deja tinta: es `mt.transform` más el
  /// registro en la cobertura. Los backends lo usan en lugar de `mt.transform`
  /// justo donde nace una coordenada que se va a pintar.
  ///
  /// ⚠️ La distinción importa y por eso son dos llamadas distintas: los backends
  /// también transforman **vectores de dirección** (la tangente de un marcador,
  /// el versor con que `text` deduce el giro), que no son puntos de la página y
  /// arrastrarían la cobertura hacia el origen. Esos siguen usando
  /// `mt.transform` a secas. Si añades una primitiva, `inkPoint` es la que va en
  /// sus coordenadas; olvidarla no rompe nada visible, solo deja ese trazo fuera
  /// del diagnóstico.
  void inkPoint(double &x, double &y) {
    mt.transform(x, y);
    noteInk(x, y);
  }


  /// Graphics state
  DisplayState dspstate;

  // Current plume position
  point pp;

  /// Ventana de mundo (setWindow) y factores de escala mundo→pt de la semilla.
  /// sx == sy salvo en modo stretch. deviceTranslate() de cada backend usa
  /// sx/sy para convertir vectores de mundo a puntos.
  double wwx = 0, wwy = 0, wwdx = 1, wwdy = 1;
  double sx = 1, sy = 1;
  bool stretch_mode = false;

  /// Contexto para resolver estructuras por nombre
  MetaGrafica* mg_context = nullptr;

  /// Tamaño relativo de fuente (sub/superíndices del texto)
  double relfontsize = 1.0f;

  /// Cara ambiente de la línea de texto en curso (ver setInheritedFace)
  FontFace inheritedFace = FN_NOFACE;

  /// Matriz acumulada (semilla dvx/dvy de start() + matrices MTST horneadas)
  Matrix mt;
  /// Matriz de estructuras
  Matrix mtst;
  std::stack<Matrix> mtstack;
  std::stack<DisplayState> dsstack;
};

#endif
