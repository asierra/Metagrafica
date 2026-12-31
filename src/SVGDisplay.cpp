#include "SVGDisplay.h"
#include "markers.h"
#include "brace.h"    // braceSegments/bracePlaced: geometría de la llave, única para los tres
#include "text_parser.h"
#include "font_lmmath_ttf.h"   // Latin Modern Math subset (g_lmmath_ttf / _len)
#include <cerrno>    // errno: la razón de no poder abrir la salida
#include <algorithm>
#include <cmath>
#include <iomanip>

using std::string;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

SVGDisplay::SVGDisplay(string fname) {
    filename = fname;
}

// -------------------------------------------------------------
// HELPER: Generación de estilos SVG a partir del DisplayState
// -------------------------------------------------------------
std::string SVGDisplay::getStyleAttributes() {
    std::ostringstream style;
    char colorBuf[10];

    // Relleno: solo si el estado de dibujo tiene fill activo (igual que
    // EPSDisplay/PDFDisplay, que consultan dspstate.fill antes de rellenar).
    if (dspstate.fill) {
        if (!dspstate.gradient.empty()) {
            // §4.14: el degradado es un relleno, igual que el tramado — se
            // referencia un <linearGradient> en vez de un color plano.
            style << "fill=\"url(#" << ensureGradient() << ")\" ";
        } else if (!dspstate.hatch.empty()) {
            // Relleno con patrón de tramado: se referencia un <pattern> nativo
            // (emitido perezosamente en <defs>) en vez de un color plano.
            std::string id = ensureHatchPattern(dspstate.hatch);
            style << "fill=\"url(#" << id << ")\" ";
        } else if (dspstate.fillcolor != 0) {
            sprintf(colorBuf, "#%06X", dspstate.fillcolor);
            style << "fill=\"" << colorBuf << "\" ";
        } else {
            int g = (int)(dspstate.fillgray * 255.0);
            sprintf(colorBuf, "#%02X%02X%02X", g, g, g);
            style << "fill=\"" << colorBuf << "\" ";
        }
    } else {
        style << "fill=\"none\" ";
    }

    // Trazo: se omite cuando la figura está rellena sin contorno
    // (misma condición que "!dspstate.fill || dspstate.outlinefill" en EPS).
    if (!dspstate.fill || dspstate.outlinefill) {
        style << "stroke-width=\"" << strokeWidth() << "\" ";
        sprintf(colorBuf, "#%06X", dspstate.linecolor);
        style << "stroke=\"" << colorBuf << "\" ";
        // Misma fuente de verdad que EPS/PDF: Display::dashArrayForIndex().
        if (!dspstate.dash_array.empty()) {
            style << "stroke-dasharray=\"";
            for (size_t i = 0; i < dspstate.dash_array.size(); i++) {
                if (i > 0) style << ",";
                style << dspstate.dash_array[i];
            }
            style << "\" ";
        }
        if (dspstate.line_cap != 0) {
            static const char *caps[] = {"butt", "round", "square"};
            style << "stroke-linecap=\"" << caps[dspstate.line_cap] << "\" ";
        }
        if (dspstate.line_join != 0) {
            static const char *joins[] = {"miter", "round", "bevel"};
            style << "stroke-linejoin=\"" << joins[dspstate.line_join] << "\" ";
        }
    } else {
        style << "stroke=\"none\" ";
    }

    return style.str();
}

// Color de relleno como 6 dígitos hex (sin '#'), desde fillcolor o fillgray.
// Misma conversión que la rama sólida de getStyleAttributes().
std::string SVGDisplay::fillColorHex() {
    char buf[8];
    if (dspstate.fillcolor != 0) {
        sprintf(buf, "%06X", dspstate.fillcolor);
    } else {
        int g = (int)(dspstate.fillgray * 255.0);
        sprintf(buf, "%02X%02X%02X", g, g, g);
    }
    return std::string(buf);
}

