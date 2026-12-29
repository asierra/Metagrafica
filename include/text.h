/*
       File:  text.h
              Text operations.
MetaGrafica:  Human descriptive language to generate publication quality
              Display in PostScript.
Copyright (c) 1988-2026 Alejandro Aguilar Sierra (algsierra@gmail.com)
Antecedents: Version 0.0 1988 Pascal and Assembler, first published paper. 
			 Version 1.0 1991 C, first published book.
			 Version 2.0 1999-2024 C++ STL, EPS only, three published books. 
			 
 This file is part of MetaGrafica.
 Licensed under the GNU General Public License v3.0 (see LICENSE file).
*/

#if !defined(MG_TEXT_H)
#define MG_TEXT_H

#include <string>

#include<map>

#include <vector>
#include <memory>
#include "primitives.h"

// Font properties, bit code:: sanserif = 04, weight = 02, slant = 01
// default 0,0,0,0
// serif italic 1
// serif bold 10
// serif italic bold 11
// sanserif 100
// sanserif italic 101
// sanserif bold 110
// sanserif italic bold 111
enum FontFace {
  FN_DEFAULT,
  FN_SERIF=0,
  FN_SERIF_ITALIC,
  FN_SERIF_BOLD,
  FN_SERIF_ITALIC_BOLD,
  FN_SANSERIF,
  FN_SANSERIF_ITALIC,
  FN_SANSERIF_BOLD,
  FN_SANSERIF_ITALIC_BOLD,
  FN_COURIER,
  FN_COURIER_ITALIC,
  FN_COURIER_BOLD,
  FN_COURIER_ITALIC_BOLD,
  FN_SYMBOL,
  FN_TEX_CMMI,
  FN_ITALIC = 1,
  FN_BOLD = 2,
  FN_TIMES_ROMAN=FN_SERIF,
  FN_TIMES_ITALIC=FN_SERIF_ITALIC,
  FN_TIMES_ROMAN_BOLD=FN_SERIF_BOLD,
  FN_TIMES_ITALIC_BOLD=FN_SERIF_ITALIC_BOLD,
  // «Hereda la cara AMBIENTE»: la familia se conoce al dibujar, no al compilar. Es -4
  // para que los dos bits bajos queden libres: FN_NOFACE|FN_BOLD es «la ambiente, en
  // negrita» y sigue siendo negativo. Lo resuelve resolve_face.
  FN_NOFACE=-4,
};

// Cara concreta de un trozo dada la ambiente (Times-Roman si nadie fijó ninguna). La
// usan por igual quien DIBUJA y quien MIDE: si difieren, la alineación se va de sitio.
inline FontFace resolve_face(FontFace face, FontFace ambient) {
  if (face >= 0) return face;
  const int bits = face & (FN_ITALIC | FN_BOLD);
  if (ambient < 0) ambient = FN_TIMES_ROMAN;
  if (bits && ambient >= FN_SYMBOL) ambient = FN_TIMES_ROMAN;   // sin variantes de estilo
  return (FontFace)(ambient | bits);
}


using FontMetricsMap = std::map<unsigned char, int>;


struct TextState {
  TextState() { font_face = FN_DEFAULT; font_size = 1; script = 0; rise = 0; pre_space = 0; indice = -1; }

  FontFace font_face;

  // This is a relative font size, the real size is property of the
  // external device
  double font_size;

  // Profundidad de índice: 0 fuera de sub/superíndice, 1 dentro, 2 en un índice de índice…
  int script;

  // Elevación de la línea base del trozo sobre la del renglón, en em (negativa = baja).
  // ACUMULADA: el 2 de `x_{n^2}` suma lo que baja la n y lo que sube él sobre ella.
  double rise;

  // Espacio matemático ANTES de este run, en em (plan_text_space, Parte B): lo pone
  // la tabla de clases TeX (Ord/Rel/Bin/…) en parse-time. Es propiedad del RUN, no
  // del glifo: TextLine::width() lo suma y TextLine::draw() lo aplica (rmoveto) antes
  // de dibujar el run. Entra en operator== para que dos runs con espaciado distinto
  // NO se fusionen al acumular (colapsaría dos espacios en uno).
  double pre_space;

  // Solo lo usa el analizador: item del renglón donde empezó el índice que abrió este
  // estado, o -1. No es una propiedad del trozo, así que no entra en operator==.
  int indice;

  bool operator==( const TextState& other ) const {
        return font_face == other.font_face &&
               font_size    == other.font_size    &&
               script    == other.script &&
               rise      == other.rise &&
               pre_space == other.pre_space;
  }
  std::string str() { return "Face " + std::to_string(font_face) +
    " Size " + std::to_string(font_size) +
    " Script " + std::to_string(script) +
    " Pre " + std::to_string(pre_space); }
};

// Ancho de una cadena en unidades em relativas (multiplicar por el tamaño de
// fuente del dispositivo para obtener puntos). Definido en text.cpp.
double text_width(TextState ts, std::string s);

