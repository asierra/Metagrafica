/*
       File:  SVGDisplay.h
              Implementation of graphics items like primitives, attributes and
              transformations in Scalable Vector Graphics (SVG).
MetaGrafica:  Human descriptive language to generate publication quality
              Display in PostScript.
Copyright (c) 1988-2026 Alejandro Aguilar Sierra (algsierra@gmail.com)
Antecedents: Version 0.0 1988 Pascal and Assembler, first published paper. 
			 Version 1.0 1991 C, first published book.
			 Version 2.0 1999-2024 C++ STL, EPS only, three published books. 
			 
 This file is part of MetaGrafica.
 Licensed under the GNU General Public License v3.0 (see LICENSE file).
*/
#if !defined(MG_SVGDISPLAY_H)
#define MG_SVGDISPLAY_H

#include <stdio.h>
#include <stack>
#include <sstream>
#include <string>
#include <set>

#include "Display.h"
#include "mgflags.h"

class SVGDisplay: public Display {

 public:
  SVGDisplay(std::string filename);

  MGFlags flags;

  ~SVGDisplay() {
    if (file) { fflush(file); fclose(file); file = nullptr; }
  }

  void start() override;
  void end() override;
  void stroke() override;

  void closepath() override;
  void save() override;
  void restore() override;

  void setLineWidth(double) override;
  void setLineColor(int lc) override;
  void setOpenPath(bool op) override;

  void structureDefBegin(std::string) override;
  void structureDefEnd() override;

 protected:
  // Primitivas de dibujo
  void moveto_nopath(double, double) override;
  void moveto(double, double) override;
  void rmoveto(double, double) override;
  void lineto(double, double) override;
  void rlineto(double, double) override;
  void line(double, double, double, double) override;
  void rect(double, double, double, double) override;
  void fracRule(double dy, double len, double lw) override;
  void penSegment(double dx1, double dy1, double dx2, double dy2, double lw) override;
  void curveto(double, double, double, double, double, double) override;
  void text(std::string) override;
  void setFontSize(double p) override;
  void setFontFace(FontFace face) override;
  void arc(double x, double y, double rx, double ry, double startAng, double endAng) override;
  void dot(double x, double y, double r) override;
  void marker(double x, double y, const MarkerShape &shape, double size, double dirx, double diry) override;
  void brace(double x0, double y0, double x1, double y1, double depth, double tip) override;

  void deviceTranslate(double x, double y) override;
  void deviceScale(double x, double y) override;
  void deviceShear(double x, double y) override;
  void deviceRotate(double angle) override;
  void deviceClip(const Path &p, bool bezier) override;
  void deviceClipEnd() override;

 private:
  // Helpers internos para generar el estilo SVG basado en dspstate
  std::string getStyleAttributes();
  std::string escapeXML(const std::string& data);
  // Convierte un run de texto a UTF-8 seguro para XML según la cara de fuente
  // actual: para FN_SYMBOL/FN_TEX_CMMI traduce los bytes a caracteres Unicode
  // (letras griegas, símbolos matemáticos); para el resto reinterpreta Latin-1.
  std::string renderText(const std::string& s);
  // Ancho de trazo en puntos para el estado actual (ver definición).
  double strokeWidth();
  // Color de relleno como hex de 6 dígitos (sin '#'), desde fillcolor/fillgray.
  std::string fillColorHex();
  // Garantiza que exista un <pattern> de tramado para este patrón/color (lo
  // emite en un <defs> la primera vez) y devuelve su id. "" si fp está vacío.
  std::string ensureHatchPattern(const FillPattern &fp);

  // §4.14: emite (una vez por combinación paradas+eje) un <linearGradient> y
  // devuelve su id. El eje va en `userSpaceOnUse` con coordenadas calculadas, NO
  // en el `objectBoundingBox` por default de SVG: ver el comentario de Gradient
  // en primitives.h — objectBoundingBox sesga el ángulo en cajas no cuadradas y
  // haría que este backend discrepara de EPS y PDF.
  std::string ensureGradient();

  // bbox del path EN CURSO, en dispositivo. EPS y PDF lo llevan desde siempre
  // (lo pide el barrido del tramado); SVG no lo necesitaba porque su <pattern>
  // teja y recorta solo, pero el gradiente sí necesita el marco de la forma. La
  // regla —"si el builder está vacío, este punto ARRANCA la caja"— no depende
  // del bookkeeping de openpath, que aquí no se lleva igual que allá.
  void notePathBox(double x0, double y0, double x1, double y1);
  // Emite (una sola vez) el @font-face con Latin Modern Math embebida en base64,
  // para que el griego matemático salga en Computer Modern en cualquier visor
  // sin recursos externos. Se llama al dibujar el primer run griego.
  void ensureMathFont();

  std::string filename;
  FILE *file = nullptr;

  // Posición actual (en espacio ya transformado), para <text x= y=>,
  // igual que cur_x/cur_y en PDFDisplay.
  double cur_x = 0, cur_y = 0;

  std::ostringstream path_builder; // Búfer para acumular los comandos del path actual
  std::stack<int> group_stack;     // Rastrea cuántas etiquetas <g> abrir por cada save()
  int current_open_groups = 0;     // Etiquetas <g> abiertas en el entorno actual
  std::set<std::string> emitted_patterns; // ids de <pattern> ya emitidos (dedup)
  int clip_count = 0;                       // para el id de cada <clipPath>
  bool math_font_emitted = false;          // @font-face de LM Math ya emitido (perezoso)
};

#endif