// Emite (una sola vez por combinación patrón+color) un <pattern> de tramado y
// devuelve su id, para referenciarlo con fill="url(#id)".
//
// Una familia: el tile es una línea HORIZONTAL repetida verticalmente cada
// `gap`, orientada con patternTransform="rotate(...)" — rotar el tile completo
// (línea + lattice cuadrado) preserva la periodicidad para CUALQUIER ángulo
// (§4.11 fase 2), no solo los 4 de la tabla FPATRN. El <pattern> vive en el
// marco lógico Y-up del <g scale(1,-1)> global, igual que los paths: una línea
// base (1,0) rotada por R queda con dirección (cos R, sin R). Para igualar a
// EPS/PDF —cuya línea apunta a (cos(90-a), sin(90-a))— hace falta R = 90 - a.
// (El viejo a-90 reflejaba en Y: hatch 45° salía \ en vez de /.)
//
// Varias familias (crosshatch, fase 3): patternTransform no sirve para dos
// ángulos a la vez, así que el tile se arma sin rotación con las diagonales
// de un cuadrado de lado gap*sqrt(2) — geometría exacta para 45°+135°, que es
// como el parser construye "crosshatch" (buildHatchPattern).
std::string SVGDisplay::ensureHatchPattern(const FillPattern &fp) {
    if (fp.empty()) return "";

    std::string color = fillColorHex();
    std::ostringstream idss;
    idss << "mgpat";
    for (const HatchLine &h : fp)
        idss << "_" << (long)std::lround(h.angle * 1000) << "_" << (long)std::lround(h.gap * 1000);
    idss << "_" << color;
    std::string id = idss.str();
    if (emitted_patterns.count(id)) return id;
    emitted_patterns.insert(id);

    double sw = strokeWidth();

    if (fp.size() == 1) {
        const HatchLine &h = fp[0];
        fprintf(file,
                "<defs><pattern id=\"%s\" patternUnits=\"userSpaceOnUse\" "
                "width=\"%f\" height=\"%f\" patternTransform=\"rotate(%f)\">"
                "<line x1=\"0\" y1=\"0\" x2=\"%f\" y2=\"0\" stroke=\"#%s\" "
                "stroke-width=\"%f\"/></pattern></defs>\n",
                id.c_str(), h.gap, h.gap, 90.0 - h.angle, h.gap, color.c_str(), sw);
        return id;
    }

    // Familia doble (crosshatch): por construcción son 2 familias ORTOGONALES
    // {θ, θ+90}. El caso por defecto (45/135) conserva su emisión histórica —dos
    // diagonales esquina a esquina en un tile gap·√2— BYTE-IDÉNTICA. Cualquier otro
    // ángulo base sale como una REJILLA CUADRADA girada: una rejilla
    // horizontal+vertical de paso gap girada θ ES dos familias a θ y θ+90 (lo mismo
    // que EPS/PDF ya obtienen iterando sobre los ángulos). Así `hatch_angle=0` da la
    // rejilla recta sin caso especial.
    double gap = fp[0].gap;
    double base = fp[0].angle;
    bool legacy = (fp.size() == 2 && fabs(base - 45.0) < 1e-6 &&
                   fabs(fp[1].angle - 135.0) < 1e-6);
    if (legacy) {
        double d = gap * sqrt(2.0);
        fprintf(file,
                "<defs><pattern id=\"%s\" patternUnits=\"userSpaceOnUse\" "
                "width=\"%f\" height=\"%f\">"
                "<line x1=\"0\" y1=\"0\" x2=\"%f\" y2=\"%f\" stroke=\"#%s\" stroke-width=\"%f\"/>"
                "<line x1=\"0\" y1=\"%f\" x2=\"%f\" y2=\"0\" stroke=\"#%s\" stroke-width=\"%f\"/>"
                "</pattern></defs>\n",
                id.c_str(), d, d, d, d, color.c_str(), sw, d, d, color.c_str(), sw);
        return id;
    }
    fprintf(file,
            "<defs><pattern id=\"%s\" patternUnits=\"userSpaceOnUse\" "
            "width=\"%f\" height=\"%f\" patternTransform=\"rotate(%f)\">"
            "<line x1=\"0\" y1=\"0\" x2=\"%f\" y2=\"0\" stroke=\"#%s\" stroke-width=\"%f\"/>"
            "<line x1=\"0\" y1=\"0\" x2=\"0\" y2=\"%f\" stroke=\"#%s\" stroke-width=\"%f\"/>"
            "</pattern></defs>\n",
            id.c_str(), gap, gap, base, gap, color.c_str(), sw, gap, color.c_str(), sw);
    return id;
}

// §4.14: <linearGradient> en <defs>, con el eje en coordenadas de usuario.
//
// `gradientUnits="userSpaceOnUse"` y NO el `objectBoundingBox` por default: ver el
// comentario de Gradient en primitives.h. objectBoundingBox mapea la caja de la
// forma al cuadrado unidad, así que en una caja 4:1 un gradiente «a 45°» saldría a
// ~76° en la página — y este backend discreparía de EPS y PDF, que no tienen ese
// modo y calculan el eje sobre el bbox de dispositivo. Con userSpaceOnUse los tres
// consumen el MISMO eje, el de Display::gradientAxis.
//
// El id lleva las paradas y el eje, así que dos formas con el mismo degradado y la
// misma caja comparten def, y dos con cajas distintas (que necesitan ejes distintos)
// no se pisan. Mismo criterio de dedup que ensureHatchPattern.
std::string SVGDisplay::ensureGradient() {
    double x0, y0, x1, y1;
    gradientAxis(x0, y0, x1, y1);

    std::ostringstream idss;
    idss << "mggrad";
    for (const GradientStop &st : dspstate.gradient.stops)
        idss << "_" << std::hex << st.color << std::dec;
    idss << "_" << (long)std::lround(x0 * 100) << "_" << (long)std::lround(y0 * 100)
         << "_" << (long)std::lround(x1 * 100) << "_" << (long)std::lround(y1 * 100);
    std::string id = idss.str();
    if (emitted_patterns.count(id)) return id;
    emitted_patterns.insert(id);

    fprintf(file, "<defs><linearGradient id=\"%s\" gradientUnits=\"userSpaceOnUse\" "
                  "x1=\"%f\" y1=\"%f\" x2=\"%f\" y2=\"%f\">",
            id.c_str(), x0, y0, x1, y1);
    for (const GradientStop &st : dspstate.gradient.stops)
        fprintf(file, "<stop offset=\"%g\" stop-color=\"#%06X\"/>", st.at, st.color);
    fprintf(file, "</linearGradient></defs>\n");
    return id;
}

std::string SVGDisplay::escapeXML(const std::string& data) {
    std::string buffer;
    buffer.reserve(data.size());
    for(size_t pos = 0; pos != data.size(); ++pos) {
        unsigned char c = (unsigned char)data[pos];
        switch(c) {
            case '&':  buffer.append("&amp;");       break;
            case '\"': buffer.append("&quot;");      break;
            case '\'': buffer.append("&apos;");      break;
            case '<':  buffer.append("&lt;");        break;
            case '>':  buffer.append("&gt;");        break;
            default:
                if (c < 0x80) {
                    buffer.append(1, (char)c);
                } else {
                    // El lexer entrega los literales de texto en Latin-1 (para la
                    // tabla ISOLatin1Encoding de PostScript); un SVG declarado como
                    // UTF-8 necesita esos bytes re-codificados, no copiados tal cual.
                    buffer.append(1, (char)(0xC0 | (c >> 6)));
                    buffer.append(1, (char)(0x80 | (c & 0x3F)));
                }
                break;
        }
    }
    return buffer;
}