constexpr double fn_relsz_script = 0.7;
constexpr double kSupShift = 0.363;  // corrimiento de superíndice, en em de su base (el de TeX en texto)
constexpr double kSubShift = 0.14;   // corrimiento de subíndice
constexpr double fn_relsz_big = 1.5;
constexpr double fn_relsz_small = 0.5;



/** 
   Single font single line text.
 */
class Text : public GraphicsItem {
public:
  Text() : GraphicsItem(GI_TEXT) { }

  void draw(Display &) override;


  void setText(std::string s) { text = s; }
  void addText(std::string s) { text.append(s); }
  std::string getText() const { return text; }

  void setState(TextState s) { textstate = s; }
  TextState getState() const { return textstate; }
  void setFontFace(FontFace face) { textstate.font_face = face; }

  size_t length() const { return text.length(); }

private:
  std::string text;
  TextState textstate;
};


/**
   Lo que va en un renglón sin ser un trozo de texto (Fraction, Accent). Se compone como si
   estuviera solo y a tamaño pleno; el renglón le pone la entradilla math (`pre_space`) y,
   dentro de un índice, la escala y la elevación.
 */
class InlineItem : public GraphicsItem {
public:
  using GraphicsItem::GraphicsItem;
  virtual double width(FontFace ambient) = 0;
  virtual void vExtent(double &ascent, double &descent) = 0;

  // Entradilla (em) antes del item: la pone la tabla de clases de TeX al analizar.
  void setPreSpace(double p) { pre_space = p; }
  double preSpace() const { return pre_space; }

  // Tamaño y elevación del índice en el que va, tomados del estado del texto.
  void setScript(const TextState &ts) { escala = ts.font_size; rise = ts.rise; }
  double scale() const { return escala; }
  double getRise() const { return rise; }
  void addRise(double d) { rise += d; }

private:
  double pre_space = 0;
  double escala = 1;
  double rise = 0;
};


/**
   A text line starts in the pen position and can include text with
   different font faces or sizes.
 */
class TextLine : public GraphicsItem {
public:
  TextLine() : GraphicsItem(GI_TEXTLINE) { }

  void draw(Display &) override;

  // Un renglón es una secuencia de items INLINE: hoy trozos de Text (una cara,
  // un pre_space), y —desde \frac inline (plan_frac.md)— también composiciones 2-D
  // como Fraction. El contenedor es de GraphicsItem genérico para que un átomo no
  // homogéneo (fracción) conviva en la línea entre trozos de texto; addText sigue
  // aceptando Text (upcast implícito) para no tocar los cientos de sitios que ya
  // empujan trozos, y addItem entra para lo demás.
  void addText(std::unique_ptr<Text> t) { textline.push_back(std::move(t)); }
  void addItem(std::unique_ptr<GraphicsItem> g) { textline.push_back(std::move(g)); }

  size_t length() const { return textline.size(); }

  // Acceso de solo lectura a un item, para las composiciones que necesitan mirar
  // dentro de su hijo (Accent, que afina la altura de la marca sobre una letra
  // suelta). No cede propiedad.
  GraphicsItem *itemAt(size_t i) const { return i < textline.size() ? textline[i].get() : nullptr; }

  double width(FontFace ambient);

  // Extensión vertical (em, relativa al tamaño base): cuánto sube (ascent) y baja
  // (descent) el renglón de su línea base, contando el corrimiento de sub/superíndice.
  // Lo usa Fraction para colocar num/den con holgura sobre su altura/profundidad REAL
  // (plan_frac.md punto 3), en vez de holguras fijas que ignoran los scripts.
  void vExtent(double &ascent, double &descent);

  // Al cerrar un índice que empezó en el item `desde`, sobre una base de estado `base`: si
  // lleva algo más alto que el texto (una fracción, un acento), lo separa hasta que libre
  // la base. Con solo texto no hace nada: le basta el corrimiento fijo.
  bool indiceAlto(size_t desde) const;
  void ajustaIndice(size_t desde, bool sube, const TextState &base);

private:
  static void itemVExtent(GraphicsItem *g, double &ascent, double &descent);

  // Ancho em de un item de línea: por getType() (sin RTTI, -fno-rtti). Text mide con
  // su TextState; Fraction reporta el suyo. Compartido por width() y draw().
  static double itemWidth(GraphicsItem *g, FontFace ambient);

  std::vector<std::unique_ptr<GraphicsItem>> textline;
};


/**
   A text block: several lines stacked vertically (§14.1, `/n`).

   Es deliberadamente lo MÁS simple que resuelve el caso: una lista de renglones ya
   construidos (cada uno Text o TextLine, que ya saben su ancho y su alineación) más
   el interlineado. No compone nada — apila.

   Vive en el motor y no en el parser por una razón concreta: el desplazamiento entre
   renglones es `leading · font_size`, y el tamaño de fuente solo existe en DRAW-TIME
   (el parser no lleva sombra del estado gráfico, y `font_size` viaja como atributo en
   el flujo de items). Resolverlo en parse-time obligaría a adivinar el tamaño
   heredado — exactamente la clase de error que produjo los bugs de FN_NOFACE.
 */
class TextBlock : public GraphicsItem {
public:
  TextBlock() : GraphicsItem(GI_TEXTBLOCK) { }

