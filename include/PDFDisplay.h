/*
       File:  PDFDisplay.h
              Implementation of graphics items in PDF via libharu.
MetaGrafica:  Human descriptive language to generate publication quality
              Display in PostScript.
Copyright (c) 1988-2026 Alejandro Aguilar Sierra (algsierra@gmail.com)
Antecedents: Version 0.0 1988 Pascal and Assembler, first published paper. 
			 Version 1.0 1991 C, first published book.
			 Version 2.0 1999-2024 C++ STL, EPS only, three published books. 
			 
 This file is part of MetaGrafica.
 Licensed under the GNU General Public License v3.0 (see LICENSE file).
*/
#if !defined(MG_PDFDISPLAY_H)
#define MG_PDFDISPLAY_H

#include "Display.h"
#include "hpdf.h"
#include <set>

class PDFDisplay : public Display {

public:
  PDFDisplay(std::string filename);
  ~PDFDisplay() {}

  void start() override;
  void end() override;
  void stroke() override;

  void closepath() override;
  void save() override;
  void restore() override;

  void pushDrawState() override;
  void popDrawState() override;

  void setLineWidth(double) override;
  void setLineColor(int lc) override;
  void setOpenPath(bool op) override;

  void structureDefBegin(std::string) override {}
  void structureDefEnd() override {}

protected:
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

  void applyDash() override;
  void applyLineCap() override;
  void applyLineJoin() override;
  void plainStroke();

private:
  void applyFillColor();
  void applyStrokeColor();
  void prepareDraw();  // aplica colores antes de iniciar un path (PAGE_DESCRIPTION)

  // Relleno con patrón de tramado. libharu exige GSave en PAGE_DESCRIPTION (no
  // dentro de un path), así que se abre antes de construir el path y se cierra
  // tras el recorte. ensurePatternGSave() lo abre una sola vez; hatchCurrentPath()
  // recorta al path actual (operador W) y dibuja las líneas dentro del bbox.
  void ensurePatternGSave();
  void hatchCurrentPath();
  void gradientCurrentPath();
  bool clip_pending = false;
  // Path abierto (compound §9.4) que aún NO tiene punto: setOpenPath deja la página
  // en PATH_OBJECT sin cursor, así que el PRIMER trazo debe abrir con MoveTo aunque
  // openpath ya sea true. Sin esto, un `arc` primero en el compound (que en path
  // continuado usa LineTo) hacía un LineTo sin MoveTo → HPDF_PAGE_INVALID_GMODE.
  bool openpath_empty = false;

  std::string filename;

  HPDF_Doc  pdf  = nullptr;
  HPDF_Page page = nullptr;

  // Current position in page space (tracked for rmoveto/rlineto)
  double cur_x = 0.0f, cur_y = 0.0f;

  // Cara que pidió setFontFace (nombre base-14 + codificación) y su HPDF_Font, que se
  // resuelve PEREZOSAMENTE en textFont(), al armar el primer trozo que la usa. Pedirla
  // en setFontFace creaba el objeto de fuente aunque nunca se dibujara con ella, y con
  // fuentes incrustadas eso son ~2 KB de subset vacío por figura (turning_points).
  const char* cur_fname = nullptr;
  const char* cur_enc   = nullptr;
  HPDF_Font current_font = nullptr;
  HPDF_Font textFont();

  // Las cuatro Times se INCRUSTAN como Nimbus Roman (font_nimbus_ttf.h); el resto de
  // las base-14 se sigue nombrando. Se cargan al primer uso, una vez por documento.
  const char* nimbus_face[4] = { nullptr, nullptr, nullptr, nullptr };
  HPDF_Font getFont(const char* fname, const char* enc);
  HPDF_Font getUnicodeFont(const char *face);
  // La misma Nimbus pedida en UTF-8, para los glifos que WinAnsi no sabe nombrar
  // (el signo menos y las ranuras sin byte CP1252); nullptr si la cara vigente no es
  // una Times incrustada.
  HPDF_Font nimbusUTF8();

  // Cara vigente en el DISPOSITIVO, gemela de `current_font` y FUERA de dspstate:
  // sobrevive a push/popDrawState, que es justo lo que la hace útil como guard.
  // Ver el comentario de setFontFace.
  FontFace dev_face = FN_NOFACE;

  // Face name for embedded Latin Modern Math TTF (from HPDF_LoadTTFontFromMemory)
  const char* lmmath_face = nullptr;
  std::set<HPDF_Font> unicode_fonts;  // las que ya llevan la tabla ToUnicode corregida
};

#endif