// -------------------------------------------------------------
// CICLO DE VIDA DEL DOCUMENTO Y ESTADO
// -------------------------------------------------------------
void SVGDisplay::start() {
    // "wb": ver la nota en EPSDisplay::start (CRLF en Windows rompería la
    // igualdad byte a byte con la salida de Unix; aquí no cambia nada).
    file = fopen(filename.c_str(), "wb");
    if (!file) {
        // exit(1), no return: con `return` este backend seguía adelante con `file`
        // en nulo y se estrellaba en el primer fprintf (rc=139 en vez de 1, p. ej.
        // al escribir a un directorio que no existe). EPS y PDF ya salían con 1 y
        // un mensaje; era la asimetría de siempre, un backend que se porta distinto
        // donde los otros dos aciertan, y ninguna compuerta puede verla: las
        // negativas de test/errors compilan a una ruta que sí existe.
        abortOutputOpen(filename, errno);
    }

    // dvx/dvy llegan en cm (ver Display::setDimension); los convertimos a
    // puntos igual que EPSDisplay::start() para que el tamaño del documento
    // coincida entre los tres backends.
    // Escala exacta (§3.2), sin el +0.5 de V1 (que era solo para el
    // BoundingBox entero de EPS y aquí ni eso).
    dvx = dvx * cm_to_point;
    dvy = dvy * cm_to_point;

    fprintf(file, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n");
    fprintf(file, "<svg width=\"%fpt\" height=\"%fpt\" viewBox=\"0 %f %f %f\" xmlns=\"http://www.w3.org/2000/svg\">\n",
            dvx, dvy, -dvy, dvx, dvy);

    // Fondo blanco explícito. EPS y PDF no lo necesitan (van a papel, que ya es
    // blanco), pero un SVG se mira en pantalla: sin fondo queda transparente y una
    // figura de líneas negras es ILEGIBLE en cualquier visor de tema oscuro (GitHub,
    // un navegador en dark mode, un editor). Mismo criterio que matplotlib, que
    // guarda con facecolor blanco por defecto incluso en SVG. Va antes del flip
    // global, en coords de viewBox, para cubrir el lienzo entero.
    fprintf(file, "<rect x=\"0\" y=\"%f\" width=\"%f\" height=\"%f\" fill=\"#ffffff\"/>\n",
            -dvy, dvx, dvy);

    // MetaGráfica y PostScript crecen hacia arriba. SVG crece hacia abajo.
    // Aplicamos una transformación global para que nuestras matemáticas (y el
    // texto) funcionen igual que en EPS.
    // El miterlimit es el default de PostScript y PDF; el de SVG es 4, y cortaba
    // esquinas agudas (de unos 11° a 29°) que los otros dos sacan en punta.
    fprintf(file, "<g transform=\"scale(1, -1)\" stroke-miterlimit=\"10\">\n");

    // Igual que EPSDisplay::start(): la semilla mundo→puntos (§3.1) se
    // inyecta como una matriz más, para que se componga automáticamente
    // con las de las estructuras.
    pushWorldMatrix();
}

void SVGDisplay::end() {
    if (!file) return;
    // Vaciar paths pendientes
    stroke();

    // Cerrar cualquier <g> abierto
    while(current_open_groups > 0) {
        fprintf(file, "</g>\n");
        current_open_groups--;
    }

    fprintf(file, "</g>\n"); // Cerrar el scale(1, -1) global
    fprintf(file, "</svg>\n");
    fflush(file);
    fclose(file);
    file = nullptr;
}

void SVGDisplay::save() {
    group_stack.push(current_open_groups);
    current_open_groups = 0;
    fprintf(file, "<g>\n"); // Nuevo contexto
}

void SVGDisplay::restore() {
    // Cerramos el tag <g> del save y todos los generados por transformaciones intermedias
    while(current_open_groups > 0) {
        fprintf(file, "</g>\n");
        current_open_groups--;
    }
    fprintf(file, "</g>\n");
    if (!group_stack.empty()) {
        current_open_groups = group_stack.top();
        group_stack.pop();
    }
}

// -------------------------------------------------------------
// TRANSFORMACIONES — solo la rama MTLC (device*); abrimos grupos
// <g transform="..."> que se cierran en el próximo restore() (igual que
// gsave/grestore envuelve translate/rotate en EPSDisplay). La rama MTST
// es contabilidad común y vive en Display.
// -------------------------------------------------------------
void SVGDisplay::deviceTranslate(double x, double y) {
    // x,y llegan como vector en unidades de mundo; las coordenadas de los
    // paths ya están en puntos, así que el translate se escala con sx/sy
    // igual que EPSDisplay::deviceTranslate. Sin esto el desplazamiento era
    // ~0 y las figuras trasladadas (p.ej. TLLC) caían encima de las originales.
    fprintf(file, "<g transform=\"translate(%f, %f)\">\n", x * sx, y * sy);
    current_open_groups++;
}

void SVGDisplay::deviceRotate(double a) {
    // Se rota alrededor de la posición actual de la pluma (cur_x, cur_y), no del
    // origen. En PostScript/EPS `rotate` gira la CTM pero preserva el punto
    // actual fijado por el moveto previo (p.ej. XYPP antes de RTLC): el texto
    // queda anclado ahí y solo giran los glifos. Rotar sobre el origen mandaría
    // el ancla fuera del lienzo (bug de las etiquetas verticales de eje).
    fprintf(file, "<g transform=\"rotate(%f, %f, %f)\">\n", a, cur_x, cur_y);
    current_open_groups++;
}

void SVGDisplay::deviceScale(double x, double y) {
    fprintf(file, "<g transform=\"scale(%f, %f)\">\n", x, y);
    current_open_groups++;
}

void SVGDisplay::deviceShear(double x, double y) {
    // A diferencia de PostScript, SVG sí soporta shear vía matrix().
    fprintf(file, "<g transform=\"matrix(1, %f, %f, 1, 0, 0)\">\n", y, x);
    current_open_groups++;
}
// deviceInitMatrix: sin override — no hay equivalente sin desenrollar los <g>

void SVGDisplay::structureDefBegin(std::string name) {
    // TODO: emitir <defs><g id="name">...</g></defs> y usar <use> en
    // structure() cuando isDefinedInDevice() sea true. Hoy el pipeline
    // nunca invoca Structure::define_in_device(), así que este método no
    // se ejecuta en la práctica; se deja el stub para cuando se active.
}

void SVGDisplay::structureDefEnd() {}

// -------------------------------------------------------------
// ATRIBUTOS
// -------------------------------------------------------------
void SVGDisplay::setLineWidth(double lw) {
    dspstate.line_width_pt = lw;
    dspstate.line_width_set = true;
}

// Ancho de trazo en puntos. Reproduce el default de EPS/PDF: cuando el .mg
// nunca ejecuta LWIDTH, PostScript (y libharu) usan 1.0 pt, no una línea fina;
// SVG debe hacer lo mismo para que los trazos —y en particular los círculos
// diminutos de datos— tengan el mismo grosor. Un LWIDTH 0 explícito sí es un
// hairline, pero como stroke-width="0" es invisible en SVG se usa un mínimo.
double SVGDisplay::strokeWidth() {
    if (!dspstate.line_width_set)
        return 1.0f;                       // default de PostScript/PDF
    double sw = dspstate.line_width_pt;
    return sw > 0 ? sw : 0.5f;              // LWIDTH 0 explícito -> hairline visible
}
void SVGDisplay::setLineColor(int lc) { dspstate.linecolor = lc; }
void SVGDisplay::setFontSize(double p) { dspstate.fontSize = p; }
void SVGDisplay::setFontFace(FontFace face) { dspstate.fontFace = face; }

void SVGDisplay::setOpenPath(bool op) {
    Display::setOpenPath(op);
    if (!dspstate.openpath)
        stroke();
}

// -------------------------------------------------------------
// PRIMITIVAS DE DIBUJO (PATH BUILDER)
// -------------------------------------------------------------
void SVGDisplay::moveto_nopath(double x, double y) {
    // Solo actualiza la posición (usado para setPlumePosition); no debe
    // arrancar ni ensuciar el path acumulado, igual que en PDFDisplay.
    inkPoint(x, y);
    cur_x = x; cur_y = y;
}

void SVGDisplay::notePathBox(double x0, double y0, double x1, double y1) {
    if (path_builder.tellp() == 0) set_limits(x0, y0, x1, y1);
    else                           adjust_limits(x0, y0, x1, y1);
}

void SVGDisplay::moveto(double x, double y) {
    inkPoint(x, y);
    notePathBox(x, y, x, y);
    cur_x = x; cur_y = y;
    path_builder << "M " << x << " " << y << " ";
}

void SVGDisplay::rmoveto(double dx, double dy) {
    // rmoveto solo lo usa la maquetación de texto (TextLine: alineación y
    // sub/superíndices), nunca para construir paths. Debe mover únicamente el
    // cursor de texto, como moveto_nopath. Si escribiera en path_builder
    // ensuciaría el path de la figura siguiente: p.ej. arc() elige M o L según
    // si path_builder está vacío, y un "m" residual lo hacía dibujar una línea
    // espuria desde el punto del texto hasta el arco.
    cur_x += dx; cur_y += dy;
}

void SVGDisplay::lineto(double x, double y) {
    inkPoint(x, y);
    notePathBox(x, y, x, y);
    cur_x = x; cur_y = y;
    path_builder << "L " << x << " " << y << " ";
}

void SVGDisplay::rlineto(double dx, double dy) {
    cur_x += dx; cur_y += dy;
    path_builder << "l " << dx << " " << dy << " ";
}

void SVGDisplay::curveto(double x1, double y1, double x2, double y2, double x3, double y3) {
    inkPoint(x1, y1);
    inkPoint(x2, y2);
    inkPoint(x3, y3);
    // Los tres controles ACOTAN la cúbica (casco convexo), así que su caja
    // contiene a la curva. No es la caja ajustada, y no hace falta que lo sea.
    notePathBox(std::min(std::min(x1, x2), x3), std::min(std::min(y1, y2), y3),
                std::max(std::max(x1, x2), x3), std::max(std::max(y1, y2), y3));
    path_builder << "C " << x1 << " " << y1 << ", "
                 << x2 << " " << y2 << ", "
                 << x3 << " " << y3 << " ";
}

void SVGDisplay::arc(double x, double y, double w, double h, double startAng, double endAng) {
    if (h == 0) h = w;
    // §4.5/§4.9 — centro y semidiámetros conjugados de la elipse imagen. SVG es el
    // único backend que no puede recibir la matriz (el comando `A` exige
    // rx/ry/rotación), así que aquí sí hay que DECIDIR los ejes verdaderos, con el
    // SVD en forma cerrada. Antes se usaban |u| y |v| —los conjugados— como si
    // fueran los ejes, que solo coincide cuando u⊥v.
    double Cx, Cy, ux, uy, vx, vy;
    mt.ellipse_frame(x, y, w, h, Cx, Cy, ux, uy, vx, vy);
    noteInk(Cx - hypot(ux, vx), Cy - hypot(uy, vy));
    noteInk(Cx + hypot(ux, vx), Cy + hypot(uy, vy));
    notePathBox(Cx - hypot(ux, vx), Cy - hypot(uy, vy),
                Cx + hypot(ux, vx), Cy + hypot(uy, vy));
    double rx, ry, rot_deg;
    Matrix::ellipse_axes(ux, uy, vx, vy, rx, ry, rot_deg);

    // Los extremos se evalúan en el espacio LOCAL y se mapean con el marco, así
    // que valen para cualquier afín sin tocar los ángulos.
    auto pointAt = [&](double deg, double &px, double &py) {
        const double t = deg * M_PI / 180.0;
        px = Cx + ux * cos(t) + vx * sin(t);
        py = Cy + uy * cos(t) + vy * sin(t);
    };
    double startX, startY, endX, endY, midX, midY;
    pointAt(startAng, startX, startY);
    pointAt(endAng,   endX,   endY);
    pointAt(startAng + 180.0, midX, midY);

    // Barrido: lo fija el sentido en el espacio LOCAL, invertido si la matriz
    // refleja (determinante negativo). Antes salía de unos ángulos "corregidos"
    // que trataban el ángulo final como si fuera el barrido, y por eso un arco de
    // 190°→350° (160°) se dibujaba de 350°: casi el disco completo.
    const double sweep = endAng - startAng;
    const double det = ux * vy - uy * vx;
    const int sweepFlag = ((sweep >= 0) == (det >= 0)) ? 1 : 0;

    if (path_builder.tellp() == 0)
        path_builder << "M " << startX << " " << startY << " ";
    else
        path_builder << "L " << startX << " " << startY << " ";

    if (fabs(sweep) >= 360.0) {
        // SVG no admite un arco de 360°: se parte en dos mitades.
        path_builder << "A " << rx << " " << ry << " " << rot_deg << " 0 " << sweepFlag << " " << midX << " " << midY << " "
                     << "A " << rx << " " << ry << " " << rot_deg << " 0 " << sweepFlag << " " << startX << " " << startY << " ";
        cur_x = startX; cur_y = startY;
        stroke();
        return;
    }

    const int largeArcFlag = fabs(sweep) > 180.0 ? 1 : 0;

    path_builder << "A " << rx << " " << ry << " " << rot_deg << " "
                 << largeArcFlag << " " << sweepFlag << " "
                 << endX << " " << endY << " ";
    cur_x = endX; cur_y = endY;
    stroke();
}

void SVGDisplay::closepath() {
    if (dspstate.openpath) return;
    if (path_builder.tellp() == 0) return;
    path_builder << "Z ";
}

void SVGDisplay::stroke() {
    if (dspstate.openpath) return;
    if (path_builder.tellp() == 0) return; // No hay nada que dibujar

    // Emitir el path acumulado con los estilos actuales
    fprintf(file, "<path d=\"%s\" %s/>\n", path_builder.str().c_str(), getStyleAttributes().c_str());

    // Limpiar el búfer para el siguiente objeto
    path_builder.str("");
    path_builder.clear();
}

void SVGDisplay::line(double x1, double y1, double x2, double y2) {
    moveto(x1, y1);
    lineto(x2, y2);
    stroke();
}

void SVGDisplay::rect(double x1, double y1, double x2, double y2) {
    // (x1,y1)-(x2,y2) son las esquinas opuestas del rectángulo, igual que
    // en EPSDisplay/PDFDisplay (Rectangle::draw pasa llp/rup directamente).
    moveto(x1, y1);
    lineto(x2, y1);
    lineto(x2, y2);
    lineto(x1, y2);
    path_builder << "Z ";
    stroke();
}

void SVGDisplay::fracRule(double dy, double len, double lw) {
    // Raya de \frac (plan_frac.md). cur_x/cur_y están en coords de dispositivo Y-UP; el
    // <g scale(1,-1)> global las voltea al pintar, igual que cualquier path. Se emite un
    // <path> directo (M abs, l relativo) SIN pasar por path_builder ni por rmoveto/rlineto
    // —cuya pluma simulada no compone con el M/L absoluto del builder— y sin tocar la pluma.
    char colorBuf[10];
    sprintf(colorBuf, "#%06X", dspstate.linecolor);
    fprintf(file, "<path d=\"M %f %f l %f 0\" fill=\"none\" stroke=\"%s\" stroke-width=\"%f\"/>\n",
            cur_x, cur_y + dy, len, colorBuf, lw);
}

void SVGDisplay::penSegment(double dx1, double dy1, double dx2, double dy2, double lw) {
    // Como fracRule, con los dos extremos libres y sin tocar la pluma.
    char colorBuf[10];
    sprintf(colorBuf, "#%06X", dspstate.linecolor);
    fprintf(file, "<path d=\"M %f %f L %f %f\" fill=\"none\" stroke=\"%s\" stroke-width=\"%f\"/>\n",
            cur_x + dx1, cur_y + dy1, cur_x + dx2, cur_y + dy2, colorBuf, lw);
}

void SVGDisplay::dot(double x, double y, double r) {
    // r = RADIO del marcador en unidades de dispositivo (§4.6). La posición la
    // transforma el marco; el tamaño NO (físico). Relleno (disco) o contorno
    // (círculo abierto) según el estado de relleno (§4.6): dot(r)=disco;
    // dot(r,color=c) sin fill=abierto (trazo en color de línea).
    inkPoint(x, y);
    char colorBuf[10];
    if (dspstate.fill) {
        sprintf(colorBuf, "#%06X", dspstate.fillcolor);
        fprintf(file, "<circle cx=\"%f\" cy=\"%f\" r=\"%f\" fill=\"%s\" />\n", x, y, r, colorBuf);
    } else {
        sprintf(colorBuf, "#%06X", dspstate.linecolor);
        fprintf(file, "<circle cx=\"%f\" cy=\"%f\" r=\"%f\" fill=\"none\" stroke=\"%s\" stroke-width=\"%f\" />\n",
                x, y, r, colorBuf, dspstate.line_width_pt);
    }
}

void SVGDisplay::marker(double x, double y, const MarkerShape &shape, double size, double dirx, double diry) {
    // Marcadores físicos (§4.11): forma en unidades de dispositivo (size), en cada
    // subtrayecto de markers.h. Rellenable (cuadrado/rombo/flecha) -> <polygon>
    // con el color de relleno; no-rellenable (cruz/x) -> <polyline> sin relleno,
    // trazo en color de línea (igual convención que dot).
    // El ángulo se calcula transformando la tangente EN MUNDO (dirx,diry) por el
    // marco (dos puntos), en el MISMO espacio mt donde se emiten las coordenadas.
    // Por eso el flip global scale(1,-1) del <g> raíz no requiere corrección de
    // signo: espeja la forma y su orientación juntas (a diferencia de un rotate()
    // como atributo SVG, que sí operaría en el espacio ya flipeado).
    double ax = x, ay = y;
    inkPoint(ax, ay);
    double angle = 0;
    if (dirx != 0 || diry != 0) {
        double bx = x + dirx, by = y + diry;
        mt.transform(bx, by);
        angle = atan2(by - ay, bx - ax);
    }
    char colorBuf[10];
    double ca = cos(angle), sa = sin(angle);
    for (const auto &sub : shape.subpaths) {
        if (sub.empty()) continue;
        std::ostringstream pts;
        for (const auto &u : sub) {
            double dx = ax + size * (u.x * ca - u.y * sa);
            double dy = ay + size * (u.x * sa + u.y * ca);
            pts << dx << "," << dy << " ";
        }
        if (shape.fillable && dspstate.fill) {
            sprintf(colorBuf, "#%06X", dspstate.fillcolor);
            fprintf(file, "<polygon points=\"%s\" fill=\"%s\" />\n", pts.str().c_str(), colorBuf);
        } else {
            sprintf(colorBuf, "#%06X", dspstate.linecolor);
            // <polygon> es la polilínea CERRADA de SVG: con fill="none" traza el
            // mismo contorno, pero con unión en el punto de cierre en vez de dos
            // tapas (ver markerSubpathIsLoop). La cruz y la equis no son lazos y
            // siguen saliendo como <polyline>.
            // stroke-miterlimit EXPLÍCITO, y con un valor elegido, no heredado:
            // SVG trae 4 por default y PostScript/PDF traen 10, así que el mismo
            // marcador se dibujaba DISTINTO según el formato. Y ninguno de los dos
            // defaults sirve: la punta de la flecha pide 5.1 (1/sen(11.3°)) y las
            // lengüetas piden 6.25 (1/sen(9.2°)). Con 4 se bisela todo —punta
            // chata—; con 10 se afila todo y a las lengüetas les salen PÚAS.
            // 5.5 cae entre ambas: punta en punta, lengüetas biseladas.
            fprintf(file, "<%s points=\"%s\" fill=\"none\" stroke=\"%s\" stroke-width=\"%f\" stroke-miterlimit=\"5.5\" />\n",
                    markerSubpathIsLoop(sub) ? "polygon" : "polyline",
                    pts.str().c_str(), colorBuf, dspstate.line_width_pt);
        }
    }
}

void SVGDisplay::brace(double x0, double y0, double x1, double y1,
                       double depth, double tip) {
    // Ver EPSDisplay::brace: los extremos van a dispositivo y la geometría sale de
    // brace.h. ⚠️ Aquí NO hay nada que resolver aparte —a diferencia de los arcos,
    // donde SVG tiene que sacar los ejes con un SVD porque su comando `A` no admite
    // matriz—: la llave viaja como cúbicas, y una cúbica sí es cerrada bajo afín.
    // Ésa es media razón para haberla hecho de Béziers y no de arcos.
    double ax = x0, ay = y0, bx = x1, by = y1;
    inkPoint(ax, ay);
    inkPoint(bx, by);
    point st;
    std::vector<BraceSeg> segs = bracePlaced(ax, ay, bx, by, depth, tip, st);
    if (segs.empty())
        return;
    bool saved_fill = dspstate.fill;
    dspstate.fill = false;              // una llave se traza, no se rellena
    std::ostringstream d;
    d << "M " << st.x << "," << st.y;
    for (const auto &s : segs) {
        noteInk(s.to.x, s.to.y);
        if (s.curve)
            d << " C " << s.c1.x << "," << s.c1.y
              << " "   << s.c2.x << "," << s.c2.y
              << " "   << s.to.x << "," << s.to.y;
        else
            d << " L " << s.to.x << "," << s.to.y;
    }
    fprintf(file, "<path d=\"%s\" %s/>\n",
            d.str().c_str(), getStyleAttributes().c_str());
    dspstate.fill = saved_fill;
}

// -------------------------------------------------------------
// TRADUCCIÓN DE FUENTES SIMBÓLICAS A UNICODE
// El parser codifica letras griegas y símbolos matemáticos como bytes de las
// fuentes Symbol (Adobe) o CMMI (TeX). SVG no dispone de esas fuentes, así que
// se traducen a los puntos de código Unicode equivalentes, que cualquier fuente
// del sistema renderiza. Los mapas byte->Unicode (symbolUnicode/cmmiUnicode)
// viven ahora en text_parser.cpp y los comparten los tres backends.
// -------------------------------------------------------------

// Codifica un punto de código Unicode como UTF-8.
static void appendUTF8(std::string &out, unsigned int cp) {
    if (cp < 0x80) {
        out += (char)cp;
    } else if (cp < 0x800) {
        out += (char)(0xC0 | (cp >> 6));
        out += (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += (char)(0xE0 | (cp >> 12));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    } else {
        // 4 bytes: el plano de itálica matemática (U+1D434/U+1D44E, P2) está FUERA
        // del BMP. Sin esta rama, `0xE0 | (cp >> 12)` desbordaba —para U+1D438 daba
        // 0xFD— y el SVG dejaba de ser UTF-8 válido (lo cazó inkscape: "Input is
        // not proper UTF-8"). Mismo defecto que tenía el encoder de PDFDisplay.
        out += (char)(0xF0 | (cp >> 18));
        out += (char)(0x80 | ((cp >> 12) & 0x3F));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    }
}

// Familias de fuente con métricas compatibles con las base-14 (Times,
// Helvetica, Courier) que usan las tablas de anchos de text.cpp. Se listan
// primero las fuentes con métricas idénticas (Liberation/Nimbus son
// métrica-compatibles) para que el avance de cur_x calculado coincida con el
// ancho realmente renderizado y el texto no se encabalgue ni se separe de más.
static const char *kSerifFamily =
    "'Times New Roman', Times, 'Liberation Serif', 'Nimbus Roman', serif";
static const char *kSansFamily =
    "Helvetica, Arial, 'Liberation Sans', 'Nimbus Sans', sans-serif";
static const char *kMonoFamily =
    "'Courier New', Courier, 'Liberation Mono', 'Nimbus Mono', monospace";

// Traduce la cara de fuente de MetaGráfica a atributos SVG.
static void svgFontAttrs(FontFace f, const char *&family,
                         const char *&style, const char *&weight) {
    family = kSerifFamily; style = "normal"; weight = "normal";
    switch (f) {
    case FN_SERIF_ITALIC:          style = "italic"; break;
    case FN_SERIF_BOLD:            weight = "bold"; break;
    case FN_SERIF_ITALIC_BOLD:     style = "italic"; weight = "bold"; break;
    case FN_SANSERIF:              family = kSansFamily; break;
    case FN_SANSERIF_ITALIC:       family = kSansFamily; style = "italic"; break;
    case FN_SANSERIF_BOLD:         family = kSansFamily; weight = "bold"; break;
    case FN_SANSERIF_ITALIC_BOLD:  family = kSansFamily; style = "italic"; weight = "bold"; break;
    case FN_COURIER:               family = kMonoFamily; break;
    case FN_COURIER_ITALIC:        family = kMonoFamily; style = "italic"; break;
    case FN_COURIER_BOLD:          family = kMonoFamily; weight = "bold"; break;
    case FN_COURIER_ITALIC_BOLD:   family = kMonoFamily; style = "italic"; weight = "bold"; break;
    case FN_SYMBOL:                break;                       // griego/símbolos, recto
    case FN_TEX_CMMI:              style = "italic"; break;     // matemática itálica
    default:                       break;                       // FN_SERIF / FN_DEFAULT
    }
}

// Codifica bytes en base64 estándar (para el data-URI del @font-face).
static void appendBase64(std::string &out, const unsigned char *data, unsigned int len) {
    static const char *T =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    unsigned int i = 0;
    for (; i + 3 <= len; i += 3) {
        unsigned int n = (data[i] << 16) | (data[i + 1] << 8) | data[i + 2];
        out += T[(n >> 18) & 63]; out += T[(n >> 12) & 63];
        out += T[(n >> 6) & 63];  out += T[n & 63];
    }
    if (len - i == 1) {
        unsigned int n = data[i] << 16;
        out += T[(n >> 18) & 63]; out += T[(n >> 12) & 63]; out += "==";
    } else if (len - i == 2) {
        unsigned int n = (data[i] << 16) | (data[i + 1] << 8);
        out += T[(n >> 18) & 63]; out += T[(n >> 12) & 63];
        out += T[(n >> 6) & 63];  out += "=";
    }
}

// ¿El run FN_TEX_CMMI es griego? (todos sus bytes están en cmmiUnicode, es decir,
// son glifos del subset LM Math). Los runs griegos son de un carácter; se
// generaliza por robustez. Cadena vacía = no.

// Emite el @font-face con LM Math embebida (base64 data-URI), una sola vez, para
// que el griego salga en Computer Modern sin recursos externos.
void SVGDisplay::ensureMathFont() {
    if (math_font_emitted) return;
    math_font_emitted = true;
    std::string b64;
    b64.reserve((g_lmmath_ttf_len + 2) / 3 * 4);
    appendBase64(b64, g_lmmath_ttf, g_lmmath_ttf_len);
    fprintf(file,
            "<defs><style type=\"text/css\">@font-face{font-family:'MGMath';"
            "src:url(data:font/ttf;base64,%s) format('truetype');}</style></defs>\n",
            b64.c_str());
}

std::string SVGDisplay::renderText(const std::string &s) {
    bool symbolic = (dspstate.fontFace == FN_SYMBOL ||
                     dspstate.fontFace == FN_TEX_CMMI);
    const std::map<unsigned char, unsigned int> *umap = nullptr;
    if (dspstate.fontFace == FN_SYMBOL)        umap = &symbolUnicode();
    else if (dspstate.fontFace == FN_TEX_CMMI) umap = &cmmiUnicode();

    std::string out;
    for (unsigned char c : s) {
        unsigned int cp = c;  // por defecto: byte como punto de código Latin-1
        // Ranuras 1..28 (kExtraTextGlyphs, §14.4): son controles C0 que llevan un
        // carácter de texto fuera de Latin-1. SVG es UTF-8 nativo, así que se
        // emite su codepoint tal cual — sin codificación intermedia ni pérdida.
        if (c > 0 && c < 32) {
            const ExtraGlyph *e = extraGlyphForSlot(c);
            if (e) cp = e->codepoint;
        }
        if (symbolic && umap) {
            auto it = umap->find(c);
            if (it != umap->end()) cp = it->second;  // griego/símbolo -> Unicode
            // si no está en la tabla (p.ej. dígito latino en un run CMMI) se
            // deja el byte tal cual, que se renderiza en la cara itálica.
        }
        switch (cp) {
        case '&':  out += "&amp;";  break;
        case '<':  out += "&lt;";   break;
        case '>':  out += "&gt;";   break;
        case '"':  out += "&quot;"; break;
        case '\'': out += "&apos;"; break;
        default:   appendUTF8(out, cp);
        }
    }
    return out;
}

void SVGDisplay::text(string s) {
    // El texto se dibuja en (cur_x, cur_y), la última posición alcanzada por
    // moveto/moveto_nopath (igual que PS usa el "current point" para show).
    // Para que las letras no salgan reflejadas bajo el scale(1,-1) global,
    // el <text> lleva su propio scale(1,-1) local; por eso "y" se da en
    // negativo, de forma que ese segundo flip lo deje en cur_y.
    const char *family, *style, *weight;
    svgFontAttrs(dspstate.fontFace, family, style, weight);

    // Runs math: se parten en SEGMENTOS homogéneos, con el mismo criterio que EPS
    // y PDF. Un byte que está en la tabla Unicode de su cara (cmmiUnicode para
    // FN_TEX_CMMI, symbolUnicode para FN_SYMBOL) tiene glifo en el subset de LM
    // Math y va con la fuente embebida, en forma RECTA (los glifos de CM ya son la
    // forma matemática; aplicar italic daría faux-italic). Los que no —espacios,
    // '=', dígitos, paréntesis— caen al serif del sistema.
    //
    // Antes bastaba una decisión por RUN (`isCmmiGreekRun`, todo o nada) porque los
    // runs eran homogéneos por construcción: el latino de math iba a Times-Italic y
    // nunca compartía run con el griego. Con P2 el latino entró a LM Math y el
    // default de `$…$` volvió a FN_TEX_CMMI, así que un run ya mezcla ("E = mc":
    // las letras sí, el " = " no) y hay que partirlo.
    const std::map<unsigned char, unsigned int> *umap = nullptr;
    if (dspstate.fontFace == FN_SYMBOL)        umap = &symbolUnicode();
    else if (dspstate.fontFace == FN_TEX_CMMI) umap = &cmmiUnicode();

    // ⚠️ ensureMathFont() ESCRIBE al archivo (el <defs> con el @font-face), así que
    // tiene que llamarse ANTES de abrir el <text>: hacerlo dentro del lazo de
    // tspans metía el bloque <style> en mitad del elemento, y el primer rótulo
    // salía en pantalla como "@fo…". Se decide aquí, de una pasada.
    if (umap) {
      for (unsigned char c : s)
        if (umap->count(c)) { ensureMathFont(); break; }
    }

    char colorBuf[10];
    sprintf(colorBuf, "#%06X", dspstate.linecolor);

    const char *anchor = "start";
    if (dspstate.text_align == 1) anchor = "middle";
    else if (dspstate.text_align == 2) anchor = "end";

    double size = dspstate.fontSize * relfontsize;

    // §19: los glifos honran la rotación de la matriz de MUNDO (`rotate 90 text(...)`).
    // El ángulo = dirección del eje x transformado por mt; si ≠0 se envuelve el
    // <text> en un <g rotate> alrededor del ancla (cur_x, cur_y), igual que
    // deviceRotate. mt sin rotación (caso común) → ang≈0 → sin envoltura.
    double ox = 0, oy = 0, ux = 1, uy = 0;
    mt.transform(ox, oy); mt.transform(ux, uy);
    double ang = atan2(uy - oy, ux - ox) * 180.0 / M_PI;
    bool rot = fabs(ang) > 0.01;
    if (rot) fprintf(file, "<g transform=\"rotate(%f, %f, %f)\">\n", ang, cur_x, cur_y);
    // xml:space="preserve" SOLO cuando hace falta: el renderizador SVG recorta el
    // espacio INICIAL del contenido de un <text> (y colapsa los dobles). Pasa cuando
    // un run separado —tras un grupo `{/i…}`— empieza con espacio: " or…" salía pegado
    // ("colornameor"). EPS/PDF nunca lo sufren (el espacio va en el literal). Se pone
    // condicional para NO churnear los ~38 SVG del corpus que no tienen ese caso; los
    // espacios INTERNOS de un run (p.ej. math "E = m c", un solo <text>) ya se
    // preservan sin el atributo. (§14.4.)
    const char *wsattr =
        (!s.empty() && (s.front() == ' ' || s.find("  ") != std::string::npos))
            ? " xml:space=\"preserve\"" : "";
    fprintf(file,
            "<text x=\"%f\" y=\"%f\" transform=\"scale(1, -1)\" text-anchor=\"%s\" "
            "fill=\"%s\" font-size=\"%f\"%s>",
            cur_x, -cur_y, anchor, colorBuf, size, wsattr);
    // Un <tspan> por segmento homogéneo. SIEMPRE al menos uno, aunque no haya nada
    // que partir: así el nº de tspans es comparable 1:1 con los `show` de EPS y los
    // `Tj` de PDF, que es el invariante de texto de la Capa 3 del harness.
    size_t bi = 0, bn = s.size();
    do {
      bool math = umap && umap->count((unsigned char)s[bi]) > 0;
      size_t bj = bi;
      while (bj < bn && (umap && umap->count((unsigned char)s[bj]) > 0) == math) bj++;
      const char *fam = family, *sty = style;
      if (math) {
        // El @font-face ya se emitió arriba. El respaldo es para los visores que no cargan
        // fuentes incrustadas (rsvg-convert, Inkscape): sin él caían a una sans de dígitos
        // más anchos, y `20°` salía encimado. Los de Times miden lo mismo que los de LM Math.
        fam = "'MGMath', 'Latin Modern Math', 'Times New Roman', Times, 'Liberation Serif', "
              "'Nimbus Roman', serif";
        sty = "normal";
      }
      fprintf(file, "<tspan font-family=\"%s\" font-style=\"%s\" font-weight=\"%s\">%s</tspan>",
              fam, sty, weight, renderText(s.substr(bi, bj - bi)).c_str());
      bi = bj;
    } while (bi < bn);
    fprintf(file, "</text>\n");
    if (rot) fprintf(file, "</g>\n");

    // Avanzar cur_x igual que el "current point" de PostScript tras show, para
    // que los runs siguientes de la misma línea (p.ej. "Cosine ", pi, "/2") no
    // se encABALguen. El ancho se obtiene de las métricas de fuente.
    TextState ts;
    ts.font_face = dspstate.fontFace;
    ts.font_size = relfontsize;
    ts.script = 0;
    cur_x += text_width(ts, s) * dspstate.fontSize;
}

// El <g> recortado se abre con el mismo criterio que save(): los grupos que se abran dentro
// se cierran con él.
void SVGDisplay::deviceClip(const Path &p, bool bezier) {
    const int id = ++clip_count;
    fprintf(file, "<defs><clipPath id=\"mgclip%d\"><path d=\"M %f %f", id, p[0].x, p[0].y);
    if (bezier)
        for (size_t i = 1; i + 2 < p.size(); i += 3)
            fprintf(file, " C %f %f, %f %f, %f %f", p[i].x, p[i].y, p[i+1].x, p[i+1].y,
                    p[i+2].x, p[i+2].y);
    else
        for (size_t i = 1; i < p.size(); i++)
            fprintf(file, " L %f %f", p[i].x, p[i].y);
    fprintf(file, " Z\"/></clipPath></defs>\n");
    group_stack.push(current_open_groups);
    current_open_groups = 0;
    fprintf(file, "<g clip-path=\"url(#mgclip%d)\">\n", id);
}

void SVGDisplay::deviceClipEnd() { restore(); }