  void draw(Display &) override;

  /// Un renglón; nullptr = renglón vacío (solo avanza el interlineado).
  void addLine(std::unique_ptr<GraphicsItem> l) { lines.push_back(std::move(l)); }
  size_t length() const { return lines.size(); }
  void setLeading(double f) { leading = f; }
  double width(FontFace ambient);          ///< em, el renglón más ancho

private:
  double leadBetween(GraphicsItem *arriba, GraphicsItem *abajo) const;

  std::vector<std::unique_ptr<GraphicsItem>> lines;
  double leading = 1.2;     ///< múltiplo de font_size entre líneas base (mínimo: ver leadBetween)
};


/**
   SPIKE \frac: composición 2-D de numerador sobre denominador con raya.
   A diferencia de TextBlock (que APILA renglones sin componer), esto MIDE cada
   parte, centra la más angosta sobre la más ancha, traza la raya y avanzaría la
   pluma por su ancho. Solo usa virtuals de Display (device-space), así que NO
   toca los backends. Exploratorio: standalone (frac como todo el text()), sin
   inline dentro de una fórmula mayor.
 */
class Fraction : public InlineItem {
public:
  Fraction() : InlineItem(GI_FRACTION) { }
  void draw(Display &) override;
  void setNum(std::unique_ptr<GraphicsItem> n) { num = std::move(n); }
  void setDen(std::unique_ptr<GraphicsItem> d) { den = std::move(d); }

  // Ancho em de la fracción = el del hijo más ancho (num/den centrados sobre él).
  // Lo consulta TextLine para medir y avanzar la pluma cuando la fracción va inline.
  double width(FontFace ambient) override;

  // Extensión vertical (em) de la fracción completa: del tope del numerador al fondo
  // del denominador. Permite anidar (\frac dentro de \frac) midiendo su altura real.
  void vExtent(double &ascent, double &descent) override;

  // Ancho em de un hijo (Text/TextLine). Público porque `Accent` compone con la misma
  // mecánica y mide igual; no hay razón para dos copias.
  static double childWidth(GraphicsItem *g, FontFace ambient);

private:
  std::unique_ptr<GraphicsItem> num, den;
};


/**
   \hat{x}, \vec{x}: una marca DIBUJADA encima de su base.

   Misma mecánica que Fraction —se compone inline en la pluma y la deja avanzada— con
   un solo hijo. La marca no sale de la fuente A PROPÓSITO: un acento combinante tiene
   avance cero y se posiciona con las tablas GPOS/MATH, que MG no parsea, así que el
   código de posicionado hay que escribirlo de todos modos; tomándola de la geometría
   se ahorra además tocar el subset de LM Math y la ruta PUA del PDF. Es el mismo
   criterio con el que la raya de \frac es un trazo y no un glifo.
*/
class Accent : public InlineItem {
public:
  enum Kind { HAT, VEC };
  Accent() : InlineItem(GI_ACCENT) { }
  void draw(Display &) override;
  void setBase(std::unique_ptr<GraphicsItem> b) { base = std::move(b); }
  void setKind(Kind k) { kind = k; }

  double width(FontFace ambient) override;                           // = el ancho de la base (la marca no avanza)
  void vExtent(double &ascent, double &descent) override;            // el de la base, con la marca sumada arriba

private:
  std::unique_ptr<GraphicsItem> base;
  Kind kind = HAT;
};


/**
   A text struct uses one or more text lines to show a fraction, sum, product, etc.
   RESERVADO (ver el comentario de GI_TEXTSTRUCT en primitives.h).
 *
class TextStruct : public GraphicsItem {public:
  TextStruct() : GraphicsItem(GI_TEXTSTRUCT) { }
  
  void draw(Display &)=0;
    
  void addTextLine(TextLine *t) { textlines.push_back(t); }

  size_t length(); 

  double width(FontFace ambient);

private:
  std::list<TextLine*> textlines;
};
*/

/**
   Fondo opaco detrás de unos rótulos, tan ancho como el más ancho. Es una pieza del motor
   porque ese ancho solo se conoce al dibujar: depende de la fuente vigente. Los textos son de
   quien los dibuja después, en la misma lista.
*/
class TextBackdrop : public GraphicsItem {
public:
  TextBackdrop() : GraphicsItem(GI_TEXTBACKDROP) { }

  void draw(Display &) override;

  void addText(GraphicsItem *t) { textos.push_back(t); }
  // Desde la muestra hasta el final del texto, más un margen `aire` por lado; el texto crece hacia la derecha (dir = 1) o la
  // izquierda (-1). `ptx` es lo que mide un punto en x de usuario.
  void setBox(double x_muestra, double x_texto, double y0_, double y1_, int dir_, double aire_, double ptx_) {
    xm = x_muestra; xt = x_texto; y0 = y0_; y1 = y1_; dir = dir_; aire = aire_; ptx = ptx_;
  }

private:
  std::vector<GraphicsItem *> textos;      // no-propietarios
  double xm = 0, xt = 0, y0 = 0, y1 = 0, aire = 0, ptx = 1;
  int dir = 1;
};

#endif