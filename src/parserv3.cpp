// Parser V3 (descenso recursivo). Compila la gramática V3 (§1-§18) a un árbol
// MetaGrafica. Post-cutover (§22.6): es el ÚNICO front-end de bin/mg (Parser.cpp
// V1 sigue en el árbol solo como referencia/insumo de mg1to2.py, fuera del
// build). El entry point (main()) vive en src/main.cpp; este archivo expone
// buildFromSource()/g_baseDir/g_flags vía include/parserv3.h.

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <set>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>

#include "ast.h"
#include "tokens.h"

// Motor reutilizado (árbol dibujable + backends)
#include "structures.h"    // MetaGrafica, GraphicsItemList, point, Path, primitivas
#include "splines.h"       // concat_paths/process_path: álgebra de paths (§9)
#include "markers.h"        // markerIdForName: marcadores físicos de dot (§4.11)
#include "text_parser.h"   // parse_text: markup de texto (super/subíndices, TeX, math)
#include "mgflags.h"       // MGFlags: banderas de uso para el backend (reencode, cmmi…)
#include "SVGDisplay.h"
#include "EPSDisplay.h"
#include "PDFDisplay.h"
#include "parserv3.h"       // buildFromSource()/g_baseDir/g_flags: interfaz pública para main.cpp

// Definición de las globales declaradas `extern` en parserv3.h. Banderas de uso
// recogidas durante la evaluación (parse_text las activa); se vuelcan al Display
// antes de dibujar, igual que main.cpp V1 (g.flags = parser.flags).
MGFlags g_flags;
// La cámara pseudo-3D (declarada en ast.h, donde la consume `xyz()`). Arranca en
// la identidad: sin un `view3d` el lenguaje se comporta exactamente como antes.
View3D g_view3d;

// --- Interfaz al scanner generado por Flex (src/lexer.l) ---------------------
extern int   yylex();
extern char *yytext;
extern int   yylineno;
extern int   yycolumn;           // definida en lexer.l
struct yy_buffer_state;
typedef yy_buffer_state *YY_BUFFER_STATE;
extern YY_BUFFER_STATE yy_scan_string(const char *);
extern void            yy_delete_buffer(YY_BUFFER_STATE);

// --- Buffer de tokens con lookahead -----------------------------------------
struct Tok {
  int type = T_EOF;
  double num = 0.0;
  std::string str;
  int line = 0, col = 0;
  bool glued = false;            // sin espacio ni salto entre el token anterior y éste
};

struct Lexer {
  std::vector<Tok> toks;
  size_t pos = 0;

  void tokenize(const char *src) {
    // Los contadores de flex son globales y yy_scan_string no los reinicia: sin
    // esto, las líneas de un `include` seguirían contando desde el principal.
    yylineno = 1;
    yycolumn = 1;
    YY_BUFFER_STATE buf = yy_scan_string(src);
    int t;
    int endLine = 0, endCol = 0;             // dónde acabó el token anterior
    while ((t = yylex()) != 0) {
      Tok tk;
      tk.type = t;
      tk.line = yytokline;
      tk.col = yytokcol;
      tk.glued = (tk.line == endLine && tk.col == endCol);
      endLine = yylineno;
      endCol = yycolumn;
      if (t == T_NUMBER) {
        tk.num = yylval.num;
      } else if (t == T_IDENTIFIER || t == T_STRING) {
        tk.str = yylval.str;
        std::free(yylval.str);   // el lexer hizo strdup (malloc)
      }
      toks.push_back(tk);
    }
    Tok eof;
    toks.push_back(eof);
    yy_delete_buffer(buf);
  }

  const Tok &peek(int k = 0) const {
    size_t i = pos + (size_t)k;
    return i < toks.size() ? toks[i] : toks.back();
  }
  const Tok &next() {
    const Tok &t = toks[pos];
    if (pos + 1 < toks.size()) pos++;
    return t;
  }
  bool accept(int type) {
    if (peek().type == type) { next(); return true; }
    return false;
  }
};

// Describe el token que el parser tiene DELANTE, para que el error diga no solo
// qué se esperaba sino qué se encontró. El lexer ya nombraba al culpable
// («carácter inesperado '@'»); el parser se había quedado atrás, y eso duele
// justo en el caso más común: una primitiva mal escrita —`polylnie { … }`—
// señalaba al '{' siguiente sin mencionar nunca la palabra, que es lo único que
// el autor necesita ver para arreglarla.
static std::string describeTok(const Tok &t) {
  switch (t.type) {
    case T_EOF:        return "el fin del archivo";
    case T_NEWLINE:    return "un fin de línea";
    case T_IDENTIFIER: return "'" + t.str + "'";
    case T_STRING:     return "la cadena \"" + t.str + "\"";
    case T_NUMBER:   { char b[64]; std::snprintf(b, sizeof b, "el número %g", t.num); return b; }
    case T_LBRACE:     return "'{'";
    case T_RBRACE:     return "'}'";
    case T_LPAREN:     return "'('";
    case T_RPAREN:     return "')'";
    case T_LBRACKET:   return "'['";
    case T_RBRACKET:   return "']'";
    case T_COMMA:      return "','";
    case T_SEMICOLON:  return "';'";
    case T_AMP:        return "'&'";
    case T_ASSIGN:     return "'='";
    case T_PLUS:       return "'+'";
    case T_MINUS:      return "'-'";
    case T_STAR:       return "'*'";
    case T_SLASH:      return "'/'";
    case T_CARET:      return "'^'";
    case T_EQ:         return "'=='";
    case T_NE:         return "'!='";
    case T_LT:         return "'<'";
    case T_GT:         return "'>'";
    case T_LE:         return "'<='";
    case T_GE:         return "'>='";
    case T_PLUSASSIGN: return "'+='";
    case T_STRUCT:     return "'struct'";
    case T_FOR:        return "'for'";
    case T_TO:         return "'to'";
    case T_STEP:       return "'step'";
    case T_IF:         return "'if'";
    case T_ELSE:       return "'else'";
    case T_AND:        return "'and'";
    case T_OR:         return "'or'";
    case T_NOT:        return "'not'";
    case T_INCLUDE:    return "'include'";
    default:           return "otra cosa";
  }
}

// Posición para los mensajes: "archivo:2:9", con el principal tal como se tecleó y
// un incluido con su ruta. Sin nombre (buildFromSource llamado sin archivo) queda
// "2:9" a secas.
std::string lugar(const SrcPos &p) {
  std::string s = std::to_string(p.line) + ":" + std::to_string(p.col);
  return *p.file ? std::string(p.file) + ":" + s : s;
}
static std::string lugar(int line, int col) { return lugar(SrcPos{yyarchivo, line, col}); }

static void parseError(const Lexer &lx, const char *what) {
  const Tok &t = lx.peek();
  std::fprintf(stderr, "Error de sintaxis en %s: se esperaba %s, pero se encontró %s\n",
               lugar(t.line, t.col).c_str(), what, describeTok(t).c_str());
  std::exit(1);
}

// Paridad de un bloque de coordenadas (§4): van en pares `x y`, y cada subtrayecto
// —los que abre ';'— se valida por separado. Sin esto una coord suelta se descarta
// EN SILENCIO y ni se evalúa (los lazos por pares hacen `i + 1 < coords.size()`),
// que es justo lo que esconde el footgun del identificador desnudo ante '(':
// `polyline { 1/u (u*u-u) }` colapsa a UNA coord —`1/u(u*u-u)`, una llamada— y la
// polilínea desaparece sin decir nada. Se valida en parse-time: es propiedad
// estática del bloque, así el mensaje sale con línea y antes de evaluar nada.
// `breaks` guarda los índices donde ';' corta; llamar con el lexer en '}'.
static void checkCoordPairs(const Lexer &lx, const std::string &what,
                            const std::vector<ExprPtr> &coords,
                            const std::vector<size_t> &breaks,
                            bool allowsPoints = true) {
  // allowsPoints: un término puede evaluar a un PUNTO [x,y] (una lista de 2, p. ej.
  // point_at(&p,t)), que vale por DOS coordenadas siendo UN término. Si alguno podría
  // serlo, la paridad se difiere a puntosDe, que ya conoce el tipo: un punto en una
  // variable no se distingue aquí de un número. Solo `bezier` no los admite.
  if (allowsPoints)
    for (const ExprPtr &e : coords) if (e->puedeSerPunto()) return;
  size_t start = 0;
  for (size_t i = 0; i <= breaks.size(); i++) {
    size_t end = (i < breaks.size()) ? breaks[i] : coords.size();
    if ((end - start) % 2 != 0) {
      const Tok &t = lx.peek();
      std::fprintf(stderr, "Error de sintaxis en %s: %s recibió un número impar de "
                   "coordenadas (%zu); van en pares x y\n",
                   lugar(t.line, t.col).c_str(), what.c_str(), end - start);
      std::exit(1);
    }
    start = end;
  }
}

// `bezier { … }`: los puntos son de CONTROL y van en grupos de 3k+1 (ancla, dos
// tiradores, ancla, dos tiradores, …), porque Polyline::draw los agrupa de 3 en 3
// para emitir cada `curveto`. Un conteo que no cierre se DESCARTABA EN SILENCIO
// (5 o 6 puntos dibujaban lo mismo que 4), que es el mismo hueco que motivó
// checkCoordPairs: lo descartado esconde el error de verdad, y la salida sale
// plausible. Se valida por subtrayecto, en parse-time, antes de evaluar nada.
// NO aplica a `smooth` (sus puntos son nodos: cualquier cantidad ≥2 vale) ni a
// la forma `bezier(&path)` (el álgebra §9 preserva la aritmética 3k+1).
static bool llevaTrayecto(const std::vector<ExprPtr> &coords) {
  for (const ExprPtr &e : coords) if (e->trayecto()) return true;
  return false;
}
static void checkBezierControlCount(const Lexer &lx, const std::vector<ExprPtr> &coords,
                                    const std::vector<size_t> &breaks) {
  size_t start = 0;
  for (size_t i = 0; i <= breaks.size(); i++) {
    size_t end = (i < breaks.size()) ? breaks[i] : coords.size();
    size_t n = (end - start) / 2;                 // nº de puntos del subtrayecto
    if (n != 0 && (n < 4 || (n - 1) % 3 != 0)) {
      const Tok &t = lx.peek();
      std::fprintf(stderr, "Error de sintaxis en %s: bezier recibió %zu puntos de "
                   "control; van en grupos de 3k+1 (4, 7, 10, …): un ancla inicial más "
                   "dos tiradores de tangente y un ancla por cada curva. bezier no admite "
                   "puntos (x, y): van como números sueltos, x y\n",
                   lugar(t.line, t.col).c_str(), n);
      std::exit(1);
    }
    start = end;
  }
}

// `color = "red"` es la forma que trae quien viene de otro lenguaje: crea una variable
// y no fija nada, así que la figura sale en negro sin una palabra. No es un error
// porque una variable puede llamarse así con todo derecho (`polyline(color=color)`);
// lo que delata el desliz es que NADIE LA LEA. Por eso se anotan aquí las dos cosas y
// se cruza al terminar de parsear, con los `include` ya leídos: la lectura puede venir
// después de la asignación, o en otro archivo.
static std::set<std::string> g_leidas;             // todo nombre usado como valor
struct AsignaEstado { SrcPos pos; std::string name, valor; };
static std::vector<AsignaEstado> g_asignaEstado;   // `<sentencia> = …`

static int g_conPath = 0;              // cuántos `path p = …`, la forma anterior a 3.2
static SrcPos g_conPathPos;

static void avisaEstadoAsignado() {
  if (g_conPath)
    std::fprintf(stderr, "Aviso: %s: `path` ya no hace falta y dejará de aceptarse: escribe p = { … } y "
                 "p += { … }%s\n", lugar(g_conPathPos).c_str(),
                 g_conPath > 1 ? (" (sale " + std::to_string(g_conPath) + " veces)").c_str() : "");
  for (const AsignaEstado &a : g_asignaEstado) {
    if (g_leidas.count(a.name)) continue;
    std::fprintf(stderr, "Aviso: %s: `%s = …` crea una variable que nadie usa; no es la "
                 "sentencia `%s`, que va sin el signo igual: %s %s\n",
                 lugar(a.pos).c_str(), a.name.c_str(), a.name.c_str(),
                 a.name.c_str(), a.valor.c_str());
  }
}

// Figura VACÍA: quien empieza define una struct o un path y olvida dibujarlo, y la salida
// quedaba en blanco sin una palabra. Solo se avisa si el documento fija su lienzo: una
// biblioteca (`lib/`, `curvas3.mg`) también compila en blanco, y no lo hace.
struct Definida { SrcPos pos; std::string clave, texto; };
static std::vector<Definida> g_definidas;          // solo las del archivo principal
static std::set<std::string> g_usadas;             // claves: "S()" una struct, "&p" un path
static const char *g_principal = "";
static bool g_fijaLienzo = false;

static void anotaDefinida(const SrcPos &pos, const std::string &clave, const std::string &texto) {
  if (pos.file != g_principal) return;
  for (const Definida &d : g_definidas) if (d.clave == clave) return;
  g_definidas.push_back({pos, clave, texto});
}

void avisaFiguraVacia() {
  if (!g_fijaLienzo) return;
  std::vector<const Definida *> sin;
  for (const Definida &d : g_definidas) if (!g_usadas.count(d.clave)) sin.push_back(&d);
  std::fprintf(stderr, "Aviso: la figura sale VACÍA: ninguna sentencia dibujó nada.\n");
  if (sin.empty()) {
    std::fprintf(stderr, "  Si esperabas un dibujo, revisa que se cumplan los `if` y que los `for` "
                 "den alguna vuelta.\n");
    return;
  }
  const size_t tope = 3;
  for (size_t i = 0; i < sin.size() && i < tope; i++) {
    const bool esPath = sin[i]->clave[0] == '&';
    std::fprintf(stderr, "  %s: %s nunca se usa; se dibuja con %s\n", lugar(sin[i]->pos).c_str(),
                 sin[i]->texto.c_str(),
                 esPath ? ("polyline(" + sin[i]->clave + ")").c_str() : sin[i]->clave.c_str());
  }
  if (sin.size() > tope) std::fprintf(stderr, "  … y %zu más\n", sin.size() - tope);
}

// --- Gramática de expresiones (§2) ------------------------------------------
static ExprPtr parseExpression(Lexer &);
static ExprPtr parseUnary(Lexer &);   // adelantada: parsePower la necesita
// path_width(&p) (§8.x/§9): puente Expr↔PathExpr. parseAtom la necesita (más
// abajo) pero PathExpr/parsePathExpr viven mucho más adelante en el archivo
// (álgebra de paths, §9); declarada aquí, definida junto a parsePathExpr.
static ExprPtr parsePathWidthCall(Lexer &);
// path_x_min_at_y/path_x_max_at_y(&p, y [, expand]): misma clase de puente.
static ExprPtr parsePathXBoundCall(Lexer &, bool wantMax);
// point_at(&p, t [, curve=b]) / angle_at(&p, t [, curve=b]): familia de muestreo §9.
static ExprPtr parsePathSampleCall(Lexer &, bool wantAngle);

static ExprPtr parseAtom(Lexer &lx) {
  const Tok &t = lx.peek();
  switch (t.type) {
    case T_NUMBER: { double v = lx.next().num; return ExprPtr(new NumExpr(v)); }
    case T_STRING: { std::string s = lx.next().str; return ExprPtr(new StrExpr(s)); }
    case T_LBRACKET: {                       // lista [a, b, c]
      lx.next();
      auto *arr = new ArrayExpr();
      if (lx.peek().type != T_RBRACKET) {
        arr->elems.push_back(parseExpression(lx));
        while (lx.accept(T_COMMA)) arr->elems.push_back(parseExpression(lx));
      }
      const Tok cierre = lx.peek();
      if (!lx.accept(T_RBRACKET)) parseError(lx, "']'");
      // `[10,20,30][1]`: indexar un literal no existe —solo se indexa un nombre—, y sin
      // esto el `[` pegado caía como sentencia nueva con «se esperaba un comando», que no
      // nombra las listas. Solo el `[` PEGADO: separado por un espacio es un término
      // aparte (dos puntos seguidos en un bloque de coordenadas).
      const Tok &sig = lx.peek();
      if (sig.type == T_LBRACKET && sig.line == cierre.line && sig.col == cierre.col + 1) {
        std::fprintf(stderr, "Error de sintaxis en %s: una lista literal no se puede "
                     "indexar; guárdala en una variable y indexa el nombre: "
                     "xs = [10, 20, 30] y luego xs[1]\n", lugar(sig.line, sig.col).c_str());
        std::exit(1);
      }
      return ExprPtr(arr);
    }
    case T_LPAREN: {                          // (Expr) agrupación o (a,b) tupla
      lx.next();
      ExprPtr first = parseExpression(lx);
      if (lx.accept(T_COMMA)) {
        auto *arr = new ArrayExpr();          // tupla = lista; de dos números, un punto
        arr->parentesis = true;
        arr->elems.push_back(std::move(first));
        arr->elems.push_back(parseExpression(lx));
        while (lx.accept(T_COMMA)) arr->elems.push_back(parseExpression(lx));
        if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
        return ExprPtr(arr);
      }
      if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
      return first;
    }
    case T_IDENTIFIER: {
      const Tok idt = lx.next();
      const std::string &name = idt.str;
      // Una llamada es `nombre(` PEGADO. En este lenguaje el espacio SEPARA (config,
      // coordenadas), así que un espacio entre el nombre y el `(` —`nombre (…)`— NO es
      // una llamada: `{ a b (c) (d) }` son cuatro términos y no `b(c)`. La adyacencia se
      // mide por columnas del token (mismo renglón, el `(` arranca justo tras el nombre).
      // Sin esto, una variable pegada a un paréntesis se tragaba el término siguiente como
      // llamada — el footgun de los bloques de coordenadas (ver checkCoordPairs).
      bool glued = lx.peek().type == T_LPAREN &&
                   lx.peek().line == idt.line &&
                   lx.peek().col == idt.col + (int)name.length();
      if (glued) {
        lx.next();                            // consume '(' pegado
        // path_width(&p) (§8.x/§9): reducción path→número, no una función de
        // CallExpr (su argumento es un PathExpr, no un Expr). Antes de armar
        // el CallExpr genérico para que no lo intercepte como nombre desconocido.
        if (name == "path_width") return parsePathWidthCall(lx);
        if (name == "path_x_min_at_y") return parsePathXBoundCall(lx, false);
        if (name == "path_x_max_at_y") return parsePathXBoundCall(lx, true);
        if (name == "point_at") return parsePathSampleCall(lx, false);
        if (name == "angle_at") return parsePathSampleCall(lx, true);
        if (name == "length" && lx.peek().type == T_AMP) {
          std::fprintf(stderr, "Error de sintaxis en %s: length mide un punto, length(B-A), y no un "
                       "trayecto\n", lugar(lx.peek().line, lx.peek().col).c_str());
          std::exit(1);
        }
        auto *call = new CallExpr(name);
        if (lx.peek().type != T_RPAREN) {
          do {
            if (lx.peek().type == T_AMP && !esFuncionDelLenguaje(name)) {
              std::fprintf(stderr, "Error de sintaxis en %s: una función recibe números y puntos, no "
                           "trayectos; para dibujar con un trayecto, una struct: struct S(&p) { … }\n",
                           lugar(lx.peek().line, lx.peek().col).c_str());
              std::exit(1);
            }
            call->args.push_back(parseExpression(lx));
          } while (lx.accept(T_COMMA));
        }
        const Tok cierre = lx.peek();
        if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
        const Tok &sig = lx.peek();
        if (sig.type == T_LBRACKET && sig.line == cierre.line && sig.col == cierre.col + 1) {
          std::fprintf(stderr, "Error de sintaxis en %s: el resultado de una llamada no se indexa; "
                       "guárdalo antes: A = %s(…) y luego A[0]\n",
                       lugar(sig.line, sig.col).c_str(), name.c_str());
          std::exit(1);
        }
        return ExprPtr(call);
      }
      if (lx.accept(T_LBRACKET)) {            // indexado lista[i]
        ExprPtr idx = parseExpression(lx);
        if (!lx.accept(T_RBRACKET)) parseError(lx, "']'");
        g_leidas.insert(name);
        return ExprPtr(new IndexExpr(name, std::move(idx)));
      }
      g_leidas.insert(name);
      return ExprPtr(new IdentExpr(name));    // variable (o constante pi)
    }
    case T_AMP:
      // Un `&trayecto` donde va un número: casi siempre `dot(2, &p)`. El
      // parser solo reconoce el trayecto en la PRIMERA posición de los argumentos
      // (startsPathExpr), y el mensaje genérico —«se esperaba una expresión»— no decía
      // que bastaba con moverlo. Es la regla de docs/referencia.md §1.
      std::fprintf(stderr, "Error de sintaxis en %s: un &trayecto va como PRIMER argumento, "
                   "con el resto nombrado detrás —dot(&p, size=2)—; no va después de otro "
                   "argumento\n",
                   lugar(t.line, t.col).c_str());
      std::exit(1);
    case T_FOR:
    case T_IF: {
      // Lo natural al dibujar una curva calculada es meter el lazo en las coordenadas.
      const char *que = t.type == T_FOR ? "for" : "if";
      std::fprintf(stderr, "Error de sintaxis en %s: un `%s` no va dentro de las coordenadas ni de "
                   "una expresión; arma antes el trayecto —p = { }, y dentro del `%s` "
                   "p += { x y }— y dibújalo después con polyline(&p)\n",
                   lugar(t.line, t.col).c_str(), que, que);
      std::exit(1);
    }
    default:
      parseError(lx, "una expresión (número, variable, '(' o '[')");
      return nullptr;
  }
}

static ExprPtr parsePower(Lexer &lx) {        // Atom ["^" Unary]  (der-asociativo)
  ExprPtr base = parseAtom(lx);
  if (lx.peek().type == T_CARET) {
    lx.next();
    return ExprPtr(new BinExpr(T_CARET, std::move(base), parseUnary(lx)));
  }
  return base;
}

static ExprPtr parseUnary(Lexer &lx) {        // "-" Unary | Power
  if (lx.peek().type == T_MINUS) {
    lx.next();
    return ExprPtr(new UnExpr(parseUnary(lx)));
  }
  return parsePower(lx);
}

static ExprPtr parseTerm(Lexer &lx) {         // Unary (("*"|"/") Unary)*
  ExprPtr e = parseUnary(lx);
  while (lx.peek().type == T_STAR || lx.peek().type == T_SLASH) {
    int op = lx.next().type;
    e = ExprPtr(new BinExpr(op, std::move(e), parseUnary(lx)));
  }
  return e;
}

// Un valor de los que van SEPARADOS POR ESPACIO: coordenadas de un `{ }` y argumentos
// de las sentencias sin paréntesis (`translate x-1 0`). El espacio separa, así que
// decide también qué es un `+` o un `-` (§4):
//   a-1    pegado por los dos lados → resta: UN valor
//   a -1   pegado solo al que sigue → signo: DOS valores
//   a - 1  (o `a- 1`)               → error: no se sabe cuál de los dos se quiso
// Es la misma regla con que `f(x)` es una llamada y `f (x)` no. Entre paréntesis no
// aplica: ahí nada se separa por espacio y manda parseExpression.
static ExprPtr parseSpaced(Lexer &lx) {
  ExprPtr e = parseTerm(lx);
  while (lx.peek().type == T_PLUS || lx.peek().type == T_MINUS) {
    const Tok &op = lx.peek();
    const bool before = op.glued, after = lx.peek(1).glued;
    if (!before && after && op.type == T_MINUS) break;       // signo del valor siguiente
    if (!before || !after) {
      const char *c = op.type == T_MINUS ? "-" : "+";
      std::string m = std::string("'") + c + "' con espacio es ambiguo donde el espacio "
        "separa valores; para operar pégalo por los dos lados (a" + c + "1) o usa "
        "paréntesis (a " + c + " 1)";
      if (op.type == T_MINUS) m += "; para un valor negativo aparte, a -1";
      std::fprintf(stderr, "Error de sintaxis en %s: %s\n",
                   lugar(op.line, op.col).c_str(), m.c_str());
      std::exit(1);
    }
    int t = lx.next().type;
    e = ExprPtr(new BinExpr(t, std::move(e), parseTerm(lx)));
  }
  return e;
}

// Un término de un bloque de coordenadas: un número, un punto, o los puntos de un
// trayecto: `&p`, o una operación, `reverse(&p)`.
static bool abreTrayecto(const Lexer &lx, bool pegado);
static ExprPtr parseTrayectoCoord(Lexer &lx);
static ExprPtr parseCoord(Lexer &lx) {
  return abreTrayecto(lx, true) ? parseTrayectoCoord(lx) : parseSpaced(lx);
}

static ExprPtr parseAdditive(Lexer &lx) {     // Term (("+"|"-") Term)*
  ExprPtr e = parseTerm(lx);
  while (lx.peek().type == T_PLUS || lx.peek().type == T_MINUS) {
    int op = lx.next().type;
    e = ExprPtr(new BinExpr(op, std::move(e), parseTerm(lx)));
  }
  return e;
}

// Comparación (§6.1): Additive [ (== != < > <= >=) Additive ]. No asociativa
// (un solo comparador; encadenar se hace con `and`).
static bool isCmpOp(int t) {
  return t == T_EQ || t == T_NE || t == T_LT || t == T_GT || t == T_LE || t == T_GE;
}
static ExprPtr parseComparison(Lexer &lx) {
  ExprPtr e = parseAdditive(lx);
  if (isCmpOp(lx.peek().type)) {
    int op = lx.next().type;
    e = ExprPtr(new BinExpr(op, std::move(e), parseAdditive(lx)));
  }
  return e;
}
// `not` (§6.1): liga MÁS que `and`/`or` y MENOS que la comparación, la convención de
// los lenguajes con operadores en palabra — `not a > b` es `not (a > b)`, no
// `(not a) > b`. Es prefijo y se puede encadenar (`not not x`).
static ExprPtr parseNot(Lexer &lx) {          // "not" Not | Comparison
  if (lx.peek().type == T_NOT) {
    lx.next();
    return ExprPtr(new NotExpr(parseNot(lx)));
  }
  return parseComparison(lx);
}
static ExprPtr parseAnd(Lexer &lx) {          // Not ("and" Not)*
  ExprPtr e = parseNot(lx);
  while (lx.peek().type == T_AND) {
    lx.next();
    e = ExprPtr(new BinExpr(T_AND, std::move(e), parseNot(lx)));
  }
  return e;
}
// Entrada de expresión: `or` es el operador de menor precedencia (§6.1).
static ExprPtr parseExpression(Lexer &lx) {   // And ("or" And)*
  ExprPtr e = parseAnd(lx);
  while (lx.peek().type == T_OR) {
    lx.next();
    e = ExprPtr(new BinExpr(T_OR, std::move(e), parseAnd(lx)));
  }
  return e;
}

// ============================================================================
// Slice 2: sentencias -> árbol dibujable. Subconjunto lineal: config + primitivas
// + asignación (sin estado/color todavía, sin structs/for/if). Regla: posiciones
// separadas por espacio (config, coordenadas) = Term; args nombrados (…) = Expression.
// ============================================================================
// --- Colores V3: nombre o hex "#RRGGBB" -> int RGB (tabla del motor V1) ------
// Nombres CSS/X11 estándar, los 148, SIN EXCEPCIONES (2026-07-21).
//
// Hasta esa fecha dos conservaban el valor histórico de V1 y mentían: `orange` era
// 0xcc3232 (un rojo ladrillo, no un naranja) y `green` era 0x00ff00 (el verde puro,
// que en CSS se llama `lime`). Se corrigieron con el argumento de la 4ª condición
// para el 1.0 (§22.7): que un usuario nuevo encuentre lo que espera. Es la misma
// clase de defecto que el renombre de §13 —un nombre que significa otra cosa que en
// el resto del mundo— y mientras la beta dure cuesta un `sed`.
//
// No se pierde nada: el verde puro sigue disponible bajo su nombre CSS correcto,
// `lime`. Y que la tabla sea CSS sin excepciones es una regla menos que recordar:
// antes había que saberse cuáles dos no lo eran.
static const std::map<std::string, int> map_color = {
  {"aliceblue", 0xf0f8ff}, {"antiquewhite", 0xfaebd7}, {"aqua", 0x00ffff},
  {"aquamarine", 0x7fffd4}, {"azure", 0xf0ffff}, {"beige", 0xf5f5dc},
  {"bisque", 0xffe4c4}, {"black", 0x000000}, {"blanchedalmond", 0xffebcd},
  {"blue", 0x0000ff}, {"blueviolet", 0x8a2be2}, {"brown", 0xa52a2a},
  {"burlywood", 0xdeb887}, {"cadetblue", 0x5f9ea0}, {"chartreuse", 0x7fff00},
  {"chocolate", 0xd2691e}, {"coral", 0xff7f50}, {"cornflowerblue", 0x6495ed},
  {"cornsilk", 0xfff8dc}, {"crimson", 0xdc143c}, {"cyan", 0x00ffff},
  {"darkblue", 0x00008b}, {"darkcyan", 0x008b8b}, {"darkgoldenrod", 0xb8860b},
  {"darkgray", 0xa9a9a9}, {"darkgreen", 0x006400}, {"darkgrey", 0xa9a9a9},
  {"darkkhaki", 0xbdb76b}, {"darkmagenta", 0x8b008b}, {"darkolivegreen", 0x556b2f},
  {"darkorange", 0xff8c00}, {"darkorchid", 0x9932cc}, {"darkred", 0x8b0000},
  {"darksalmon", 0xe9967a}, {"darkseagreen", 0x8fbc8f}, {"darkslateblue", 0x483d8b},
  {"darkslategray", 0x2f4f4f}, {"darkslategrey", 0x2f4f4f}, {"darkturquoise", 0x00ced1},
  {"darkviolet", 0x9400d3}, {"deeppink", 0xff1493}, {"deepskyblue", 0x00bfff},
  {"dimgray", 0x696969}, {"dimgrey", 0x696969}, {"dodgerblue", 0x1e90ff},
  {"firebrick", 0xb22222}, {"floralwhite", 0xfffaf0}, {"forestgreen", 0x228b22},
  {"fuchsia", 0xff00ff}, {"gainsboro", 0xdcdcdc}, {"ghostwhite", 0xf8f8ff},
  {"gold", 0xffd700}, {"goldenrod", 0xdaa520}, {"gray", 0x808080},
  {"green", 0x008000}, {"greenyellow", 0xadff2f}, {"grey", 0x808080},
  {"honeydew", 0xf0fff0}, {"hotpink", 0xff69b4}, {"indianred", 0xcd5c5c},
  {"indigo", 0x4b0082}, {"ivory", 0xfffff0}, {"khaki", 0xf0e68c},
  {"lavender", 0xe6e6fa}, {"lavenderblush", 0xfff0f5}, {"lawngreen", 0x7cfc00},
  {"lemonchiffon", 0xfffacd}, {"lightblue", 0xadd8e6}, {"lightcoral", 0xf08080},
  {"lightcyan", 0xe0ffff}, {"lightgoldenrodyellow", 0xfafad2}, {"lightgray", 0xd3d3d3},
  {"lightgreen", 0x90ee90}, {"lightgrey", 0xd3d3d3}, {"lightpink", 0xffb6c1},
  {"lightsalmon", 0xffa07a}, {"lightseagreen", 0x20b2aa}, {"lightskyblue", 0x87cefa},
  {"lightslategray", 0x778899}, {"lightslategrey", 0x778899}, {"lightsteelblue", 0xb0c4de},
  {"lightyellow", 0xffffe0}, {"lime", 0x00ff00}, {"limegreen", 0x32cd32},
  {"linen", 0xfaf0e6}, {"magenta", 0xff00ff}, {"maroon", 0x800000},
  {"mediumaquamarine", 0x66cdaa}, {"mediumblue", 0x0000cd}, {"mediumorchid", 0xba55d3},
  {"mediumpurple", 0x9370db}, {"mediumseagreen", 0x3cb371}, {"mediumslateblue", 0x7b68ee},
  {"mediumspringgreen", 0x00fa9a}, {"mediumturquoise", 0x48d1cc}, {"mediumvioletred", 0xc71585},
  {"midnightblue", 0x191970}, {"mintcream", 0xf5fffa}, {"mistyrose", 0xffe4e1},
  {"moccasin", 0xffe4b5}, {"navajowhite", 0xffdead}, {"navy", 0x000080},
  {"oldlace", 0xfdf5e6}, {"olive", 0x808000}, {"olivedrab", 0x6b8e23},
  {"orange", 0xffa500}, {"orangered", 0xff4500}, {"orchid", 0xda70d6},
  {"palegoldenrod", 0xeee8aa}, {"palegreen", 0x98fb98}, {"paleturquoise", 0xafeeee},
  {"palevioletred", 0xdb7093}, {"papayawhip", 0xffefd5}, {"peachpuff", 0xffdab9},
  {"peru", 0xcd853f}, {"pink", 0xffc0cb}, {"plum", 0xdda0dd},
  {"powderblue", 0xb0e0e6}, {"purple", 0x800080}, {"rebeccapurple", 0x663399},
  {"red", 0xff0000}, {"rosybrown", 0xbc8f8f}, {"royalblue", 0x4169e1},
  {"saddlebrown", 0x8b4513}, {"salmon", 0xfa8072}, {"sandybrown", 0xf4a460},
  {"seagreen", 0x2e8b57}, {"seashell", 0xfff5ee}, {"sienna", 0xa0522d},
  {"silver", 0xc0c0c0}, {"skyblue", 0x87ceeb}, {"slateblue", 0x6a5acd},
  {"slategray", 0x708090}, {"slategrey", 0x708090}, {"snow", 0xfffafa},
  {"springgreen", 0x00ff7f}, {"steelblue", 0x4682b4}, {"tan", 0xd2b48c},
  {"teal", 0x008080}, {"thistle", 0xd8bfd8}, {"tomato", 0xff6347},
  {"turquoise", 0x40e0d0}, {"violet", 0xee82ee}, {"wheat", 0xf5deb3},
  {"white", 0xffffff}, {"whitesmoke", 0xf5f5f5}, {"yellow", 0xffff00},
  {"yellowgreen", 0x9acd32},
};
static int get_color(const std::string &c) {
  if (!c.empty() && c[0] == '#') {
    // Exactamente seis dígitos: strtol aceptaba lo que fuera, y `#f00` —válido en
    // CSS— salía casi negro (0x000f00) sin avisar.
    if (c.size() == 7 && c.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos)
      return (int)std::strtol(c.c_str() + 1, nullptr, 16);
    warn("color mal escrito (uso negro); la forma es #rrggbb, con seis dígitos: ", c);
    return 0;
  }
  auto it = map_color.find(c);
  if (it != map_color.end()) return it->second;
  warn("color desconocido (uso negro): ", c);   // aviso NO fatal; la salida sigue
  return 0;
}
// Un color puede darse como cadena (nombre/hex) o como número (RGB directo, p.ej.
// el resultado de gray()/un entero 0xRRGGBB).
static int colorFromValue(const Value &v) {
  if (v.type == Value::LIST)
    evalError("un color no es una lista; escribe un nombre, \"#rrggbb\" o gray(g)");
  return v.type == Value::STRING ? get_color(v.str) : (int)v.numero();
}

static bool emitStyleAttr(const std::string &, const Value &, GraphicsItemList &);   // adelantada

// Un argumento cuyo valor sale de una LISTA CERRADA de nombres (`align`, `dash`,
// `ticks`…). Devuelve el índice, y si el valor no está en la lista aborta diciendo
// cuáles valen. Antes cada sitio comparaba por su cuenta y lo desconocido caía al
// default en silencio: `yscale="lgo"` sacaba un eje lineal, que es una figura
// plausible y equivocada. `extra` añade lo que se admite además de los nombres.
static int valorDeLista(const std::string &quien, const Value &v,
                        std::initializer_list<const char *> validos, const char *extra = "") {
  int i = 0;
  std::string lista;
  for (const char *n : validos) {
    if (v.type == Value::STRING && v.str == n) return i;
    if (i > 0) lista += (i + 1 == (int)validos.size() && !*extra) ? " o " : ", ";
    lista += std::string("\"") + n + "\"";
    ++i;
  }
  std::string dado = "ese valor no es una cadena";
  if (v.type == Value::STRING) dado = "\"" + v.str + "\" no es un valor válido";
  evalError((quien + ": " + dado + "; usa " + lista + extra).c_str());
  return 0;
}
static FontFace caraDe(const std::string &quien, const Value &v) {
  const FontFace f = v.type == Value::STRING
      ? get_font_face_from_string(v.str, g_flags.using_fontcmmi) : FN_NOFACE;
  if (f == FN_NOFACE)
    evalError((quien + ": " + (v.type == Value::STRING ? "\"" + v.str + "\" no es una fuente"
                                                       : std::string("ese valor no es una cadena")) +
               "; usa \"roman\", \"sanserif\" o \"courier\", solas o con bold e italic, "
               "como \"sanserif bold\"").c_str());
  return f;
}
static int alignCode(const std::string &quien, const Value &v) {
  return valorDeLista(quien, v, {"left", "center", "right"});
}
static int valignCode(const std::string &quien, const Value &v) {
  return valorDeLista(quien, v, {"baseline", "top", "middle", "bottom"});
}

// §4.11: construye el FillPattern de un tramado a partir del valor de `hatch`
// (sobrecargado, como `dash`): número = ángulo libre de UNA familia; cadena =
// estilo nombrado (à la Asymptote) — "hatch"→45°, "hatchback"→135°,
// "crosshatch"→45°+135° (dos familias). Un estilo desconocido es error.
//
// `hatch_angle` (angleGiven) DESACOPLA la orientación del tipo: `hatch` = qué
// trama, `hatch_angle` = a qué ángulo, igual que `hatch_gap` = a qué paso. En un
// estilo simple fija el ángulo de las líneas; en `crosshatch` gira TODA la familia
// (base y base+90 siguen perpendiculares) → `hatch_angle=0` da la rejilla RECTA.
// El `hatch=<número>` sobrecargado sigue siendo el atajo de la familia simple.
static FillPattern buildHatchPattern(const Value &v, double gap,
                                     double angle, bool angleGiven) {
  if (v.type == Value::NUMBER) return { HatchLine{v.numero(), gap} };
  switch (valorDeLista("hatch", v, {"hatch", "hatchback", "crosshatch"},
                       " o un ángulo en grados")) {
    case 0:  return { HatchLine{angleGiven ? angle :  45.0, gap} };
    case 1:  return { HatchLine{angleGiven ? angle : 135.0, gap} };
    default: {
      double b = angleGiven ? angle : 45.0;
      return { HatchLine{b, gap}, HatchLine{b + 90.0, gap} };
    }
  }
}

// §4.11: emite el HatchAttr (FillPattern completo) + activa el relleno.
// Compartido por el atributo por-primitiva (emitPrimStyle) y la sentencia de
// estado (StateStmt), para que ambos registros se comporten idéntico. El ángulo
// base es opcional (la forma posicional `hatch <a> [paso]` no lo pasa).
static void emitHatch(const Value &v, double gap, GraphicsItemList &out,
                      double angle = 0.0, bool angleGiven = false) {
  FillPattern fp = buildHatchPattern(v, gap, angle, angleGiven);
  if (fp.empty()) return;
  g_flags.using_hatcher = true;
  out.push_back(std::make_unique<HatchAttr>(fp));
  out.push_back(std::make_unique<GraphicsState>(GS_FILL));
}

// §4.14: construye el Gradient a partir del valor de `gradient` — una LISTA de
// colores, en la notación que ya entiende `fill` (nombre CSS, "#rrggbb",
// gray(g)). Las paradas se reparten POR IGUAL a lo largo del eje, que cubre el
// caso corriente sin sintaxis extra; las posiciones arbitrarias
// (`gradient_stops=`) están diferidas hasta que una figura las pida, y por eso
// GradientStop ya lleva su `at` — así el día que lleguen no se toca ni un backend.
//
// Una lista de UNA parada no es un gradiente: es un relleno plano escrito raro, y
// se rechaza en vez de aceptarse en silencio (mismo criterio que el resto de §7.5).
static Gradient buildGradient(const Value &v, double angle) {
  Gradient gr;
  gr.angle = angle;
  if (v.type != Value::LIST) {
    evalError("gradient espera una LISTA de colores, p.ej. gradient=[\"orange\", \"black\"]");
    return gr;
  }
  if (v.items.size() < 2) {
    evalError("gradient necesita al menos DOS colores (con uno, es fill=)");
    return gr;
  }
  const size_t n = v.items.size();
  for (size_t i = 0; i < n; i++)
    gr.stops.push_back(GradientStop{colorFromValue(v.items[i]), (double)i / (double)(n - 1)});
  return gr;
}

// §4.14: emite el GradientAttr + activa el relleno. Gemelo de emitHatch, y por la
// misma razón: compartido por el atributo por-primitiva y la sentencia de estado,
// para que los dos registros se comporten idéntico.
static void emitGradient(const Value &v, double angle, GraphicsItemList &out) {
  Gradient gr = buildGradient(v, angle);
  if (gr.empty()) return;
  g_flags.using_gradient = true;
  out.push_back(std::make_unique<GradientAttr>(std::move(gr)));
  out.push_back(std::make_unique<GraphicsState>(GS_FILL));
}

// Qué argumentos admite cada primitiva (§7.5 + los propios de cada forma). Lo que no
// esté aquí se DESCARTABA EN SILENCIO, que es el peor destino de un typo: el atributo
// *parece* estar puesto. Hasta el 2026-12-22 la lista era COMÚN a todas, así que un
// nombre de otra primitiva seguía pasando mudo: `dot(r=2)` dibujaba con radio 1, y
// `bezier(marker_end="arrow")` salía sin flecha.
struct PrimArgs {
  const char *prim;
  size_t maxPos;                      // cuántos posicionales LEE
  const char *posNames[2];            // y cómo se llaman, para cazar `dot(3, size=2)`
  std::vector<const char *> propios;  // además de los de estilo, comunes a todas
};
static const char *const kStyleArgs[] = {
  "color", "fill", "line_width", "dash", "cap", "join", "hatch", "hatch_gap", "hatch_angle",
  "gradient", "gradient_angle",
};
static const PrimArgs *primArgs(const std::string &prim) {
  static const std::vector<PrimArgs> tabla = {
    {"polyline",  0, {}, {"closed", "marker", "marker_start", "marker_mid", "marker_end",
                          "marker_size", "marker_color", "marker_fill", "marker_orient",
                          "marker_start_orient", "marker_end_orient",
                          "marker_start_shift", "marker_end_shift"}},
    {"polygon",   0, {}, {"closed"}},
    {"bezier",    0, {}, {"closed"}},
    {"smooth",    0, {}, {"closed"}},
    {"sine",      0, {}, {"closed"}},               // la geometría la aparta parseSine
    {"rectangle", 0, {}, {"w", "h", "at"}},
    {"circle",    1, {"r"}, {"r", "rx", "marker", "marker_at", "marker_start", "marker_end",
                          "marker_size", "marker_color", "marker_fill", "marker_orient",
                          "marker_start_orient", "marker_end_orient"}},
    {"ellipse",   2, {"rx", "ry"}, {"r", "rx", "ry", "marker", "marker_at", "marker_start",
                          "marker_end", "marker_size", "marker_color", "marker_fill",
                          "marker_orient", "marker_start_orient", "marker_end_orient"}},
    {"arc",       2, {"rx", "ry"}, {"r", "rx", "ry", "from", "to", "marker", "marker_at",
                          "marker_start", "marker_end", "marker_size", "marker_color",
                          "marker_fill", "marker_orient", "marker_start_orient",
                          "marker_end_orient"}},
    {"dot",       1, {"size"}, {"size"}},
    {"marker",    1, {"size"}, {"size", "shape", "marker_orient"}},
    {"polybar",   1, {"width"}, {"width", "dir"}},
    {"brace",     1, {"depth"}, {"depth", "tip"}},
  };
  for (const PrimArgs &a : tabla) if (prim == a.prim) return &a;
  return nullptr;
}

// Un nombre que existe en OTRA primitiva pide una respuesta distinta a la de un typo:
// casi siempre se sabe qué se quería. Vacío = sin pista particular.
static std::string pistaArg(const std::string &prim, const std::string &k) {
  const bool curva = prim == "bezier" || prim == "smooth" || prim == "sine";
  if (k.compare(0, 6, "marker") == 0) {
    if (prim == "dot" && k == "marker") return "para otra forma usa marker(r, shape=…)";
    if (prim == "marker" && k == "marker") return "la forma va en `shape=`";
    if (prim == "marker" || prim == "dot") return "el radio va en `size=` y el color en `color=`/`fill=`";
    if (curva) return "las curvas no llevan marcadores; ponlos en una polilínea sobre ella: "
                      "polyline(sample(&curva, 60, curve=true), marker_end=\"arrow\")";
    if (prim == "polygon") return "los marcadores van en polyline; un contorno cerrado es "
                                  "polyline(closed=true)";
    if (prim == "polyline" && k == "marker_at") return "es de arc, ellipse y circle; aquí usa "
                                  "`marker_start=`, `marker_mid=` o `marker_end=`";
  }
  if ((k == "r" || k == "width") && (prim == "dot" || prim == "marker"))
    return "el radio, en puntos, va en `size=`";
  if (k == "shape" && prim == "dot") return "para otra forma usa marker(r, shape=…)";
  if (k == "ry" && prim == "circle") return "un radio distinto en y es ellipse o arc";
  if ((k == "size" || k == "width") && (prim == "circle" || prim == "ellipse" || prim == "arc"))
    return "el radio va en `r=`, o en `rx=` y `ry=`";
  if ((k == "from" || k == "to") && (prim == "circle" || prim == "ellipse"))
    return "para dibujar un tramo usa arc";
  if (k == "width" && prim == "rectangle") return "el ancho va en `w=`";
  if (k == "width") return "el grosor de la línea va en `line_width=`";
  return "";
}

static void checkPrimArgs(const std::string &prim, const std::map<std::string, ExprPtr> &named,
                          size_t nPos) {
  const PrimArgs *a = primArgs(prim);
  if (!a) return;
  auto esDe = [](const PrimArgs &p, const std::string &k) {
    for (const char *n : kStyleArgs) if (k == n) return true;
    for (const char *n : p.propios)  if (k == n) return true;
    return false;
  };
  for (const auto &kv : named) {
    const std::string &k = kv.first;
    if (esDe(*a, k)) continue;
    const std::string pista = pistaArg(prim, k);
    bool deOtra = !pista.empty();
    for (const char *otra : {"polyline", "rectangle", "arc", "marker", "polybar", "brace"})
      deOtra = deOtra || esDe(*primArgs(otra), k);
    if (!deOtra)
      evalError("atributo desconocido en la primitiva: ",
                prim + " — `" + k + "=` no existe (¿mal escrito?)");
    std::string m = prim + " no usa `" + k + "=`";
    if (!pista.empty()) m += ": " + pista;
    evalError(m.c_str());
  }
  if (nPos > a->maxPos) {
    std::string m = prim + (a->maxPos == 0 ? " no lleva valores sin nombre"
                          : a->maxPos == 1 ? " lleva un solo valor sin nombre"
                                           : " lleva a lo más dos valores sin nombre");
    m += "; sobra" + std::string(nPos - a->maxPos > 1 ? "n " : " ") +
         std::to_string(nPos - a->maxPos);
    if (prim == "rectangle") m += ": el tamaño va en `w=` y `h=`, con el centro en `at=`";
    evalError(m.c_str());
  }
  // Ganaba el posicional y el nombrado se perdía. `r` es el otro nombre del primero.
  for (size_t i = 0; i < nPos; i++) {
    const char *n = a->posNames[i];
    const bool porR = i == 0 && !std::strcmp(n, "rx") && named.count("r");
    const bool porRx = i == 0 && !std::strcmp(n, "r") && named.count("rx");
    if (named.count(n) || porR || porRx)
      evalError((prim + ": `" + (porR ? "r" : porRx ? "rx" : n) +
                 "=` repite un valor que ya se dio sin nombre").c_str());
  }
  // Un ajuste de marcador sin el marcador que ajusta no hacía nada.
  if (!esDe(*a, "marker_size")) return;
  auto hay = [&](const char *k) { return named.count(k) != 0; };
  const bool todos = hay("marker");
  const bool alguno = todos || hay("marker_start") || hay("marker_mid") || hay("marker_end");
  for (const char *k : {"marker_size", "marker_color", "marker_fill", "marker_orient"})
    if (hay(k) && !alguno)
      evalError((prim + ": `" + k + "=` no dibuja nada sin un marcador; falta `marker=`, "
                 "`marker_start=` o `marker_end=`").c_str());
  // `marker=` llega a los extremos por separado en los arcos salvo con marker_at=, y en
  // polyline solo si otro extremo ya va aparte: a secas estampa todos los vértices iguales.
  const bool porMarker = todos && (prim == "polyline"
      ? hay("marker_start") || hay("marker_mid") || hay("marker_end") : !hay("marker_at"));
  for (const char *ext : {"marker_start", "marker_end"})
    for (const char *suf : {"_orient", "_shift"}) {
      const std::string k = std::string(ext) + suf;
      if (hay(k.c_str()) && !hay(ext) && !porMarker)
        evalError((prim + ": `" + k + "=` solo ajusta el marcador de ese extremo; falta `" +
                   ext + "=`").c_str());
    }
}

// Compuerta contra el typo silencioso en los GENERADORES (§13) y en los
// constructos de colocación (place/repeat/fit). Es el mismo defecto que se cerró
// en las primitivas y en text() el 2026-07-22: `axis(disparate=1)` compilaba, no
// hacía nada y no decía una palabra.
//
// ⚠️ CÓMO SE ARMARON LAS LISTAS, que es la parte delicada. NO salen de un grep de
// los accesos directos: eso ya falló una vez (`marker_start_orient=`, que existe y
// está en la spec, se pasa a un helper y no aparecía). Salen de cruzar TRES
// fuentes: (1) `docs/referencia.md` §11, que enumera qué acepta cada constructo;
// (2) un barrido de los accesos a `named` en el cuerpo de cada Stmt, con
// cualquier nombre de variable —`PlotStmt` lee `m.find("grid")`, no
// `named.find`—; y (3) los nombres que un constructo INYECTA en otro: `plot`
// escribe `from`/`to`/`scale`/`field`/`color`/`line_width`… en el `AxisStmt` del
// usuario y luego lo ejecuta, así que la lista de `axis` es la unión de lo que
// `axis` lee y lo que `plot` le pone.
//
// Los nombres consumidos en PARSE-time (`transform=` de repeat, `stretch=` de fit)
// nunca llegan a `named`, así que no pueden dar falso positivo aquí.
template <size_t N>
static void checkKnownArgs(const char *who,
                           const std::map<std::string, ExprPtr> &named,
                           const char *const (&ok)[N]) {
  for (const auto &kv : named) {
    bool found = false;
    for (size_t i = 0; i < N && !found; ++i) found = (kv.first == ok[i]);
    if (!found)
      evalError((std::string(who) + ": `" + kv.first +
                 "=` no existe (¿mal escrito?)").c_str());
  }
}

// axis / xaxis / yaxis. La unión que explica el comentario de arriba: lo que lee
// AxisStmt más lo que plot le inyecta (from/to/scale/field/color/line_width/dash/
// grid/grid_dash/base).
static const char *const kAxisArgs[] = {
  "from", "to", "step", "start", "ticks", "tick_size", "minor",
  "tick_labels", "decimals", "strip_zero",
  "tick_label_gap", "tick_label_size", "tick_label_font",
  "tick_label_align", "tick_label_valign",
  "label", "label_at", "label_gap", "label_size", "label_font",
  "base", "extend", "scale", "field",
  "color", "line_width", "dash", "grid", "grid_dash",
};
static const char *const kNumbersArgs[] = {
  "from", "by", "count", "at", "advance", "decimals", "prefix", "suffix",
};
static const char *const kTicksArgs[]  = { "count", "mark", "at", "advance" };
static const char *const kGridArgs[]   = { "xstep", "ystep" };
static const char *const kPlotArgs[]   = {
  "x", "y", "box", "xscale", "yscale", "grid", "grid_dash", "frame",
};
static const char *const kRuleArgs[]   = {
  "x", "y", "to", "label", "label_at", "label_size", "color", "dash", "line_width",
};
static const char *const kLegendArgs[] = {
  "at", "margin", "sample_width", "sample_height", "gap", "row_gap", "font_size",
  "fill",
};
static const char *const kTableArgs[]  = {
  "at", "col_widths", "row_height", "decimals", "align", "border", "fill",
  "label_col", "label_font", "font_size", "margin",
};
// ⚠️ NO lleva amplitude/half_cycles/phase/squared. Los tuve un rato: mi barrido de
// `named` delimitaba cada Stmt hasta el SIGUIENTE `struct`, y entre PlaceStmt y el
// siguiente vive el helper de `sine`, así que le atribuyó cuatro nombres ajenos.
// Lo destapó una prueba de COMPORTAMIENTO, no de lectura de código:
// `place(P, count=6, half_cycles=2, amplitude=1)` da coordenadas byte-idénticas a
// `place(P, count=6)` — se aceptaban y no hacían nada, que es justo el bug que esta
// compuerta cierra. Un locus de onda para `place` no existe.
static const char *const kPlaceArgs[]  = {
  "scale", "shift", "count", "gap", "both_sides", "r", "rx", "ry", "at", "from", "to",
};
static const char *const kRepeatArgs[] = { "count", "scale", "rotate", "at", "advance" };

// Estilo por-primitiva (§7.5) compartido por PrimStmt y compound (§9.4):
// color/fill/line_width + tramado (hatch/hatch_gap, §4.11) + contorno (color con
// relleno). Emite en `attrs` los GraphicsItem que el llamador acota con push/pop.
static void emitPrimStyle(const std::map<std::string, ExprPtr> &named, Scope &s,
                          GraphicsItemList &attrs) {
  for (const char *k : {"color", "fill", "line_width", "dash", "cap", "join"}) {
    auto it = named.find(k);
    if (it != named.end()) emitStyleAttr(k, it->second->eval(s), attrs);
  }
  // Tramado y gradiente son la misma ranura (cómo se rellena un área que no es de
  // un color plano). Entre registros gana el último —lo resuelve Display::setHatch/
  // setGradient—, pero en la MISMA primitiva no hay orden que interpretar: es una
  // contradicción, y descartar una en silencio es justo el destino que §7.5 evita.
  if (named.count("hatch") && named.count("gradient"))
    evalError("hatch y gradient son rellenos incompatibles en la misma primitiva");
  if (named.count("hatch")) {   // §4.11: hatch=ángulo|"estilo" [+ hatch_gap/hatch_angle]
    Value hv = named.at("hatch")->eval(s);
    double gap = named.count("hatch_gap") ? named.at("hatch_gap")->eval(s).numero() : 4.0;
    bool angGiven = named.count("hatch_angle");
    double ang = angGiven ? named.at("hatch_angle")->eval(s).numero() : 0.0;
    emitHatch(hv, gap, attrs, ang, angGiven);
  }
  if (named.count("gradient")) {   // §4.14: gradient=[colores] [+ gradient_angle]
    Value gv = named.at("gradient")->eval(s);
    double ang = named.count("gradient_angle") ? named.at("gradient_angle")->eval(s).numero() : 0.0;
    emitGradient(gv, ang, attrs);
  }
  // color= junto a un relleno (fill=, hatch o gradient) = contornear (§4). El
  // gradiente entra por la misma puerta: la banda del espectro lleva borde negro.
  if (named.count("color") &&
      (named.count("fill") || named.count("hatch") || named.count("gradient")))
    attrs.push_back(std::make_unique<GraphicsState>(GS_OUTLINEFILL));
}

// Emite el/los GraphicsItem de un atributo de estilo (color/fill/line_width).
// Compartido por la sentencia de estado (§7) y el atributo por-primitiva (§7.5).
// El color acepta cadena (nombre/hex) o número (RGB directo, p.ej. gray()).
// Devuelve true si reconoció el atributo.
static bool emitStyleAttr(const std::string &name, const Value &v, GraphicsItemList &out) {
  if (name == "color") {
    if (v.type == Value::STRING && v.str == "none")
      evalError("color \"none\" no existe: para un relleno sin contorno da `fill=` sin `color=`");
    auto a = std::make_unique<Attribute>();
    a->set(AT_LCOLOR, colorFromValue(v));
    out.push_back(std::move(a));
    return true;
  }
  if (name == "fill") {
    if (v.type == Value::STRING && v.str == "none") { out.push_back(std::make_unique<GraphicsState>(GS_NOFILL)); return true; }
    auto a = std::make_unique<Attribute>();
    a->set(AT_FCOLOR, colorFromValue(v));
    out.push_back(std::move(a));
    out.push_back(std::make_unique<GraphicsState>(GS_FILL));        // activar relleno (§4)
    return true;
  }
  if (name == "line_width") {
    auto a = std::make_unique<Attribute>();
    a->setF(AT_LWIDTH, v.numero());                                      // pt directo (§4.10)
    out.push_back(std::move(a));
    return true;
  }
  if (name == "font_size") {                                        // §14: alto de texto en pt
    auto a = std::make_unique<Attribute>();
    a->set(AT_THEIGHT, (int)v.numero());   // estado en el flujo (V1 THEIGHT): conmutable mid-doc
    out.push_back(std::move(a));
    return true;
  }
  if (name == "font") {                                             // §14.3: cara base (roman/italic/…)
    auto a = std::make_unique<Attribute>();
    a->set(AT_TSTYLE, caraDe("font", v));
    out.push_back(std::move(a));
    return true;
  }
  if (name == "align") {                                            // §4.8: horizontal (left/center/right)
    int a = alignCode("align", v);
    if (a != 0) g_flags.using_textalign = true;   // EPS: activa el prólogo /cshow /rshow (si no, cae en el operador cshow real de PS y truena typecheck)
    auto at = std::make_unique<Attribute>(); at->set(AT_TALIGN, a); out.push_back(std::move(at));
    return true;
  }
  if (name == "valign") {
    int a = valignCode("valign", v);
    auto at = std::make_unique<Attribute>(); at->set(AT_TVALIGN, a); out.push_back(std::move(at));
    return true;
}
  if (name == "dash") {                             // §4.10: patrón de línea
    // El orden ES el índice de dashArrayForIndex.
    int idx = valorDeLista("dash", v, {"solid", "longdashed", "dashed", "dotted", "dashdot",
                                       "dashdotdot", "shortdashed"});
    auto a = std::make_unique<Attribute>(); a->set(AT_LSTYLE, idx); out.push_back(std::move(a));
    return true;
  }
  if (name == "cap" || name == "join") {            // §4.10: extremos y uniones
    // El orden ES el código de setlinecap/setlinejoin, que PDF comparte.
    const bool cap = name == "cap";
    int idx = cap ? valorDeLista("cap", v, {"butt", "round", "square"})
                  : valorDeLista("join", v, {"miter", "round", "bevel"});
    auto a = std::make_unique<Attribute>(); a->set(cap ? AT_LCAP : AT_LJOIN, idx);
    out.push_back(std::move(a));
    return true;
  }
  return false;   // hatch (manejado aparte por emitHatch) / transform… → pendientes
}

SrcPos g_evalPos;
std::vector<CallFrame> g_callStack;

// Los marcos seguidos e iguales se resumen: una recursión sin paro (§18) apila
// max_depth veces la misma llamada, y esa pared taparía la llamada de fuera.
void printCallStack() {
  for (size_t i = g_callStack.size(); i > 0;) {
    const CallFrame &f = g_callStack[--i];
    const std::string linea = f.donde + " " + lugar(f.desde);
    size_t repetidos = 0;
    while (i > 0 && g_callStack[i - 1].donde + " " + lugar(g_callStack[i - 1].desde) == linea) {
      --i;
      ++repetidos;
    }
    std::fprintf(stderr, "  %s", linea.c_str());
    if (repetidos == 1) std::fprintf(stderr, " (y 1 vez más)");
    if (repetidos > 1)  std::fprintf(stderr, " (y %zu veces más)", repetidos);
    std::fprintf(stderr, "\n");
  }
}

struct Stmt {
  SrcPos pos;                      // dónde empieza (lo llena parseStatement)
  virtual ~Stmt() {}
  virtual void exec(Scope &, MetaGrafica &, GraphicsItemList &) = 0;
  // Ejecutar y reproducir estilo SIEMPRE por aquí, no por exec() ni
  // replayRuleStyle() directos: anotan la sentencia en curso para evalError. Una
  // sentencia sintetizada por el compilador (sin `pos`) hereda la de quien la creó.
  // Restauración explícita y no RAII: evalError sale del proceso.
  void run(Scope &s, MetaGrafica &mg, GraphicsItemList &out) {
    const SrcPos saved = g_evalPos;
    if (pos.line) g_evalPos = pos;
    exec(s, mg, out);
    g_evalPos = saved;
  }
  void replay(Scope &s, MetaGrafica &mg, GraphicsItemList &out) {
    const SrcPos saved = g_evalPos;
    if (pos.line) g_evalPos = pos;
    replayRuleStyle(s, mg, out);
    g_evalPos = saved;
  }
  // true solo en las sentencias de transformación local (§11.1): apilan una
  // matriz de mundo (OPMPUSH) que el bloque/struct contenedor debe desapilar.
  virtual bool isTransform() const { return false; }
  // Estilo del cuerpo del plot que un `rule` hereda por su POSICIÓN (§11). Los
  // notables se dibujan DESPUÉS del cuerpo —para quedar encima— y por tanto fuera
  // de su push/pop, así que el estado no les llega solo: PlotStmt lo REPRODUCE
  // recorriendo las sentencias que preceden a cada rule. No se reproduce el estado
  // «tal como quedó», porque no existe: el parser no lleva una máquina de estado,
  // emite Attributes, así que replay es la única forma disponible.
  //
  // Solo lo sobrescribe lo que de verdad se filtra a lo que sigue en el bloque:
  // StateStmt (los tres de §13.8) e IncludeStmt, que empalma su programa SIN
  // acotarlo. Los cuerpos de if/for/{ } y las structs sí acotan el estado —medido:
  // un `color` dentro de ellos no alcanza a la sentencia siguiente—, así que el
  // default vacío no es una omisión sino la semántica: el replay REPRODUCE el
  // alcance léxico, no lo aproxima.
  virtual void replayRuleStyle(Scope &, MetaGrafica &, GraphicsItemList &) {}
};
using StmtPtr = std::unique_ptr<Stmt>;

// Nº de sentencias de transformación DIRECTAS en un cuerpo: el bloque/struct que
// lo ejecuta emite ese número de OPMPOP al final para restaurar la matriz (§11.1).
// Las anidadas (dentro de for/if/{}) las restaura su propio contenedor.
static int countTransforms(const std::vector<StmtPtr> &body) {
  int n = 0;
  for (const auto &s : body) if (s->isTransform()) n++;
  return n;
}
static void popTransforms(int n, GraphicsItemList &out) {
  for (int i = 0; i < n; i++) {
    auto t = std::make_unique<Transform>();
    t->setOperation(OPMPOP);
    out.push_back(std::move(t));
  }
}

// Argumento de sentencia de estado: número (Term) o cadena (color).
struct SArg { bool isStr = false; ExprPtr num; std::string str; };

struct StateStmt : Stmt {
  std::string name;
  std::vector<SArg> args;
  // Los TRES que `rule` acepta también como argumento (§13.8), y no más. La regla
  // queda simétrica y explicable —hereda lo mismo que puede recibir— y el recorte
  // no es de estilo: `fill` dejaría el notable RELLENO Y SIN TRAZO, un path de un
  // solo segmento con área nula, invisible en SVG y PDF (Lección 6, la fuga que el
  // push/pop del cuerpo existe para cerrar; la invariante (b) de la Capa 3 la caza
  // solo si hay una figura del corpus donde mirar). `font_size` achicaría el
  // rótulo —para eso está `label_size=`— y `hatch`/`gradient` no pintan nada sobre
  // una línea trazada, pero sí replicarían sus definiciones.
  void replayRuleStyle(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    if (name == "color" || name == "line_width" || name == "dash") exec(s, mg, out);
  }
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &out) override {
    if (name == "outlinefill") {              // §4.11: contornea los rellenos del bloque
      // Como siempre hay color de trazo, el contorno no puede inferirse de `color=`
      // (eso solo aplica al registro por-primitiva, §4); aquí es explícito.
      // `outlinefill` / `outlinefill true` = on; `outlinefill false` = off.
      bool on = args.empty() || (args[0].isStr ? args[0].str != "false"
                                                : args[0].num->eval(s).numero() != 0.0);
      out.push_back(std::make_unique<GraphicsState>(on ? GS_OUTLINEFILL : GS_NOOUTLINEFILL));
      return;
    }
    if (args.empty()) return;
    if (name == "hatch") {          // §4.11: hatch <ángulo>|"estilo" [paso] (posicionales)
      Value v = args[0].isStr ? Value(args[0].str) : args[0].num->eval(s);
      double gap = (args.size() > 1 && !args[1].isStr) ? args[1].num->eval(s).numero() : 4.0;
      emitHatch(v, gap, out);
      return;
    }
    if (name == "gradient") {       // §4.14: gradient [colores] [ángulo] (posicionales)
      Value v = args[0].isStr ? Value(args[0].str) : args[0].num->eval(s);
      double ang = (args.size() > 1 && !args[1].isStr) ? args[1].num->eval(s).numero() : 0.0;
      emitGradient(v, ang, out);
      return;
    }
    // El Value COMPLETO, no su .num: colapsarlo a número perdía la cadena guardada en
    // una variable, y `c = "red"` seguido de `color c` dibujaba en negro.
    Value v = args[0].isStr ? Value(args[0].str) : args[0].num->eval(s);
    // emitStyleAttr YA devolvía si reconoció el nombre; el retorno se descartaba,
    // así que una sentencia de estado mal escrita (`colour 0.5`) compilaba, no
    // hacía nada y NO avisaba: figura plausible pero equivocada, la misma clase
    // de fallo que motivó checkCoordPairs y la validación 3k+1 de bezier. Es
    // fatal por el mismo argumento que hizo fatal a evalError: un documento
    // inválido no debe salir con código 0. Aquí solo llegan los nombres que no
    // atendieron las ramas de arriba (outlinefill/hatch), así que `false` es
    // inequívocamente "no lo conozco".
    if (!emitStyleAttr(name, v, out))
      evalError("sentencia de estado desconocida: ", name);
  }
};

// Transformación local como sentencia de estado (§11.1): translate/rotate/scale/
// shear. Post-multiplica la matriz de mundo (OPMPUSH) → afecta a lo que sigue en
// el bloque; el contenedor la desapila al salir (countTransforms/popTransforms).
// La rotación es alrededor del origen del marco vigente (matriz), no de la pluma.
struct TransformStmt : Stmt {
  int mop;                    // OPMTL/OPMRT/OPMSC/OPMSH
  std::vector<ExprPtr> args;
  bool isTransform() const override { return true; }
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &out) override {
    auto n = [&](size_t i) { return i < args.size() ? args[i]->eval(s).numero() : 0.0; };
    Matrix m;
    switch (mop) {
      case OPMTL: m.translate(n(0), n(1)); break;
      case OPMRT: m.rotate(n(0)); break;
      case OPMSC: {
        double sx = n(0), sy = args.size() >= 2 ? n(1) : sx;
        if (sx != sy) g_flags.using_ellipse = true;   // círculo bajo escala anisótropa → elipse
        m.scale(sx, sy);
        break;
      }
      case OPMSH: g_flags.using_ellipse = true; m.shear(n(0), n(1)); break;
    }
    auto t = std::make_unique<Transform>();
    t->setOperation(OPMPUSH); t->setMatrix(m);
    out.push_back(std::move(t));
  }
};

// Un nombre es un número (o un punto, o una lista) o un trayecto, no las dos cosas: sin
// `path` delante, `p = 3` tras `p = { … }` parecería cambiar el trayecto y no lo haría. El
// cuerpo de una struct tiene sus nombres aparte, como siempre.
static void exigeNoTrayecto(Scope &s, const std::string &name) {
  if (s.pathAssignable(name))
    evalError(("`" + name + "` ya es un trayecto y no puede ser también una variable; usa otro nombre "
               "para ").c_str(), "una de las dos cosas");
}
static void exigeNoVariable(Scope &s, const std::string &name) {
  if (s.findAssignable(name))
    evalError(("`" + name + "` ya es una variable y no puede ser también un trayecto; usa otro nombre "
               "para ").c_str(), "una de las dos cosas");
}

struct AssignStmt : Stmt {
  std::string name;
  ExprPtr val;
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &) override {
    // Alcance tipo bloque (C/JS): si la variable ya existe en un ámbito ancestro,
    // se modifica AHÍ; si no, se crea local. Así un `w = …` dentro de un if/else
    // altera el `w` declarado afuera (no se necesita el else para dar un default).
    // MG no tiene declaración explícita (let/var), así que la asignación es el
    // único mecanismo y esta es la semántica intuitiva. (Las lecturas ya subían
    // vía Scope::find.) Evalúa antes de asignar.
    //
    // ⚠️ …pero la subida NO cruza el cuerpo de una struct (`findAssignable`, no
    // `find`). Hasta el 2026-08-03 sí lo cruzaba, y era un bug: una struct que
    // asignara `qx` se llevaba por delante el `qx` de quien la invocaba, sin error
    // y sin aviso. Grave por `lib/`, donde los nombres son cortos y el usuario no
    // ve el cuerpo. Los PARÁMETROS ya estaban aislados, así que la asimetría era
    // además engañosa: leías la firma y concluías, razonablemente, que el interior
    // no te tocaba nada.
    Value v = val->eval(s);
    exigeNoTrayecto(s, name);
    if (Value *p = s.findAssignable(name)) *p = std::move(v);
    else                                   s.vars[name] = std::move(v);
  }
};

// Tope de expansión de structs recursivas (§18) y contador vigente. Declarados
// aquí porque ConfigStmt (`max_depth n`) los fija; se usan en execStructBody,
// junto a las structs, donde está el razonamiento.
static int g_maxDepth = 32;
static int g_structDepth = 0;

// Una ventana con xmin >= xmax o ymin >= ymax no tiene uso: la DEGENERADA (ancho o alto
// cero) deja todo fuera del lienzo, y la INVERTIDA no refleja un eje sino que GIRA la
// figura 180° —la escala uniforme sale negativa y voltea los dos a la vez; medido el
// 2026-11-25: `10 0 0 10` y `0 10 10 0` dan la misma salida—. El tropiezo típico es el
// orden x0 y0 x1 y1 de SVG/PostScript, así que si reordenar da una ventana válida, se
// sugiere. Hasta el 2026-11-25 solo avisaba «la figura sale EN BLANCO» (y la invertida,
// ni eso).
//
// ⚠️ La ventana LOCAL de una struct es otra cosa: se normaliza POR EJE a la caja unidad,
// y ahí invertir un eje SÍ lo refleja, y solo a él (medido: `1 0 0 1` refleja x, `0 1 1 0`
// refleja y). Por eso para ella se rechaza solo la degenerada (`allowInverted`), que
// dividiría entre cero.
static void checkWindow(double a, double b, double c, double d, const char *where,
                        bool allowInverted = false) {
  if (allowInverted) {
    if (a == b || c == d)
      evalError((std::string(where) + " tiene ancho o alto cero (xmin == xmax o ymin == "
                 "ymax): no hay caja que normalizar.").c_str());
    return;
  }
  if (a < b && c < d) return;
  char buf[512];
  int n = std::snprintf(buf, sizeof buf, "%s %g %g %g %g: el orden es xmin xmax ymin ymax, y "
                        "hace falta xmin < xmax y ymin < ymax (un eje invertido no lo "
                        "refleja: gira la figura 180°).", where, a, b, c, d);
  if (a < c && b < d && n > 0 && (size_t)n < sizeof buf)
    std::snprintf(buf + n, sizeof buf - n, " Si lo escribiste como x0 y0 x1 y1, es: "
                  "%s %g %g %g %g", where, a, c, b, d);
  evalError(buf);
}

struct ConfigStmt : Stmt {
  std::string which;
  std::vector<ExprPtr> args;
  ExprPtr stretchE;                        // world_window ... stretch= (null = meet)
  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &) override {
    auto n = [&](size_t i) { return args[i]->eval(s).numero(); };
    if (which == "display_size")      { g_fijaLienzo = true; mg.setDimension(n(0), n(1)); }
    else if (which == "max_depth") {           // §18: tope de expansión recursiva
      int d = (int)n(0);
      if (d < 1) { evalError("max_depth debe ser al menos 1, se dio: ", std::to_string(d)); return; }
      g_maxDepth = d;
    }
    else if (which == "world_window") {
      checkWindow(n(0), n(1), n(2), n(3), "world_window");
      mg.setWindow(n(0), n(2), n(1) - n(0), n(3) - n(2));
      mg.setStretch(stretchE && stretchE->eval(s).numero() != 0.0);    // §13.7 marco de datos
    }
  }
};

// Directorio del archivo principal (para resolver includes relativos, §15).
// Definición de la global declarada `extern` en parserv3.h; main.cpp la fija.
std::string g_baseDir;

// include "archivo.mg" (§15): trae las structs/definiciones de otro archivo al
// espacio global. Se lee y parsea en tiempo de parseo (parseInclude); su cuerpo
// se ejecuta aquí en orden, antes de que el archivo principal lo use.
struct IncludeStmt : Stmt {
  std::vector<StmtPtr> prog;
  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    for (auto &st : prog) st->run(s, mg, out);
  }
  // El ÚNICO que empalma sentencias sin push/pop, y por eso el único que hay que
  // atravesar: un `color` en la cabeza de un `.mg` incluido sí alcanza a lo que
  // sigue en el bloque —medido—, así que el rule tiene que verlo como lo ve el
  // resto del cuerpo. Recursa (un include puede incluir).
  void replayRuleStyle(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    for (auto &st : prog) st->replay(s, mg, out);
  }
};

// Bloque anónimo (§7.1): apila/restaura el estado gráfico (gsave/grestore) y
// abre un ámbito léxico hijo para las variables.
struct BlockStmt : Stmt {
  std::vector<StmtPtr> body;
  void exec(Scope &parent, MetaGrafica &mg, GraphicsItemList &out) override {
    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
    Scope child(&parent);                  // reads y writes suben al padre (AssignStmt); nombres nuevos = locales
    // La cámara (view3d) es estado de EVALUACIÓN, no matriz: no la desapila
    // popTransforms, así que se acota aquí a mano. Sin esto, un view3d dentro de
    // un bloque se filtraría a todo lo que siguiera.
    const View3D savedView = g_view3d;
    for (auto &st : body) st->run(child, mg, out);
    g_view3d = savedView;
    popTransforms(countTransforms(body), out);   // restaura transforms locales (§11.1)
    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// --- Structs (§8): definición reutilizable + invocación paramétrica/recursiva -
struct StructDef {
  std::string name;
  std::vector<std::string> params;
  std::vector<ExprPtr> defaults;   // paralelo a params; null si no hay default
  std::vector<bool> paramIsPath;   // paralelo a params (§8.x): true si se declaró `&nombre`
  std::vector<StmtPtr> body;
  // Ventana local (world_window DENTRO del cuerpo): define la caja de coordenadas
  // que place/fit normalizan al locus/rectángulo (§10, §16). 4 exprs
  // [xmin xmax ymin ymax]; vacío = caja unitaria (sin normalizar).
  std::vector<ExprPtr> localWindow;
};

// Caja de coordenadas de un struct (origen + tamaño) para place/fit.
struct Box { double x = 0, y = 0, dx = 1, dy = 1; };
static Box structBox(Scope &s, const StructDef *def) {
  if (def->localWindow.size() == 4) {
    double a = def->localWindow[0]->eval(s).numero(), b = def->localWindow[1]->eval(s).numero();
    double c = def->localWindow[2]->eval(s).numero(), d = def->localWindow[3]->eval(s).numero();
    checkWindow(a, b, c, d, ("world_window de la struct " + def->name).c_str(),
                /*allowInverted=*/true);
    return Box{a, c, b - a, d - c};
  }
  return Box{0, 0, 1, 1};
}

// Bbox de un path (§9): caja fuente de fit(<PathExpr>) y de path_width (paso 5
// de plan_struct_params.md, factorizado de FitStmt::exec). Vacío = caja nula;
// el llamador decide qué hacer (fit-de-path ya comprueba path.empty() antes).
static Box path_bbox(const Path &path) {
  if (path.empty()) return Box{0, 0, 0, 0};
  double minx = path[0].x, miny = path[0].y, maxx = path[0].x, maxy = path[0].y;
  for (const point &p : path) {
    if (p.x < minx) minx = p.x;
    if (p.x > maxx) maxx = p.x;
    if (p.y < miny) miny = p.y;
    if (p.y > maxy) maxy = p.y;
  }
  return Box{minx, miny, maxx - minx, maxy - miny};
}

// Registro global (§15: nombres globales). Posee las definiciones.
static std::map<std::string, std::unique_ptr<StructDef>> g_structs;
static std::string claveDe(const StructDef &d) { return d.name + (d.params.empty() ? "()" : "(…)"); }
static void usaStruct(const StructDef &d) { g_usadas.insert(claveDe(d)); }

// Escala datos → página del plot cuyo contenido se está ejecutando. La usa `smooth`
// (§9.2), que dobla según la DISTANCIA entre nodos: medida en datos, con y de 0 a
// 1000 y x de 0 a 6, la curva se salía del eje y cambiaba con las unidades. En un
// eje log la página es el logaritmo, y así ningún control baja de cero. La usan
// también sample, point_at y angle_at, que reparten por longitud de arco.
struct PlotScale {
  bool on = false, xlog = false, ylog = false;
  double kx = 1, ky = 1;                       // cm de la caja por unidad (o por década)
  bool covers(const Path &p) const {           // un dato imposible lo señala luego el plot
    for (const point &q : p)
      if ((xlog && q.x <= 0) || (ylog && q.y <= 0)) return false;
    return on;
  }
  point toPage(point p) const {
    return point(kx * (xlog ? std::log10(p.x) : p.x), ky * (ylog ? std::log10(p.y) : p.y));
  }
  point toData(point p) const {
    return point(xlog ? std::pow(10, p.x/kx) : p.x/kx, ylog ? std::pow(10, p.y/ky) : p.y/ky);
  }
  Path toPage(Path p) const { for (point &q : p) q = toPage(q); return p; }
  Path toData(Path p) const { for (point &q : p) q = toData(q); return p; }
  // Ángulo de la página → el que esperan rotate y marker_orient. El plot lineal les
  // aplica su matriz, así que va en datos; el log no los toca, y va el de la página.
  double angleFor(double deg) const {
    if (xlog || ylog) return deg;
    const double a = deg*M_PI/180.0;
    return std::atan2(std::sin(a)/ky, std::cos(a)/kx)*180.0/M_PI;
  }
};
static PlotScale g_plotScale;

// --- Profundidad de recursión (§18) -----------------------------------------
// Una struct puede invocarse a sí misma (§8.1). Sin límite, una recursión sin
// condición de paro agota la pila del proceso y el compilador MUERE POR SEÑAL,
// que es el único modo de falla que no pasa por evalError. `max_depth n` fija el
// tope; 32 de default, como pide la spec.
//
// El límite es también SEMÁNTICA, no solo defensa: el listado V0 del árbol
// fractal (Ciencias 21, 1991, Apéndice 1; ver examples/fractal_tree.mg) NO tiene
// condición de paro —V0 no tenía condicionales— así que la profundidad era lo
// único que lo detenía. Con V1 la palabra sobrevivió en el léxico (MAXDEEP,
// src/mgpp.l) pero nadie la aplicaba. (g_maxDepth/g_structDepth se declaran
// arriba, junto a ConfigStmt, que es quien fija el tope.)
//
// Ejecuta el CUERPO de una struct llevando la cuenta de profundidad. Único punto
// por el que pasan los cinco sitios que expanden un cuerpo (invoke, repeat, fit,
// buildStructure y el volcado temporal de plot-log), para que ninguno se salte la
// guarda. Save/restore explícito y no RAII: el proyecto compila sin excepciones,
// así que el único camino que se salta el decremento es evalError, que sale del
// proceso.
static void execStructBody(const StructDef *def, Scope &local, MetaGrafica &mg,
                           GraphicsItemList &out) {
  // El cuerpo de una struct es una FRONTERA para las escrituras: lo que se asigne
  // aquí dentro es local y no alcanza al llamador. Se marca en este único punto por
  // la misma razón que la guarda de profundidad — los cinco sitios pasan por aquí y
  // así ninguno se lo puede saltar.
  local.barrier = true;
  if (g_structDepth >= g_maxDepth) {
    evalError("profundidad de recursión excedida (§18) en la struct: ",
              def->name + " — max_depth = " + std::to_string(g_maxDepth) +
                  ". ¿Falta la condición de paro (if, §8.1)?");
    return;                                   // inalcanzable: evalError es fatal
  }
  ++g_structDepth;
  g_callStack.push_back(CallFrame{"en la struct " + def->name + ", llamada desde", g_evalPos});
  const PlotScale scale = g_plotScale;
  g_plotScale = PlotScale();                  // el cuerpo va en SUS coordenadas, no en datos
  for (auto &st : def->body) st->run(local, mg, out);
  g_plotScale = scale;
  g_callStack.pop_back();
  --g_structDepth;
}

// Bandera de contexto: activa mientras PlotStmt ejecuta contenido en modo LOG
// (plan_plot.md Fase 4 Paso 5). Los colocadores de structs (invoke/repeat/fit/
// place) la consultan y erroran: una struct dibuja en coords LOCALES y el motor
// aplica su matriz en draw-time, así que el mapper puntual del plot (no afín)
// daría matriz(map(p)) ≠ map(matriz(p)). Detección en la SENTENCIA, no en el item
// (evita falsos negativos de structs sin Transform y falsos positivos de rotate).
static bool g_plotLogContext = false;
static bool logPlotBlocksStruct(const char *what) {
  if (!g_plotLogContext) return false;
  evalError("structs dentro de un plot logarítmico: aún no soportado (", std::string(what) + ")");
  return true;
}

// Una función y una struct no comparten nombre: `f(2)` sería una cosa como sentencia y otra
// dentro de una cuenta.
static void nombreRepetido(const std::string &n) {
  evalError(("`" + n + "` no puede ser a la vez una struct y una función; usa otro nombre para ").c_str(),
            "una de las dos");
}

std::map<std::string, const FuncDef *> g_funcs;
static int g_funcDepth = 0;

// El cuerpo ve sus parámetros y las variables del DOCUMENTO, no las de quien llama: con el
// ámbito del llamador, el resultado dependería de cómo se llamen allá las variables.
Value llamaFuncion(const FuncDef &f, std::vector<Value> &args, Scope &sc) {
  if (args.size() != f.params.size())
    return evalError(("la función `" + f.name + "` lleva " + std::to_string(f.params.size()) +
                      (f.params.size() == 1 ? " argumento" : " argumentos") + " y recibió ").c_str(),
                     std::to_string(args.size()));
  if (g_funcDepth >= g_maxDepth)
    return evalError(("la función `" + f.name + "` se llama a sí misma sin parar: max_depth = ").c_str(),
                     std::to_string(g_maxDepth));
  Scope local(sc.root());
  for (size_t i = 0; i < args.size(); i++) local.vars[f.params[i]] = std::move(args[i]);
  const SrcPos llamada = g_evalPos;
  ++g_funcDepth;
  g_callStack.push_back(CallFrame{"en la función " + f.name + ", llamada desde", llamada});
  g_evalPos = f.pos;
  Value v = f.cuerpo->eval(local);
  g_evalPos = llamada;
  g_callStack.pop_back();
  --g_funcDepth;
  return v;
}

struct FuncDefStmt : Stmt {
  std::unique_ptr<FuncDef> def;
  void exec(Scope &, MetaGrafica &, GraphicsItemList &) override {
    if (g_structs.count(def->name)) nombreRepetido(def->name);
    auto it = g_funcs.find(def->name);
    if (it != g_funcs.end()) {
      // El mismo archivo incluido dos veces trae la misma definición, y no es un choque.
      const SrcPos &o = it->second->pos;
      if (std::string(o.file) != def->pos.file || o.line != def->pos.line || o.col != def->pos.col)
        evalError(("la función `" + def->name + "` ya está definida en ").c_str(), lugar(o));
    }
    g_funcs[def->name] = def.get();          // la posee el AST, que vive hasta el final
  }
};

struct StructDefStmt : Stmt {
  std::unique_ptr<StructDef> def;
  void exec(Scope &, MetaGrafica &, GraphicsItemList &) override {
    if (g_funcs.count(def->name)) nombreRepetido(def->name);
    anotaDefinida(pos, claveDe(*def), "la struct `" + def->name + "`");
    g_structs[def->name] = std::move(def);   // registra; el registro pasa a poseerla
  }
};

// ── Álgebra de paths (§9) ────────────────────────────────────────────────────
// Un PathExpr evalúa a un Path (= std::vector<point>). Vive APARTE de la jerarquía
// Expr/Value (que solo transporta escalares/cadenas/listas), igual que g_structs
// vive aparte de Scope::vars: un Value no puede llevar un Path. Todas las ops son
// funcionales (no mutan su operando).
struct PathExpr {
  virtual ~PathExpr() {}
  virtual Path evalPath(Scope &s) const = 0;
  // ¿Trae puntos de CONTROL de Bézier (sine/smooth) en vez de vértices? Se sabe por
  // la PROCEDENCIA, no por contar 3k+1 puntos: un cuadrilátero también tiene cuatro.
  virtual bool isBezier(Scope &) const { return false; }
  virtual std::string nombre() const { return ""; }      // solo el de `&nombre`
  // ¿Es un bloque de puntos escrito { … }? `path +=` lo añade tal cual; lo demás lo suelda.
  virtual bool esBloque() const { return false; }
};
using PathExprPtr = std::unique_ptr<PathExpr>;
struct TrayectoExpr : Expr {     // un trayecto dentro de un bloque: { 0 0  &p  5 5 }
  PathExprPtr p;
  explicit TrayectoExpr(PathExprPtr x) : p(std::move(x)) {}
  const PathExpr *trayecto() const override { return p.get(); }
  Value eval(Scope &) const override {
    return evalError("aquí va un número o un punto, y llegó el trayecto ", p->nombre());
  }
};
static PathValue evalPathValue(const PathExpr &e, Scope &s) {
  PathValue v;
  v.pts = e.evalPath(s);
  v.bezier = e.isBezier(s);
  return v;
}

// path_width(&p) (§8.x/§9, decisión 6 de plan_struct_params.md): reducción
// path→número (extensión en x del bbox), no un CallExpr más — su argumento es
// un PathExpr, no un Expr (la misma razón por la que Path vive aparte de
// Value, ver el comentario de arriba; aquí la fuga va al revés: lo que sale
// es un double corriente). Nombre PROVISIONAL: primer miembro construido de
// una familia reservada (path_height, path_x_bounds — decisión 7), se refina
// cuando todo funcione.
static point puntoDe(const char *, const Value &);

struct PathWidthExpr : Expr {
  PathExprPtr arg;
  Value eval(Scope &s) const override {
    return Value(path_bbox(arg->evalPath(s)).dx);
  }
};

// path_x_min_at_y/path_x_max_at_y(&p, y [, expand]): abscisas donde el path
// cruza la horizontal y — los puntos de retorno de una curva de potencial.
// Van DOS expresiones porque una expresión de MG devuelve un número (§5.2) y
// aquí salen dos; cada una calcula ambas y devuelve su lado.
//
// `expand` ensancha el par por FRACCIÓN del tramo (no por una cantidad
// absoluta): a-f·(b-a), b+f·(b-a). La fracción es lo que permite escribirlo
// sin conocer de antemano el ancho en cm — es justo lo que se necesita para
// alojar una onda con colas planas, donde f = 0.5/(path_width(&onda)-1).
struct PathXBoundExpr : Expr {
  PathExprPtr arg;
  ExprPtr level;
  ExprPtr expand;                    // opcional (nulo = 0)
  bool wantMax = false;
  Value eval(Scope &s) const override {
    const double y = level->eval(s).numero();
    double xmin = 0, xmax = 0;
    if (!path_x_bounds_at_y(arg->evalPath(s), y, xmin, xmax))
      evalError(wantMax ? "path_x_max_at_y: el path no cruza y = "
                        : "path_x_min_at_y: el path no cruza y = ",
                std::to_string(y));
    if (expand) {
      const double f = expand->eval(s).numero() * (xmax - xmin);
      xmin -= f;
      xmax += f;
    }
    return Value(wantMax ? xmax : xmin);
  }
};

// point_at(&p, t [, curve=b]) / angle_at(&p, t [, curve=b]) — familia de muestreo
// (§9, α+β). point_at devuelve un PUNTO ([x,y], una lista de 2: funciona en at=/box=,
// aún no en un bloque {}); angle_at devuelve el ángulo de la tangente (un número).
// El flag `curve` (default false) interpreta el path como vértices (lineal) o como
// controles bézier (evalúa la cúbica): ver splines.h. El parámetro t recorre el path
// por longitud de arco, así que t=0.5 es el medio GEOMÉTRICO.
struct PathPointExpr : Expr {
  PathExprPtr arg;
  ExprPtr param;
  ExprPtr curve;                     // opcional (nulo = false)
  bool wantAngle = false;
  Value eval(Scope &s) const override {
    double t = param->eval(s).numero();
    bool c = curve ? curve->eval(s).numero() != 0.0 : false;
    Path p = arg->evalPath(s);
    const bool page = g_plotScale.covers(p);   // dentro de un plot, el arco se mide en la página
    if (page) p = g_plotScale.toPage(p);
    if (wantAngle) {
      const double a = path_angle(p, t, c);
      return Value(page ? g_plotScale.angleFor(a) : a);
    }
    point q = path_point(p, t, c);
    if (page) q = g_plotScale.toData(q);
    return Value::punto(q.x, q.y);
  }
};

// Argumento de invocación de struct (§8.x): exactamente uno de los dos se
// llena, nunca ambos. Un solo tipo para posicionales y nombrados, en vez de
// una lista de paths aparte, para que el índice posicional siga
// correspondiendo 1:1 con StructDef::params/paramIsPath (decisión 4 de
// plan_struct_params.md) — con listas paralelas separadas, `Nivel(&pw0, 3)`
// perdería la correspondencia entre el path y el parámetro 0.
struct Arg { ExprPtr e; PathExprPtr p; };

// Liga los parámetros de una struct al ámbito local — compartido por
// InvokeStmt y FitStmt (§8.x, §10.2): ambos colocan una invocación, solo
// cambia cómo se posiciona el resultado después. Todo se evalúa
// AQUÍ, una vez: un parámetro &path queda como PathValue y el
// resto evalúa a Value en el ámbito del llamador, o el default en el ámbito
// local (los defaults ya pueden referirse a parámetros anteriores).
//
// Dos pasadas, no una: TODOS los params path se ligan antes de evaluar
// CUALQUIER default (decisión 6/paso 5), sin importar el orden de
// declaración — un default como `w = path_width(&onda)` necesita encontrar
// `onda` ya ligado aunque `&onda` no sea el parámetro anterior.
static void bindStructParams(Scope &local, Scope &caller, StructDef *def,
                             std::vector<Arg> &pos, std::map<std::string, Arg> &named) {
  // --- Aridad (§8) ---------------------------------------------------------
  // Los parámetros PATH ya se validaban; los ESCALARES no, en ningún sentido: un
  // parámetro sin argumento y sin default caía a `Value(0)` EN SILENCIO y los
  // argumentos de más se descartaban igual de callados, los dos con código 0. Es
  // la peor variante de la familia porque el resultado es PLAUSIBLE: sobre
  // `struct S(a,b)`, `S(1)` dibujaba con b=0 y no había nada que lo delatara.
  //
  // Los tres casos son el mismo defecto —un argumento que no liga con nada, o un
  // parámetro que no recibe nada— así que se cierran juntos y aquí, que es el
  // punto por el que pasan la invocación directa y la de fit.
  if (pos.size() > def->params.size()) {
    evalError("demasiados argumentos en la struct: ",
              def->name + " — recibió " + std::to_string(pos.size()) +
                  " posicionales y declara " + std::to_string(def->params.size()));
    return;
  }
  for (const auto &kv : named) {
    const std::string &k = kv.first;
    // at/rotate/scale son modificadores de COLOCACIÓN (§8), no parámetros: los
    // consume InvokeStmt, y dentro de fit ya son error antes de llegar aquí.
    if (k == "at" || k == "rotate" || k == "scale") continue;
    bool isParam = false;
    for (size_t i = 0; i < def->params.size(); i++)
      if (def->params[i] == k) { isParam = true; break; }
    if (!isParam) {
      evalError("argumento nombrado desconocido en la struct: ",
                def->name + " — `" + k + "=` no es un parámetro suyo");
      return;
    }
  }
  auto argFor = [&](size_t i, const std::string &pn) -> const Arg * {
    if (i < pos.size()) {
      // Dar el mismo parámetro por posición y por nombre es ambiguo; antes ganaba
      // el posicional sin decir nada.
      if (named.count(pn)) {
        evalError("argumento duplicado (posicional y nombrado) en la struct: ",
                  def->name + " — parámetro " + pn);
        return nullptr;
      }
      return &pos[i];
    }
    auto nit = named.find(pn);
    return nit != named.end() ? &nit->second : nullptr;
  };
  for (size_t i = 0; i < def->params.size(); i++) {
    if (!(i < def->paramIsPath.size() && def->paramIsPath[i])) continue;
    const std::string &pn = def->params[i];
    const Arg *arg = argFor(i, pn);
    if (!arg)    { evalError("falta el argumento path del parámetro &", pn); return; }
    if (!arg->p) { evalError("se esperaba un path (&nombre) para el parámetro ", pn); return; }
    local.paths[pn] = evalPathValue(*arg->p, caller);
  }
  for (size_t i = 0; i < def->params.size(); i++) {
    if (i < def->paramIsPath.size() && def->paramIsPath[i]) continue;
    const std::string &pn = def->params[i];
    const Arg *arg = argFor(i, pn);
    if (arg) {
      if (!arg->e) { evalError("no se esperaba un path para el parámetro ", pn); return; }
      local.vars[pn] = arg->e->eval(caller);
    } else if (def->defaults[i]) {
      local.vars[pn] = def->defaults[i]->eval(local);
    } else {
      evalError("falta el argumento del parámetro en la struct: ",
                def->name + " — parámetro " + pn + " (sin valor por default)");
      return;
    }
  }
}

// Evalúa las coordenadas [from, to) de un bloque a sus puntos. Cada término es un
// ESCALAR, que se empareja con el siguiente, o un PUNTO ya hecho —una lista de 2, como
// devuelven point_at(&p,t) y xyz(x,y,z), o un literal (x,y)—, que aporta el par entero.
// Es la ÚNICA lectura de un bloque de coordenadas: hubo seis copias y solo dos admitían
// puntos, así que `polyline { (1,1) (2,2) }` valía y `path p = { (1,1) (2,2) }` no.
//
// Un trayecto, `&p` o `reverse(&p)`, pone ahí sus puntos, sea uno o veinte. Entre llaves nada se traslada: quien
// suelda es concat y `q += &p`.
static const PathValue *trayectoDe(Scope &s, const std::string &name) {
  const PathValue *p = s.findPath(name);
  if (!p) {
    if (s.find(name))
      evalError(("`" + name + "` es una variable, no un trayecto; se escribe sin el &: ").c_str(), name);
    evalError("path no definido: ", name);
  }
  g_usadas.insert("&" + name);
  return p;
}
static Path puntosDe(Scope &s, const std::vector<ExprPtr> &coords, size_t from, size_t to,
                     const std::string &quien) {
  Path path;
  bool pending = false;
  double px = 0;
  for (size_t i = from; i < to; i++) {
    if (const PathExpr *t = coords[i]->trayecto()) {        // sus puntos, tal cual: no se suelda
      if (pending)
        evalError("coordenada suelta sin pareja antes de un trayecto, en ", quien);
      const PathValue p = evalPathValue(*t, s);
      if (p.bezier && quien != "bezier") {
        const std::string n = t->nombre();
        evalError(((n.empty() ? "ese trayecto" : "`" + n + "`") + " es una curva y trae puntos de "
                   "control, que no van entre los de un bloque; pon en su lugar una muestra, sample(" +
                   (n.empty() ? "…" : "&" + n) + ", 60, curve=true), en ").c_str(), quien);
      }
      path.insert(path.end(), p.pts.begin(), p.pts.end());
      continue;
    }
    Value v = coords[i]->eval(s);
    if (v.type == Value::LIST) {
      if (v.items.size() != 2)
        evalError("una coordenada-lista debe ser un punto (x, y) (2 valores), en ", quien);
      if (pending)
        evalError("coordenada suelta sin pareja antes de un punto (x, y), en ", quien);
      path.push_back(point(v.items[0].numero(), v.items[1].numero()));
    } else if (!pending) {
      px = v.numero(); pending = true;
    } else {
      path.push_back(point(px, v.numero())); pending = false;
    }
  }
  if (pending)
    evalError("número impar de coordenadas (una quedó sin pareja), en ", quien);
  return path;
}
static Path puntosDe(Scope &s, const std::vector<ExprPtr> &coords, const std::string &quien) {
  return puntosDe(s, coords, 0, coords.size(), quien);
}
// Los bloques que piden exactamente dos puntos: un rectángulo, un segmento.
static Path dosPuntos(Scope &s, const std::vector<ExprPtr> &coords, const std::string &quien) {
  Path p = puntosDe(s, coords, quien);
  if (p.size() != 2)
    evalError((quien + " necesita dos puntos, { x1 y1  x2 y2 }, y recibió ").c_str(),
              std::to_string(p.size()));
  return p;
}

// Literal de puntos { x y  x y … }.
struct PathLiteral : PathExpr {
  std::vector<ExprPtr> coords;                 // pares x y (Term)
  Path evalPath(Scope &s) const override {
    return puntosDe(s, coords, "el literal de path");
  }
  bool esBloque() const override { return true; }
};

// Referencia &ID a un path nombrado. Un parámetro path de struct (§8.x) ENSOMBRECE
// uno del documento con el mismo nombre (decisión 3 de plan_struct_params.md): sale solo,
// porque los dos viven en el ámbito y se busca de dentro hacia fuera.
struct PathRef : PathExpr {
  std::string name;
  Path evalPath(Scope &s) const override {
    return trayectoDe(s, name)->pts;
  }
  std::string nombre() const override { return name; }
  bool isBezier(Scope &s) const override {
    const PathValue *p = s.findPath(name);
    return p && p->bezier;
  }
};

// Ops unarias (§9): transpose/flip_x/flip_y/reverse. La geometría vive en
// splines.cpp/.h (álgebra de datos, no de parseo); aquí solo se despacha sobre
// el path evaluado.
struct PathUnary : PathExpr {
  enum Op { TRANSPOSE, FLIP_X, FLIP_Y, REVERSE } op = TRANSPOSE;
  PathExprPtr arg;
  Path evalPath(Scope &s) const override {
    Path p = arg->evalPath(s);
    if (op == TRANSPOSE) return transpose_path(p);
    if (op == FLIP_X)    return flip_x_path(p);
    if (op == FLIP_Y)    return flip_y_path(p);
    return reverse_path(p);
  }
  bool isBezier(Scope &s) const override { return arg->isBezier(s); }
};

// rotate/scale/translate/shear(&p, …): la transformación de siempre, respecto al origen,
// aplicada a los puntos. Da la curva exacta también sobre puntos de control: una Bézier es
// invariante afín.
struct PathTransform : PathExpr {
  int mop = OPMRT;
  PathExprPtr arg;
  std::vector<ExprPtr> args;
  Path evalPath(Scope &s) const override {
    const double a = args[0]->eval(s).numero();
    const double b = args.size() > 1 ? args[1]->eval(s).numero() : a;
    Path p = arg->evalPath(s);
    transform_points(mop, a, b, p);
    return p;
  }
  bool isBezier(Scope &s) const override { return arg->isBezier(s); }
};

// concat(a, b, …): suelda paths en uno continuo (§9, variádico). La soldadura
// vive en concat_paths() (splines.cpp) —álgebra de datos, no de parseo—: cada
// operando se traslada para que su INICIO continúe desde el final del acumulado,
// sin auto-reversión (el autor orienta con reverse()). Así una media curva H y
// su espejo forman un perfil simétrico con `concat(reverse(flip_x(&H)), &H)`.
struct PathConcat : PathExpr {
  std::vector<PathExprPtr> parts;
  Path evalPath(Scope &s) const override {
    Path acc;
    for (auto &e : parts) acc = concat_paths(acc, e->evalPath(s));
    return acc;
  }
  bool isBezier(Scope &s) const override {
    for (auto &e : parts) if (e->isBezier(s)) return true;
    return false;
  }
};

// sample(&p, n [, curve=b]) (§9, α+β): n puntos equiespaciados por longitud de arco
// (t=0 y t=1 incluidos). Devuelve un PATH, así que es álgebra §9 como concat/reverse
// —se dibuja con polyline(sample(…)) o se marca con dot(sample(…))—. El flag `curve`
// interpreta el path como vértices (default) o controles bézier (ver splines.h).
struct PathSample : PathExpr {
  PathExprPtr arg;
  ExprPtr count;
  ExprPtr curve;                     // opcional (nulo = false)
  Path evalPath(Scope &s) const override {
    int n = (int)count->eval(s).numero();
    bool c = curve ? curve->eval(s).numero() != 0.0 : false;
    const Path p = arg->evalPath(s);
    if (!g_plotScale.covers(p)) return path_sample(p, n, c);
    return g_plotScale.toData(path_sample(g_plotScale.toPage(p), n, c));
  }
};

// smooth { pts } (§9.2): Bézier suave que pasa EXACTAMENTE por los puntos
// dados; la geometría, extremos y cierre incluidos, es smooth_to_bezier (splines.cpp).
// (V1: GNBZPATH, que exigía repetir los extremos a mano en los datos.)
// Compartida por las DOS formas de smooth (§9.2): la expresión de path
// (PathSmooth, para componer con concat/fit) y la primitiva de dibujo
// (PrimStmt, `smooth { nodos }`), igual que sine tiene ambas.
static Path smoothPath(const Path &p, bool closed = false) {
  if (p.size() < 2) { evalError("smooth requiere al menos 2 puntos"); return Path(); }
  if (!g_plotScale.covers(p)) return smooth_to_bezier(p, closed);
  return g_plotScale.toData(smooth_to_bezier(g_plotScale.toPage(p), closed));
}

struct PathSmooth : PathExpr {
  std::vector<ExprPtr> coords;                 // pares x y
  PathExprPtr arg;                             // smooth(<PathExpr>): los nodos ya son un path
  ExprPtr closed;                              // opcional (nulo = false)
  Path evalPath(Scope &s) const override {
    const bool c = closed && closed->eval(s).numero() != 0.0;
    return smoothPath(arg ? arg->evalPath(s) : puntosDe(s, coords, "smooth"), c);
  }
  bool isBezier(Scope &) const override { return true; }
};

// path ID = <PathExpr>: evalúa ya y guarda los puntos, como una variable. Hasta el
// 2026-12-22 guardaba la expresión y la evaluaba al dibujar: leía las variables con el
// valor que tuvieran entonces, y `path n = smooth(&n)` era un círculo.
struct PathDeclStmt : Stmt {
  std::string name;
  PathExprPtr expr;
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &) override {
    PathValue v = evalPathValue(*expr, s);
    exigeNoVariable(s, name);
    s.setPath(name, std::move(v));
    anotaDefinida(pos, "&" + name, "el trayecto `" + name + "`");
  }
};

// ID += <PathExpr>: acumulación (§9). Un `for` construye así una curva pieza a pieza
// (envolvente WKB, amplitud por lóbulo…). Decide el TIPO de pieza: un bloque { … } son
// puntos de la figura y se añaden tal cual, sean uno o veinte; una curva (sine, smooth,
// &otra…) se suelda con concat_paths (join C0: se traslada al final de la anterior). Hasta
// el 2026-12-22 lo decidía el NÚMERO de puntos, y escribir un segundo punto en el bloque
// cambiaba el significado del primero. El trayecto tiene que existir: crearlo aquí convertía
// un nombre mal escrito en otro trayecto, sin aviso.
struct PathAppendStmt : Stmt {
  std::string name;
  bool siembra = false;          // `path p += …`, la forma vieja, sí lo creaba
  PathExprPtr expr;
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &) override {
    exigeNoVariable(s, name);
    PathValue acc;
    if (const PathValue *p = s.findPath(name)) acc = *p;
    else if (!siembra)
      evalError(("`" + name + " +=` añade a un trayecto que ya existe; créalo antes: ").c_str(),
                name + " = { }");
    const PathValue add = evalPathValue(*expr, s);
    acc.bezier = acc.bezier || add.bezier;
    if (expr->esBloque()) acc.pts.insert(acc.pts.end(), add.pts.begin(), add.pts.end());
    else                  acc.pts = concat_paths(acc.pts, add.pts);
    s.setPath(name, std::move(acc));
    anotaDefinida(pos, "&" + name, "el trayecto `" + name + "`");
  }
};

struct InvokeStmt : Stmt {
  std::string name;
  std::vector<Arg> pos;
  std::map<std::string, Arg> named;      // incluye at/rotate/scale (aún ignorados)
  void exec(Scope &caller, MetaGrafica &mg, GraphicsItemList &out) override {
    if (logPlotBlocksStruct("invoke")) return;
    auto it = g_structs.find(name);
    if (it == g_structs.end() && g_funcs.count(name)) {
      evalError(("`" + name + "` es una función: da un valor y no dibuja; úsala dentro de una cuenta "
                 "o de unas coordenadas, ").c_str(), "y = " + name + "(…)");
      return;
    }
    if (it == g_structs.end()) { evalError("struct no definida: ", name); return; }
    usaStruct(*it->second);
    StructDef *def = it->second.get();
    // Ámbito de la struct: hijo del GLOBAL (léxico), con los parámetros ligados
    // (bindStructParams: args en el ámbito del llamador, defaults en el local).
    Scope local(caller.root());
    bindStructParams(local, caller, def, pos, named);
    // Modificadores de colocación (§8): at/rotate/scale → marco canónico fijo
    // T·R·S (post-multiplicación: escala/gira en el marco local, luego traslada;
    // el orden de escritura es irrelevante). Se evalúan en el ámbito del llamador.
    // Nombres reservados: no son parámetros de la struct (nunca paths).
    Matrix frame;
    bool hasFrame = false;
    auto ait = named.find("at"), rit = named.find("rotate"), sit = named.find("scale");
    if (ait != named.end() && ait->second.e) {
      Value v = ait->second.e->eval(caller);
      const point p = puntoDe("at", v);
      frame.translate(p.x, p.y);
      hasFrame = true;
    }
    if (rit != named.end() && rit->second.e) { frame.rotate(rit->second.e->eval(caller).numero()); hasFrame = true; }
    if (sit != named.end() && sit->second.e) {
      Value v = sit->second.e->eval(caller);
      if (v.type == Value::LIST && v.items.size() >= 2) frame.scale(v.items[0].numero(), v.items[1].numero());
      else                                              frame.scale(v.numero(), v.numero());
      hasFrame = true;
    }

    // Ventana local (world_window del cuerpo): normaliza las coords del cuerpo a
    // la caja unitaria, igual que fit/place/buildStructure. Va DENTRO del marco
    // de colocación (device = … · frame · N · coord) para que el at/rotate/scale
    // posicione la caja ya centrada/normalizada. Sin esto, la invocación directa
    // ignoraba world_window (el detector de fig2-5 no se centraba ni agrandaba).
    // Ámbito LOCAL (no el del llamador): un world_window que use un parámetro de
    // la struct (p.ej. `world_window 0 w -2 2`) necesita verlo ya ligado.
    Box w = structBox(local, def);
    bool needN = (w.x != 0.0 || w.y != 0.0 || w.dx != 1.0 || w.dy != 1.0);

    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));  // aísla estado (como structure())
    if (hasFrame) {
      auto t = std::make_unique<Transform>();
      t->setOperation(OPMPUSH); t->setMatrix(frame);
      out.push_back(std::move(t));
    }
    if (needN) {
      Matrix N; N.scale(1.0 / w.dx, 1.0 / w.dy); N.translate(-w.x, -w.y);   // ventana→unidad
      auto t = std::make_unique<Transform>();
      t->setOperation(OPMPUSH); t->setMatrix(N);
      out.push_back(std::move(t));
    }
    execStructBody(def, local, mg, out);   // §18: cuenta la profundidad
    popTransforms(countTransforms(def->body), out);   // transforms locales del cuerpo (§11.1)
    if (needN) {
      auto t = std::make_unique<Transform>();
      t->setOperation(OPMPOP);
      out.push_back(std::move(t));
    }
    if (hasFrame) {
      auto t = std::make_unique<Transform>();
      t->setOperation(OPMPOP);
      out.push_back(std::move(t));
    }
    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// Bucle (§6): for var = a to b [step s] { … }. La variable es local al bucle
// (restaura el valor previo al salir: vive en un Scope hijo que se descarta).
// El cuerpo es un BlockStmt → cada iteración apila/restaura el estado gráfico
// y abre su propio ámbito léxico, igual que un bloque { } (§7.1). Inclusivo en
// ambos extremos; step puede ser negativo (§6).
struct ForStmt : Stmt {
  std::string var;
  ExprPtr start, end, step;      // step null = 1
  StmtPtr body;                  // BlockStmt
  void exec(Scope &parent, MetaGrafica &mg, GraphicsItemList &out) override {
    double a = start->eval(parent).numero();
    double b = end->eval(parent).numero();
    double s = step ? step->eval(parent).numero() : 1.0;
    if (s == 0.0) { evalError("step 0 en for (bucle infinito)"); return; }
    exigeNoTrayecto(parent, var);
    Scope loop(&parent);         // aloja la variable del for; se descarta al salir
    const double eps = 1e-9;
    for (double v = a; s > 0 ? v <= b + eps : v >= b - eps; v += s) {
      loop.vars[var] = Value(v);
      body->run(loop, mg, out);
    }
  }
};

// Condicional (§6.1): if cond { … } [else { … }] | [else if …]. Los cuerpos son
// BlockStmt → ámbito léxico + estado gráfico como los bloques { } (§7.1). Su uso
// principal es la condición de paro de structs recursivas (§8.1).
struct IfStmt : Stmt {
  ExprPtr cond;
  StmtPtr thenB;                 // BlockStmt
  StmtPtr elseB;                 // BlockStmt, IfStmt (else if), o null
  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    if (cond->eval(s).numero() != 0.0) thenB->run(s, mg, out);
    else if (elseB)               elseB->run(s, mg, out);
  }
};

// --- Helpers para leer args nombrados (número, punto, escala) ----------------
static double namedNum(Scope &s, const std::map<std::string, ExprPtr> &m, const char *k, double def) {
  auto it = m.find(k);
  return it == m.end() ? def : it->second->eval(s).numero();
}
// Un punto (x, y). Cualquier otra cosa se cambiaba por el default, en silencio: `at=3`.
static point puntoDe(const char *k, const Value &v) {
  if (v.type != Value::LIST || v.items.size() != 2)
    evalError(k, "= tiene que ser un punto (x, y)");
  return point(v.items[0].numero(), v.items[1].numero());
}
static point namedPoint(Scope &s, const std::map<std::string, ExprPtr> &m, const char *k, double dx, double dy) {
  auto it = m.find(k);
  if (it == m.end()) return point(dx, dy);
  return puntoDe(k, it->second->eval(s));
}
static point namedScale(Scope &s, const std::map<std::string, ExprPtr> &m, const char *k) {
  auto it = m.find(k);
  if (it == m.end()) return point(1, 1);
  Value v = it->second->eval(s);
  if (v.type == Value::LIST && v.items.size() >= 2) return point(v.items[0].numero(), v.items[1].numero());
  return point(v.numero(), v.numero());   // scale=s uniforme
}
static std::string namedStr(Scope &s, const std::map<std::string, ExprPtr> &m, const char *k) {
  auto it = m.find(k);
  if (it == m.end()) return "";
  Value v = it->second->eval(s);
  if (v.type != Value::STRING) evalError(k, "= tiene que ser un texto, entre comillas");
  return v.str;
}

// `scale=` de un eje, `xscale=`/`yscale=` de un plot.
static bool escalaLog(Scope &s, const std::map<std::string, ExprPtr> &m, const char *k) {
  auto it = m.find(k);
  return it != m.end() && valorDeLista(k, it->second->eval(s), {"linear", "log"}) == 1;
}

// --- Cámara y planos de la escena (plan_pseudo3d.md §4) ----------------------

// Lee un arg nombrado que vale un vector [x,y,z]; si falta, deja el default.
static void namedVec3(Scope &s, const std::map<std::string, ExprPtr> &m,
                      const char *k, double out[3]) {
  auto it = m.find(k);
  if (it == m.end()) return;
  Value v = it->second->eval(s);
  if (v.type != Value::LIST || v.items.size() < 3)
    evalError("plane3d: tiene que ser una lista de tres, [x,y,z], el argumento ", k);
  for (int i = 0; i < 3; i++) out[i] = v.items[i].numero();
}

// view3d(azimuth=, elevation=) / view3d(type="oblique", angle=, foreshorten=)
// Fija la cámara para lo que sigue. **NO** es isTransform(): no empuja matriz,
// cambia estado de EVALUACIÓN. Su alcance lo acota BlockStmt, que la guarda y
// restaura igual que el ámbito de un translate.
struct View3dStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &) override {
    std::string type = namedStr(s, named, "type");
    if (type == "oblique") {
      g_view3d.oblique = true;
      g_view3d.angle = namedNum(s, named, "angle", 45) * deg2rad;
      g_view3d.fore  = namedNum(s, named, "foreshorten", 0.5);
    } else if (type.empty() || type == "axonometric") {
      g_view3d.oblique = false;
      g_view3d.az = namedNum(s, named, "azimuth", 0) * deg2rad;
      g_view3d.el = namedNum(s, named, "elevation", 0) * deg2rad;
    } else {
      evalError("view3d: type desconocido (axonometric u oblique): ", type);
    }
  }
};

// plane3d(at=[x,y,z], u=[…], v=[…]) — dibujar en un plano del espacio.
// Empuja la matriz que lleva las coordenadas locales del plano a la página, así
// que SÍ es isTransform() y el bloque la desapila como a un rotate. El local
// (0,0) cae en `at`, el (1,0) en `at+u` y el (0,1) en `at+v`: u y v llevan la
// escala. Defaults = el plano del papel.
//
// 📌 Un `circle(r)` bajo esta matriz sale como la elipse EXACTA de la proyección
// de ese círculo del espacio, y por eso esto no toca ni un backend: el motor ya
// representa una elipse por centro + semidiámetros CONJUGADOS
// (Matrix::ellipse_frame), que es justo la forma cerrada de esa proyección.
// Y el `from`/`to` de un `arc` sigue siendo ángulo DEL PLANO, no de la página.
struct Plane3dStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  bool isTransform() const override { return true; }
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &out) override {
    double o[3] = {0, 0, 0}, u[3] = {1, 0, 0}, v[3] = {0, 1, 0};
    namedVec3(s, named, "at", o);
    namedVec3(s, named, "u",  u);
    namedVec3(s, named, "v",  v);
    double Ox, Oy, Ux, Uy, Vx, Vy;
    g_view3d.project(o[0], o[1], o[2], Ox, Oy);
    // u y v son DIRECCIONES: se proyecta el extremo y se le resta el origen. Con
    // las dos proyecciones de hoy (lineales) da lo mismo que proyectarlas
    // sueltas; se hace por diferencia para que siga valiendo si algún día entra
    // una proyección con traslación.
    g_view3d.project(o[0] + u[0], o[1] + u[1], o[2] + u[2], Ux, Uy);
    g_view3d.project(o[0] + v[0], o[1] + v[1], o[2] + v[2], Vx, Vy);
    DataMatrix A = {{Ux - Ox, Vx - Ox, Ox},
                    {Uy - Oy, Vy - Oy, Oy},
                    {0,       0,       1 }};
    Matrix m; m.set(A);
    // La matriz de un plano no es conforme en general → EPS necesita su
    // procedimiento de elipse. Sin esta bandera el .eps sale byte-estable pero
    // revienta al interpretarse (/undefined in ellipse); lo caza `psfail`.
    g_flags.using_ellipse = true;
    auto t = std::make_unique<Transform>();
    t->setOperation(OPMPUSH); t->setMatrix(m);
    out.push_back(std::move(t));
  }
};

// Constructor de matriz para transform= (§17): rotate(a)/scale(a[,b])/translate(a,b)/
// shear(a,b), yuxtapuestos y compuestos en orden de escritura (post-multiplicación).
struct MatrixCtor { int op = OPMID; std::vector<ExprPtr> args; };
static Matrix buildTransform(Scope &s, const std::vector<MatrixCtor> &ctors) {
  Matrix m;   // identidad
  for (const auto &c : ctors) {
    double a0 = !c.args.empty() ? c.args[0]->eval(s).numero() : 0.0;
    double a1 = c.args.size() > 1 ? c.args[1]->eval(s).numero() : a0;   // 1 arg → uniforme
    switch (c.op) {
      case OPMTL: m.translate(a0, a1); break;
      case OPMRT: m.rotate(a0);        break;
      case OPMSC: m.scale(a0, a1);     break;
      case OPMSH: m.shear(a0, a1);     break;
    }
  }
  return m;
}

// Repetición de structs (§17): repeat(Struct, count=N, [scale=], [rotate=], [at=],
// [advance=], [transform=]). Instancia k = marco T(at+k·advance) · A^k · R_fijo · S_fijo,
// con A = transform acumulado (MTRS de V1). scale/rotate fijos = iguales en toda copia
// (MTST). Reutiliza OPMPUSH/OPMPOP como la invocación directa (§8).
struct RepeatStmt : Stmt {
  std::string structName;
  std::map<std::string, ExprPtr> named;   // count, scale, rotate, at, advance
  std::vector<MatrixCtor> xform;          // transform= (vacío = identidad)
  void exec(Scope &caller, MetaGrafica &mg, GraphicsItemList &out) override {
    checkKnownArgs("repeat", named, kRepeatArgs);
    if (logPlotBlocksStruct("repeat")) return;
    auto it = g_structs.find(structName);
    if (it == g_structs.end()) { evalError("struct no definida (repeat): ", structName); return; }
    usaStruct(*it->second);
    StructDef *def = it->second.get();

    int   count = (int)namedNum(caller, named, "count", 1);
    point at    = namedPoint(caller, named, "at", 0, 0);
    point adv   = namedPoint(caller, named, "advance", 0, 0);
    double rot  = namedNum(caller, named, "rotate", 0);
    point scl   = namedScale(caller, named, "scale");
    Matrix A    = buildTransform(caller, xform);        // acumulado por paso

    // Ámbito de la struct con sus parámetros en el valor por defecto (repeat no
    // pasa args propios de la struct; hijo del GLOBAL, léxico como la invocación).
    Scope local(caller.root());
    for (size_t i = 0; i < def->params.size(); i++)
      local.vars[def->params[i]] = def->defaults[i] ? def->defaults[i]->eval(local) : Value(0);

    Matrix Ak;   // A^k, empieza en identidad
    for (int k = 0; k < count; k++) {
      // Orden verificado contra el oráculo (rpstest caso 3): el transform
      // ACUMULADO A^k es el más interno (transforma la geometría cruda primero),
      // luego el marco FIJO R·S (canónico §8), y por fuera la traslación.
      Matrix M;
      M.translate(at.x + k * adv.x, at.y + k * adv.y);   // T (posición + avance)
      M.rotate(rot);                                     // R fijo
      M.scale(scl.x, scl.y);                             // S fijo
      M *= Ak;                                           // A^k innermost → M = T·R·S·A^k
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      { auto t = std::make_unique<Transform>(); t->setOperation(OPMPUSH); t->setMatrix(M); out.push_back(std::move(t)); }
      execStructBody(def, local, mg, out);   // §18: cuenta la profundidad
      { auto t = std::make_unique<Transform>(); t->setOperation(OPMPOP); out.push_back(std::move(t)); }
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
      Ak = Ak * A;
    }
  }
};

// fit (§10.2): ajusta una struct a un rectángulo (NO repite). Mapea la caja de
// coordenadas del struct (su world_window local, o unidad) al rectángulo del
// bloque. stretch=true deforma al rectángulo exacto; default = escala uniforme
// (meet) centrada. El orden de las esquinas refleja (escala con signo, como
// Matrix::to_rectangle). Inline con OPMPUSH/OPMPOP, como repeat/invocación.
struct FitStmt : Stmt {
  std::string structName;
  PathExprPtr pathArg;                    // fit de un path (§9) en vez de struct
  ExprPtr stretchE;                       // stretch= (null = proporcional/meet)
  std::vector<ExprPtr> coords;            // 4 Terms = 2 esquinas del rectángulo
  // fit(Struct(args), …) (§10.2, decisión de plan_struct_params.md): args de la
  // invocación interior, vacíos si se escribió `fit(Struct, …)` sin paréntesis.
  std::vector<Arg> invokePos;
  std::map<std::string, Arg> invokeNamed;

  // Construye la matriz window→rectángulo (misma lógica para struct y path). El
  // orden de las esquinas refleja (escala con signo); stretch deforma, si no meet.
  static Matrix fitMatrix(const Box &w, double x1, double y1, double x2, double y2,
                          bool stretch) {
    double tdx = x2 - x1, tdy = y2 - y1;
    double wdx = (w.dx != 0.0) ? w.dx : 1.0, wdy = (w.dy != 0.0) ? w.dy : 1.0;
    Matrix M;
    if (stretch) {
      M.translate(x1, y1);
      M.scale(tdx / wdx, tdy / wdy);
      M.translate(-w.x, -w.y);
    } else {
      double sx = tdx / wdx, sy = tdy / wdy;
      double s = (std::fabs(sx) < std::fabs(sy)) ? std::fabs(sx) : std::fabs(sy);
      double ssx = (sx < 0 ? -s : s), ssy = (sy < 0 ? -s : s);
      double ox = x1 + (tdx - ssx * wdx) / 2, oy = y1 + (tdy - ssy * wdy) / 2;
      M.translate(ox, oy);
      M.scale(ssx, ssy);
      M.translate(-w.x, -w.y);
    }
    return M;
  }

  void exec(Scope &caller, MetaGrafica &mg, GraphicsItemList &out) override {
    const Path esq = dosPuntos(caller, coords, "fit");
    double x1 = esq[0].x, y1 = esq[0].y, x2 = esq[1].x, y2 = esq[1].y;
    bool stretch = stretchE && stretchE->eval(caller).numero() != 0.0;

    // fit de un path (§9): usa el bbox REAL del path como caja fuente y hornea la
    // matriz en los puntos (Polyline), sin OPMPUSH/OPMPOP (nada que se fugue).
    if (pathArg) {
      Path path = pathArg->evalPath(caller);
      if (path.empty()) return;
      Box w = path_bbox(path);
      Matrix M = fitMatrix(w, x1, y1, x2, y2, stretch);
      auto p = std::make_unique<Polyline>(GI_POLYLINE);
      p->setPath(process_path(M, path));
      out.push_back(std::move(p));
      return;
    }

    if (logPlotBlocksStruct("fit")) return;   // solo la rama struct (fit-de-path arriba ya retornó)
    auto it = g_structs.find(structName);
    if (it == g_structs.end()) { evalError("struct no definida (fit): ", structName); return; }
    usaStruct(*it->second);
    StructDef *def = it->second.get();
    // at=/rotate=/scale= de la invocación interior competirían con la matriz del
    // propio fit (decisión 5 de plan_struct_params.md): error, no se ignoran.
    if (invokeNamed.count("at") || invokeNamed.count("rotate") || invokeNamed.count("scale"))
      { evalError("at=/rotate=/scale= no van dentro de fit(Struct(...)): compiten con la matriz del fit"); return; }
    // Ámbito LOCAL (con params ligados) ANTES de structBox: el world_window del
    // cuerpo puede referirse a un parámetro (p.ej. `world_window 0 w -2 2`).
    Scope local(caller.root());
    bindStructParams(local, caller, def, invokePos, invokeNamed);
    Box w = structBox(local, def);
    Matrix M = fitMatrix(w, x1, y1, x2, y2, stretch);   // window → rectángulo (esquinas firmadas)
    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
    { auto t = std::make_unique<Transform>(); t->setOperation(OPMPUSH); t->setMatrix(M); out.push_back(std::move(t)); }
    execStructBody(def, local, mg, out);   // §18: cuenta la profundidad
    popTransforms(countTransforms(def->body), out);   // transforms locales del cuerpo (§11.1): sin esto se fugan al fit hermano siguiente
    { auto t = std::make_unique<Transform>(); t->setOperation(OPMPOP); out.push_back(std::move(t)); }
    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// Construye un objeto Structure (motor) desde un StructDef, para que place lo
// replique con StructureLine/Arc (mismo código que generó el oráculo V1). El
// cuerpo se ejecuta con params por defecto; si el struct tiene ventana local
// != unidad, se hornea la normalización ventana→unidad como OPMPUSH/OPMPOP.
static int g_structSeq = 0;
static Structure *buildStructure(StructDef *def, MetaGrafica &mg, Scope &caller) {
  Scope local(caller.root());
  for (size_t i = 0; i < def->params.size(); i++)
    local.vars[def->params[i]] = def->defaults[i] ? def->defaults[i]->eval(local) : Value(0);
  GraphicsItemList prlist;
  Box w = structBox(local, def);   // ámbito LOCAL: el world_window del cuerpo puede usar un parámetro
  bool needN = (w.x != 0.0 || w.y != 0.0 || w.dx != 1.0 || w.dy != 1.0);
  if (needN) {
    Matrix N; N.scale(1.0 / w.dx, 1.0 / w.dy); N.translate(-w.x, -w.y);   // ventana→unidad
    auto t = std::make_unique<Transform>(); t->setOperation(OPMPUSH); t->setMatrix(N);
    prlist.push_back(std::move(t));
  }
  execStructBody(def, local, mg, prlist);   // §18: cuenta la profundidad
  popTransforms(countTransforms(def->body), prlist);   // §11.1: cierra los transforms del cuerpo antes de la ventana→unidad
  if (needN) { auto t = std::make_unique<Transform>(); t->setOperation(OPMPOP); prlist.push_back(std::move(t)); }
  auto s = std::make_unique<Structure>();
  std::string nm = "__" + def->name + "_" + std::to_string(g_structSeq++);
  s->setName(nm, mg.structure_map);
  s->setGraphicsItems(std::move(prlist));
  Structure *ptr = s.get();
  mg.structure_map[nm] = std::move(s);
  return ptr;
}

// place (§10.1): repite una struct a lo largo de un locus, orientándola con la
// tangente. Locus inferido: 2 puntos = línea; args de arco (r/from/to) = arco;
// (3+ puntos / &path = path, diferido). Reusa StructureLine/StructureArc del
// motor. count reparte N instancias uniformes sobre el locus (línea/arco).
struct PlaceStmt : Stmt {
  std::string structName;
  std::map<std::string, ExprPtr> named;   // scale, shift, count, gap, both_sides, r, from, to
  std::vector<ExprPtr> coords;
  void exec(Scope &caller, MetaGrafica &mg, GraphicsItemList &out) override {
    checkKnownArgs("place", named, kPlaceArgs);
    if (logPlotBlocksStruct("place")) return;
    auto it = g_structs.find(structName);
    if (it == g_structs.end()) { evalError("struct no definida (place): ", structName); return; }
    usaStruct(*it->second);
    Structure *s = buildStructure(it->second.get(), mg, caller);

    double scale = namedNum(caller, named, "scale", 1.0);
    double shift = namedNum(caller, named, "shift", 1.0);   // default: instancia en el 2º punto (§10.1)
    double gap   = namedNum(caller, named, "gap", 0.0);
    int    count = (int)namedNum(caller, named, "count", 1);
    bool   both  = named.count("both_sides") && named.at("both_sides")->eval(caller).numero() != 0.0;

    Path locus = puntosDe(caller, coords, "place");

    // locus = arco. `r` es el circular de siempre; `rx`/`ry` lo hacen ELÍPTICO
    // (§10.1), como `arc` en §4.5 — el locus de una órbita no tiene por qué ser
    // un círculo. `at=` da los ángulos PARAMÉTRICOS donde va cada instancia, en
    // grados, el mismo parámetro que from/to; con `at` presente el locus NO se
    // dibuja (ya está trazado en otro lado), igual que el locus de path.
    if (named.count("r") || named.count("rx") || named.count("ry")) {
      double rx = namedNum(caller, named, "rx", namedNum(caller, named, "r", 1));
      double ry = namedNum(caller, named, "ry", rx);
      double from = namedNum(caller, named, "from", 0), to = namedNum(caller, named, "to", 360);
      if (locus.size() > 1)
        evalError("place sobre un arco lleva un solo punto, el centro, y recibió ",
                  std::to_string(locus.size()));
      point c = locus.empty() ? point(0, 0) : locus[0];
      auto sr = std::make_unique<StructureArc>();
      sr->setStructure(s); sr->setScale(scale, scale); sr->setRadii(rx, ry);
      sr->setAngles(from, to); sr->setPoint(c); sr->setShift(shift); sr->setBothSides(both);
      auto ait = named.find("at");
      if (ait != named.end()) {
        Value av = ait->second->eval(caller);
        std::vector<double> stops;
        if (av.type == Value::LIST)
          for (const Value &e : av.items) stops.push_back(e.numero());
        else
          stops.push_back(av.numero());
        sr->setStops(stops);
      }
      out.push_back(std::move(sr));
      return;
    }
    // locus = path (3+ puntos): coloca la struct en cada punto, orientada a la
    // tangente local (§10.1). Mismo StructurePath que count=, pero los puntos los
    // da el bloque directamente (no se interpolan). Precede al caso línea/count.
    if (locus.size() >= 3) {
      auto sp = std::make_unique<StructurePath>();
      sp->setStructure(s); sp->setScale(scale); sp->setPath(std::move(locus)); sp->setOrient(true);
      out.push_back(std::move(sp));
      return;
    }

    // locus = línea (2 puntos)
    if (locus.size() < 2)
      evalError("place con un solo punto no sabe hacia dónde orientar: da dos puntos (una línea), "
                "tres o más (un trayecto), o un centro con `r=`; para una copia usa ", structName +
                "(at=(x, y))");
    point p1 = locus[0], p2 = locus[1];

    // count>1: reparte count instancias UNIFORMES a lo largo del segmento (§10.1).
    // Cada instancia se posiciona directo del locus (sin acumular transformación,
    // a diferencia de repeat §17) → más barato. Reusa StructurePath, que coloca la
    // struct en cada punto del path orientándola a la tangente local.
    if (count > 1) {
      Path pth;
      for (int i = 0; i < count; i++) {
        double t = (double)i / (count - 1);              // extremos incluidos
        pth.push_back(point(p1.x + t * (p2.x - p1.x), p1.y + t * (p2.y - p1.y)));
      }
      auto sp = std::make_unique<StructurePath>();
      sp->setStructure(s); sp->setScale(scale); sp->setPath(std::move(pth)); sp->setOrient(true);
      out.push_back(std::move(sp));
      return;
    }

    auto sr = std::make_unique<StructureLine>();          // count≤1: marcador(es) + línea
    sr->setStructure(s); sr->setScale(scale, scale); sr->setPoints(p1, p2);
    sr->setShift(shift); sr->setGap(gap); sr->setBothSides(both);
    out.push_back(std::move(sr));
  }
};

// sine (§4.13): onda senoidal aproximada por bezier a lo largo de la base p1→p2,
// oscilando perpendicular. Puntos de control = los de V1 (bzsinepaths.mg) →
// coincide con el oráculo. Núcleo: phase=0 (jorobas &sinpi con signo alterno) +
// squared (bumps sin², &cos2pi invertido) + phase múltiplo de 90° (cuartos de
// ciclo). half_cycles fraccionario: diferido (plan_sine.md).
// La GEOMETRÍA vive aquí, compartida por la sentencia de dibujo (SineStmt) y la
// forma de expresión de path §9 (PathSine): devuelve el path de CONTROL bezier
// (3k+1 puntos), vacío si los parámetros no dan onda.
static Path sineBezierPath(point p1, point p2, double n, double A,
                           double phase, bool squared) {
  Path path;
  if (n <= 0) return path;
  double dx = p2.x - p1.x, dy = p2.y - p1.y, L = std::sqrt(dx * dx + dy * dy);
  if (L == 0.0) return path;
  double ux = dx / L, uy = dy / L, vx = -uy, vy = ux;   // base y perpendicular (+90°)
  double w = L / n;                                     // ancho de una joroba (unidades de base)
  int ni = (int)(n + 0.5);                              // nº entero de jorobas (fraccionario diferido)
  auto W = [&](double lx, double ly) {                 // local (base, perp) → mundo
    return point(p1.x + lx * ux + ly * vx, p1.y + lx * uy + ly * vy);
  };

  // phase≠0 (no squared): descomposición en CUARTOS de ciclo (§4.13, plan_sine.md).
  // Cada cuarto (90°) es una cúbica derivada de &sinpi2; la fase (múltiplo de 90°)
  // rota el cuarto de arranque. half_cycles=n → 2n cuartos. phase=90 = coseno
  // (arranca en el máximo). fig6-1 (WKB).
  if (phase != 0.0 && !squared) {
    // {C1x,C1y, C2x,C2y, Px,Py, startY} por cuarto (x∈[0,1] del cuarto; y = seno)
    static const double Q[4][7] = {
      {0.417,  0.6667, 0.693,  1.0,    1.0,  1.0,  0.0},   // Q0 sube 0→+1
      {0.307,  1.0,    0.583,  0.6667, 1.0,  0.0,  1.0},   // Q1 baja +1→0
      {0.417, -0.6667, 0.693, -1.0,    1.0, -1.0,  0.0},   // Q2 baja 0→−1
      {0.307, -1.0,    0.583, -0.6667, 1.0,  0.0, -1.0},   // Q3 sube −1→0
    };
    int startQ = (int)std::lround(phase / 90.0) % 4;
    if (startQ < 0) startQ += 4;
    double wq = L / (2.0 * ni);                          // ancho de un cuarto
    path.push_back(W(0.0, Q[startQ][6] * A));            // moveto en la y inicial del 1er cuarto
    for (int i = 0; i < 2 * ni; i++) {
      const double *q = Q[(startQ + i) % 4];
      double base = i * wq;
      path.push_back(W(base + q[0] * wq, q[1] * A));
      path.push_back(W(base + q[2] * wq, q[3] * A));
      path.push_back(W(base + q[4] * wq, q[5] * A));
    }
    return path;
  }

  path.push_back(W(0.0, 0.0));                          // moveto (arranque)
  for (int k = 0; k < ni; k++) {
    double x0 = k * w;
    if (squared) {                                      // bump sin²(πt): &cos2pi invertido (todas +)
      path.push_back(W(x0 + 0.1825 * w, 0)); path.push_back(W(x0 + 0.3175 * w, A)); path.push_back(W(x0 + 0.5 * w, A));
      path.push_back(W(x0 + 0.6825 * w, A)); path.push_back(W(x0 + 0.8175 * w, 0)); path.push_back(W(x0 + 1.0 * w, 0));
    } else {                                            // joroba &sinpi, signo alterno (pico = A)
      double cy = ((k % 2 == 0) ? 1.0 : -1.0) * A * 1.335;
      path.push_back(W(x0 + 0.41 * w, cy)); path.push_back(W(x0 + 0.59 * w, cy)); path.push_back(W(x0 + 1.0 * w, 0));
    }
  }
  return path;
}

// Evaluación común de los argumentos de sine (sentencia y expresión de path):
// half_cycles/amplitude/phase/squared + base de 2 puntos en el bloque.
static Path sinePathFromArgs(Scope &s, const std::map<std::string, ExprPtr> &named,
                             const std::vector<ExprPtr> &coords) {
  double n = namedNum(s, named, "half_cycles", 1);
  double A = namedNum(s, named, "amplitude", 1);
  double phase = namedNum(s, named, "phase", 0);
  bool squared = named.count("squared") && named.at("squared")->eval(s).numero() != 0.0;
  const Path base = dosPuntos(s, coords, "sine");
  if (phase != 0.0 && squared)
    std::fprintf(stderr, "sine: phase!=0 con squared aún no implementado; se dibuja phase=0\n");
  return sineBezierPath(base[0], base[1], n, A, phase, squared);
}

// (`sine` como SENTENCIA §4.13 ya no tiene clase propia: `parseSine` arma un
// PrimStmt de nombre "sine" cuyo pathArg es la onda. Ver ahí el porqué.)

// sine como EXPRESIÓN DE PATH (§9): la misma onda, como datos de control bezier
// para el álgebra (concat/reverse/…). Con phase=90/270 cada llamada es un medio
// ciclo de coseno que cae/sube entre extremos con pendiente cero — la pieza con
// la que se ensamblan funciones de onda con envolvente por tramo (fig16-9).
struct PathSine : PathExpr {
  std::map<std::string, ExprPtr> named;
  std::vector<ExprPtr> coords;
  Path evalPath(Scope &s) const override {
    return sinePathFromArgs(s, named, coords);
  }
  bool isBezier(Scope &) const override { return true; }
};

// Marcador definido por una struct del usuario (§B): ejecuta el cuerpo del struct
// a una lista temporal y recoge los subtrayectos de sus polyline/polygon como
// geometría del marcador (caja del propio struct; ancla = su origen, sin recentrar
// —se ajusta editando las coords del struct). Solo geometría poligonal por ahora;
// arcos/texto/nested vienen después. false si el nombre no es una struct o no
// aporta geometría. (world_window del cuerpo va a localWindow, no muta mg.)
static bool markerShapeFromStruct(Scope &s, MetaGrafica &mg, const std::string &name,
                                  std::vector<Path> &subpaths, bool &fillable) {
  auto it = g_structs.find(name);
  if (it == g_structs.end()) return false;
  usaStruct(*it->second);
  StructDef *def = it->second.get();
  Scope local(s.root());
  for (size_t i = 0; i < def->params.size(); i++)
    local.vars[def->params[i]] = def->defaults[i] ? def->defaults[i]->eval(local) : Value(0);
  GraphicsItemList tmp;
  execStructBody(def, local, mg, tmp);   // §18: cuenta la profundidad
  fillable = false;
  for (auto &gi : tmp) {
    GraphicsItemType t = gi->getType();
    if (t != GI_POLYLINE && t != GI_POLYGON) continue;   // bezier = puntos de control, no on-curve
    subpaths.push_back(static_cast<GraphicsItemWithPath *>(gi.get())->getPath());
    if (t == GI_POLYGON) fillable = true;                 // polygon = relleno; polyline = contorno
  }
  return !subpaths.empty();
}

struct PrimStmt : Stmt {
  std::string name;
  std::vector<ExprPtr> pos;               // args posicionales
  std::map<std::string, ExprPtr> named;   // args nombrados
  std::vector<ExprPtr> coords;            // coordenadas (Term), en pares x y
  std::vector<size_t> breaks;             // índices en coords donde ';' abre subtrayecto
  PathExprPtr pathArg;                    // polyline(<PathExpr>): un path del álgebra §9

  double namedOr(Scope &s, const char *k, double def) const {
    auto it = named.find(k);
    return it == named.end() ? def : it->second->eval(s).numero();
  }
  double posOr(Scope &s, size_t i, double def) const {
    return i < pos.size() ? pos[i]->eval(s).numero() : def;
  }

  // §4.5/§4.9 — radios de circle/ellipse/arc. La magnitud que define la forma va
  // posicional y primero, con el nombre opcional (§4.1): `r` la circular, el par
  // `rx, ry` la elíptica.
  //
  // Un radio ausente es ERROR, no un default. El default silencioso de 1 convertía
  // `arc(rx=4, ry=2)` —la forma que §4.5 documenta desde siempre— en un círculo
  // unitario sin una sola queja: `arc` leía un único posicional y hacía
  // setRadius(r, r), y como PrimStmt no pasa por checkKnownArgs, los `rx=`/`ry=`
  // se descartaban en silencio. Un radio no tiene default sensato; el 1 solo servía
  // para que la figura saliera mal en vez de no salir.
  void resolveRadii(Scope &s, bool circular, double &rx, double &ry) const {
    auto namedNum = [&](const char *k, double &out) {
      auto it = named.find(k);
      if (it == named.end()) return false;
      out = it->second->eval(s).numero();
      return true;
    };
    if (!pos.empty())
      rx = pos[0]->eval(s).numero();
    else if (!namedNum("r", rx) && !namedNum("rx", rx))
      evalError((name + " requiere un radio: " +
                 (circular ? "(r) o (r=…)" : "(r), (rx, ry) o (rx=…, ry=…)")).c_str());
    ry = rx;
    if (circular) return;
    if (pos.size() > 1) ry = pos[1]->eval(s).numero();
    else namedNum("ry", ry);
  }

  // Las esquinas de rectangle. Forma alterna (§4.4): rectangle(w=, h=, at=) —CENTRO +
  // tamaño, en vez de las dos esquinas del bloque. `at` es el centro (como el de
  // circle/dot); omitirlo lo pone en el origen.
  Path rectCorners(Scope &s, const Path &path) const {
    if (!named.count("w") && !named.count("h") && !named.count("at")) return path;
    if (!path.empty())
      evalError("rectangle: da las esquinas O (w,h,at), no ambos (§4.4)");
    if (!named.count("w") && !named.count("h"))
      evalError("rectangle con at= necesita un tamaño: w= y h= (§4.4)");
    double w = named.count("w") ? named.at("w")->eval(s).numero()
                                : named.at("h")->eval(s).numero();   // solo h → cuadrado
    double h = named.count("h") ? named.at("h")->eval(s).numero() : w;
    double cx = 0, cy = 0;
    if (named.count("at")) {
      Value a = named.at("at")->eval(s);
      if (a.type != Value::LIST || a.items.size() < 2)
        evalError("rectangle: at= debe ser un punto (x, y) (§4.4)");
      cx = a.items[0].numero(); cy = a.items[1].numero();
    }
    return Path{point(cx - w / 2.0, cy - h / 2.0), point(cx + w / 2.0, cy + h / 2.0)};
  }

  Path evalPath(Scope &s, size_t from, size_t to) const {
    return puntosDe(s, coords, from, to, name);
  }

  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    // Un atributo que la primitiva no conoce era un no-op MUDO (§7.5): el typo
    // parecía puesto y no hacía nada. Se valida antes de dibujar nada.
    checkPrimArgs(name, named, pos.size());
    // §4: `polygon` RELLENA POR DEFINICIÓN —es justo lo que lo distingue de una
    // polilínea cerrada—, así que `fill="none"` no es una opción sino una
    // contradicción, y hasta el 2026-08-06 se aceptaba EN SILENCIO saliendo del
    // revés: Polyline::draw() reactiva el relleno del polígono (`if
    // (type==GI_POLYGON && !filled) g.setFilled(true)`) sin mirar si ese !filled
    // vino de heredar el ambiente o de un fill="none" deliberado, y como el camino
    // de "none" no deja AT_FCOLOR puesto, la reactivación cae al default: NEGRO.
    // Sin `color=` además salía `stroke="none"`: un manchón negro sólido sin
    // contorno, compilando limpio. Lo destapó una figura de curso ajena al corpus,
    // que dio la vuelta a mano sin saber que la construcción que quería ya existe.
    if (name == "polygon") {
      auto fit = named.find("fill");
      if (fit != named.end()) {
        Value fv = fit->second->eval(s);
        if (fv.type == Value::STRING && fv.str == "none")
          evalError("polygon rellena por definición: `fill=\"none\"` se contradice con "
                    "la primitiva — para un contorno cerrado SIN relleno usa "
                    "polyline(closed=true)");
      }
    }
    // polyline/polygon/bezier admiten subtrayectos disjuntos separados por ';'
    // (§4): un item por subtrayecto, mismo estilo (distinto de compound, §9.4,
    // que combina en un solo relleno par-impar). El resto de primitivas ignora
    // los ';' (no aplican: rectangle=pares, dot=posiciones, circle/arc=centros,
    // polybar=centros superiores).
    std::vector<std::unique_ptr<GraphicsItem>> items;
    // Marcadores en polyline (§4.11): si se piden, guardamos una copia de cada
    // subtrayecto para dispersar Dot(s) sobre el mismo path tras dibujar la ruta.
    // (polygon/bezier: segunda pasada; bezier además tiene puntos de control.)
    bool wantMarkers = (name == "polyline") &&
        (named.count("marker") || named.count("marker_start") ||
         named.count("marker_mid") || named.count("marker_end"));
    std::vector<Path> markerPaths;
    GraphicsItemType poly = GI_POLYLINE;
    bool isPoly = true;
    if      (name == "polyline") poly = GI_POLYLINE;
    else if (name == "polygon")  poly = GI_POLYGON;
    else if (name == "bezier")   poly = GI_BEZIER;   // path = p0 c1 c2 p1 [c1 c2 p2…]; Polyline::draw agrupa de 3 en 3 → curveto
    else if (name == "smooth")   poly = GI_BEZIER;   // §9.2: mismo item que bezier, pero el bloque son NODOS y las tangentes las deriva el compilador
    else if (name == "sine")     poly = GI_BEZIER;   // §4.13: la onda llega ya hecha en pathArg (parseSine); aquí solo es una curva más
    else isPoly = false;
    // `smooth { nodos }` como primitiva de dibujo (§9.2), hermana de `bezier`.
    // La diferencia es de quién calcula las tangentes: en `bezier` el bloque son
    // puntos de CONTROL y el autor las pone (puede hacer picos, tiradores
    // asimétricos — es estrictamente más expresivo); en `smooth` el bloque son
    // NODOS y el compilador emite los controles, garantizando que la curva pase
    // por todos y empalme sin picos. Antes solo existía la forma de expresión de
    // path, así que dibujar exigía `bezier(smooth { … })`, que filtraba el
    // detalle de que smooth produce puntos de control.
    const bool doSmooth = (name == "smooth");

    // polyline/polygon/bezier(<PathExpr>): un path del álgebra §9 (§9) como único
    // subtrayecto. El resultado del álgebra es una secuencia plana de puntos.
    if (pathArg && isPoly) {
      bool closed = named.count("closed") && named.at("closed")->eval(s).numero() != 0.0;
      Path path = pathArg->evalPath(s);
      // `polygon` y `polyline` unen con rectas los controles de una curva generada:
      // sale una cometa (o una quebrada) en vez de la curva. Una vez por sentencia, aunque esté en un lazo.
      if ((name == "polygon" || name == "polyline") && pathArg->isBezier(s)) {
        static std::set<const PrimStmt *> avisados;
        if (avisados.insert(this).second)
          warn((name + " une con rectas los puntos de control de una curva: " +
                (name == "polygon" ? "para rellenar la curva usa bezier(…, fill=…), en "
                                   : "para dibujar la curva usa bezier(…), en ")).c_str(),
               lugar(g_evalPos));
      }
      if (doSmooth) path = smoothPath(path, closed);     // smooth(&p): suaviza los nodos de un path del álgebra §9
      if (!path.empty()) {
        if (wantMarkers) markerPaths.push_back(path);
        auto p = std::make_unique<Polyline>(poly);
        p->setPath(std::move(path));
        p->setClosed(closed);
        items.push_back(std::move(p));
      }
    } else if (isPoly) {
      // §4.1: closed=true cierra cada subtrayecto (closepath) sin repetir el
      // punto inicial. Default false = polilínea abierta. En polygon es redundante
      // (el relleno ya cierra); solo cambia algo si se pide explícitamente.
      bool closed = named.count("closed") && named.at("closed")->eval(s).numero() != 0.0;
      size_t start = 0;
      auto flush = [&](size_t end) {
        Path path = evalPath(s, start, end);
        start = end;
        if (doSmooth && !path.empty()) path = smoothPath(path, closed);  // cada subtrayecto ';' se suaviza por separado
        if (path.empty()) return;
        if (poly == GI_BEZIER && !doSmooth && !pathArg && (path.size() < 4 || path.size() % 3 != 1))
          evalError("bezier necesita 4, 7, 10… puntos de control, y con sus trayectos recibió ",
                    std::to_string(path.size()));
        if (wantMarkers) markerPaths.push_back(path);
        auto p = std::make_unique<Polyline>(poly);
        p->setPath(std::move(path));
        p->setClosed(closed);
        items.push_back(std::move(p));
      };
      for (size_t b : breaks) flush(b);
      flush(coords.size());
    } else {
      // Resto de primitivas: el path es la FUENTE DE PUNTOS, venga de un bloque de
      // coordenadas o de una expresión del álgebra §9 (que es justo eso, una
      // secuencia de puntos). Cada una los interpreta a su manera —centros para
      // circle/dot, esquinas para rectangle, topes de barra para polybar— y esa
      // lectura no depende de cómo se escribieron. Antes esta rama era un error
      // ("un path solo puede dibujarse con polyline/polygon/bezier"), lo que dejaba
      // fuera el caso natural de datos generados: `polybar(&hist, width=w)`.
      Path path = pathArg ? pathArg->evalPath(s) : evalPath(s, 0, coords.size());
      std::unique_ptr<GraphicsItem> item;
      if      (name == "rectangle") {
        auto p = std::make_unique<Rectangle>();
        p->setPath(rectCorners(s, path));
        item = std::move(p);
      }
      else if (name == "dot" || name == "marker") {
        // §4.6: `marker(r, shape=…)` es la primitiva; `dot(r)` es su atajo para el
        // caso común (el disco), y NO lleva shape= — un `dot` que dibuja un cuadrado
        // sería un nombre mentiroso. Misma clase (Dot) para las dos.
        auto p = std::make_unique<Dot>();
        p->setRadius(posOr(s, 0, namedOr(s, "size", 1)));
        // shape= (§4.6): la forma física. Acepta un builtin del catálogo
        // (circle/square/diamond/cross/x/arrow) O EL NOMBRE DE UN STRUCT del usuario,
        // igual que marker_start/mid/end de polyline (§B). No hay forma "disk": el
        // disco es `circle` RELLENO — la forma y el relleno son ejes independientes
        // (§4), y duplicar el catálogo por relleno sería redundante.
        MarkerId mid = MK_CIRCLE;
        bool builtin = true;
        auto mit = named.find("shape");
        if (mit != named.end()) {
          std::string mname = mit->second->eval(s).str;
          builtin = markerIdForName(mname, mid);
          if (builtin) p->setMarker(mid);
          else {
            std::vector<Path> subs; bool fillable = false;
            if (!markerShapeFromStruct(s, mg, mname, subs, fillable))
              evalError("marcador desconocido (ni builtin ni struct): ", mname);
            p->setCustomShape(subs, fillable);
          }
        }
        // Orientación (§B.3): la flecha se orienta a la tangente local por default;
        // el resto queda fijo —incluido un struct, que no se sabe "flecha", igual
        // criterio que polyline. Sobreescribible con marker_orient="auto"|"fixed".
        bool orient = builtin && (mid == MK_ARROW);
        auto oit = named.find("marker_orient");
        if (oit != named.end()) {
          Value ov = oit->second->eval(s);
          if (ov.type == Value::NUMBER) { orient = false; p->setFixedAngle(ov.numero()); }  // ángulo fijo en grados
          else if (ov.str == "auto") orient = true;
          else if (ov.str == "fixed") orient = false;
          else evalError("marker_orient debe ser \"auto\", \"fixed\" o un ángulo en grados: ", ov.str);
        }
        p->setOrient(orient);
        p->setPath(path); item = std::move(p);
      }
      else if (name == "circle") { auto p = std::make_unique<Arc>(); double rx, ry; resolveRadii(s, true, rx, ry); p->setRadius(rx, ry); p->setAngles(0, 360); p->setPath(path); item = std::move(p); }
      else if (name == "ellipse") { auto p = std::make_unique<Arc>(); double rx, ry; resolveRadii(s, false, rx, ry); if (rx != ry) g_flags.using_ellipse = true; p->setRadius(rx, ry); p->setAngles(0, 360); p->setPath(path); item = std::move(p); }
      else if (name == "arc") { auto p = std::make_unique<Arc>(); double rx, ry; resolveRadii(s, false, rx, ry); if (rx != ry) g_flags.using_ellipse = true; p->setRadius(rx, ry); p->setAngles(namedOr(s, "from", 0), namedOr(s, "to", 360)); p->setPath(path); item = std::move(p); }
      else if (name == "polybar") {
        // §4.14: cada coord es el centro superior de una barra; Polybar::draw la
        // expande a un rect() desde la base común 0. `width` va en unidades de la
        // ventana, es miembro aparte (no del path) → un eje log lo deja mal.
        auto p = std::make_unique<Polybar>();
        auto wit = named.find("width");
        if (wit == named.end() && pos.empty())
          evalError("polybar requiere `width` (polybar(w) o polybar(width=w))");
        p->setWidth(posOr(s, 0, namedOr(s, "width", 1)));
        auto dit = named.find("dir");
        if (dit != named.end()) {
          std::string dv = dit->second->eval(s).str;
          if (dv == "horizontal") p->setHorizontal(true);
          else if (dv != "vertical") evalError("dir debe ser \"vertical\" u \"horizontal\": ", dv);
        }
        p->setPath(path); item = std::move(p);
      }
      else if (name == "brace") {
        // Llave extensible (plan_llaves.md). Cada PAR de puntos es un vano, como
        // en `rectangle`; `depth` va en PUNTOS, como `marker_size`, porque es
        // tipografía y no un dato de la figura.
        auto p = std::make_unique<Brace>();
        if (path.size() < 2 || path.size() % 2 != 0)
          evalError("brace toma PARES de puntos (cada par es un vano): el número de coordenadas no es par");
        double depth = posOr(s, 0, namedOr(s, "depth", 6));
        // ⚠️ Una profundidad negativa NO voltea la llave: el costado lo decide el
        // ORDEN de los dos puntos (ver bracePlaced en brace.h). Sin esta guardia,
        // `depth=-6` dibujaría exactamente lo mismo que `depth=6` —la geometría
        // toma su valor absoluto— y quien lo escribiera para voltearla se quedaría
        // mirando una llave que no se mueve, sin una sola pista de por qué.
        if (depth <= 0)
          evalError("brace: `depth` es una profundidad en puntos y debe ser > 0; "
                    "para voltear la llave, invierte los dos puntos del vano");
        p->setDepth(depth);
        double tip = namedOr(s, "tip", 0.5);
        if (tip <= 0 || tip >= 1)
          evalError("brace: `tip` es la posición de la cúspide a lo largo del vano y va en (0,1)");
        p->setTip(tip);
        p->setPath(path); item = std::move(p);
      }
      if (item) items.push_back(std::move(item));
    }
    if (items.empty()) return;

    // Atributos de estilo por-primitiva (§7.5): color/fill/line_width/hatch/dash,
    // acotados a esta primitiva (push/pop de estado alrededor).
    GraphicsItemList attrs;
    emitPrimStyle(named, s, attrs);
    // dot: relleno por defecto = disco (§4.6). `color=` SIN `fill=` = círculo
    // ABIERTO (trazo en color de línea): se apaga el relleno. `dot(r)` a secas =
    // disco negro; `fill=` ya activó el relleno en emitPrimStyle.
    if (name == "dot" || name == "marker") {
      if (named.count("color") && !named.count("fill")) {
        attrs.push_back(std::make_unique<GraphicsState>(GS_NOFILL));
      } else if (!named.count("fill")) {
        auto a = std::make_unique<Attribute>(); a->set(AT_FCOLOR, 0); attrs.push_back(std::move(a));   // negro
        attrs.push_back(std::make_unique<GraphicsState>(GS_FILL));
      }
    }
    if (attrs.empty()) {
      for (auto &it : items) out.push_back(std::move(it));
    } else {
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      for (auto &a : attrs) out.push_back(std::move(a));
      for (auto &it : items) out.push_back(std::move(it));
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    }
    emitMarkers(s, mg, out, markerPaths);   // §4.11: marcadores sobre la ruta (encima)
    // §4.11 en arco: marcador en el extremo, con el punto y la tangente derivados
    // de los parámetros del arco (no del path, que son centros). Solo start/end.
    // arc/ellipse/circle son el mismo Arc por dentro; los tres admiten marcador.
    // (Antes solo `arc`, porque los marcadores nacieron para la flecha curva y
    // sobre una forma cerrada no había dónde ponerlos más que en los extremos
    // —que coinciden—. Con marker_at ya hay dónde.)
    if (name == "arc" || name == "ellipse" || name == "circle") {
      double rx, ry; resolveRadii(s, name == "circle", rx, ry);
      emitArcMarkers(s, mg, out, evalPath(s, 0, coords.size()), rx, ry,
                     namedOr(s, "from", 0), namedOr(s, "to", 360));
    }
  }

  // Marcadores (§4.11) sobre polyline: tras la ruta, dispersa Dot(s) en los
  // vértices de cada subtrayecto según el canal (start/mid/end, o `marker`=todos),
  // con el MISMO path (la tangente se calcula completa). Heredan estado ambiente y
  // relleno negro por default (como dot); su tamaño es FÍSICO (marker_size, def 4).
  void emitMarkers(Scope &s, MetaGrafica &mg, GraphicsItemList &out, const std::vector<Path> &paths) const {
    if (paths.empty()) return;
    // Orientación (§B.3), global + override por extremo (paridad con arc). Modo:
    // 0=default (por forma: arrow→auto, resto→fixed), 1=auto (tangente), 2=fixed
    // (+x), 3=reverse (tangente+180°), 4=ángulo absoluto en grados. marker_orient
    // fija el global; marker_start_orient/marker_end_orient lo sobreescriben por extremo.
    auto parseSpec = [&](const char *key, int &mode, double &angle) {
      auto it = named.find(key);
      if (it == named.end()) { mode = 0; return; }
      Value ov = it->second->eval(s);
      if (ov.type == Value::NUMBER)  { mode = 4; angle = ov.numero(); }
      else if (ov.str == "auto")     mode = 1;
      else if (ov.str == "fixed")    mode = 2;
      else if (ov.str == "reverse")  mode = 3;
      else evalError("marker_orient debe ser \"auto\", \"fixed\", \"reverse\" o un ángulo en grados: ", ov.str);
    };
    int gMode, sMode, eMode; double gAng = 0, sAng = 0, eAng = 0;
    parseSpec("marker_orient", gMode, gAng);
    parseSpec("marker_start_orient", sMode, sAng);
    parseSpec("marker_end_orient", eMode, eAng);
    double msize = namedOr(s, "marker_size", 4);
    // §B: desplazamiento del marcador de extremo SOBRE su segmento (el `shift` de
    // LNST). shift∈[0,1]: 1 (default) = en el vértice; 0 = en el vértice adyacente
    // interior; intermedio = lerp. Solo start/end (mid/all no tienen "segmento").
    bool hasStartShift = named.count("marker_start_shift") != 0;
    bool hasEndShift   = named.count("marker_end_shift") != 0;
    double startShift = namedOr(s, "marker_start_shift", 1.0);
    double endShift   = namedOr(s, "marker_end_shift", 1.0);
    GraphicsItemList mk;
    auto emit = [&](MarkerRange range, const Expr *e, bool useShift, double shift, int omode, double oang) {
      std::string nm = e->eval(s).str;
      MarkerId id;
      bool builtin = markerIdForName(nm, id);
      std::vector<Path> subs; bool fillable = false;
      if (!builtin && !markerShapeFromStruct(s, mg, nm, subs, fillable)) {
        evalError("marcador desconocido (ni builtin ni struct): ", nm); return;
      }
      // Resuelve el modo a orient/reverse/ángulo. Default por forma: arrow→auto,
      // resto (incl. struct, que no se sabe "flecha")→fixed (§B.3).
      bool orient, reverse = false, hasAngle = false; double fixedA = 0;
      switch (omode) {
        case 1:  orient = true;  break;                                 // auto (tangente)
        case 2:  orient = false; break;                                 // fixed (+x)
        case 3:  orient = true; reverse = true; break;                  // reverse (tangente+180°)
        case 4:  orient = false; hasAngle = true; fixedA = oang; break; // ángulo absoluto
        default: orient = builtin && id == MK_ARROW; break;             // por forma
      }
      for (const Path &p : paths) {
        if (useShift && p.size() >= 2) {
          // Marcador desplazado sobre el segmento del extremo: en vez de dispersar
          // en el vértice, un Dot de un punto en lerp(adj, ancla, shift) con el
          // ángulo del segmento (mismo patrón que los marcadores de arco).
          point anchor, adj;
          if (range == MR_LAST) { anchor = p[p.size()-1]; adj = p[p.size()-2]; }
          else                  { anchor = p[0];          adj = p[1]; }
          point P(adj.x + shift*(anchor.x-adj.x), adj.y + shift*(anchor.y-adj.y));
          // Tangente en el sentido de avance (v0→v1 al inicio, v[n-2]→v[n-1] al fin).
          point fwd = (range == MR_LAST) ? point(anchor.x-adj.x, anchor.y-adj.y)
                                         : point(adj.x-anchor.x, adj.y-anchor.y);
          double useAng;
          if (hasAngle)    useAng = fixedA;                                            // absoluto
          else if (orient) { useAng = std::atan2(fwd.y, fwd.x)*180.0/M_PI; if (reverse) useAng += 180.0; }
          else             useAng = reverse ? 180.0 : 0.0;                             // fixed: +x, o -x si reverse
          auto d = std::make_unique<Dot>();
          d->setPath({P});
          if (builtin) d->setMarker(id); else d->setCustomShape(subs, fillable);
          d->setRadius(msize); d->setFixedAngle(useAng);
          mk.push_back(std::move(d));
          continue;
        }
        auto d = std::make_unique<Dot>();
        d->setPath(p);          // copia: comparte la forma del subtrayecto
        if (builtin) d->setMarker(id);
        else         d->setCustomShape(subs, fillable);
        d->setRange(range); d->setOrient(orient); d->setRadius(msize);
        d->setReverse(reverse);
        if (hasAngle) d->setFixedAngle(fixedA);
        mk.push_back(std::move(d));
      }
    };
    bool hasSpecific = named.count("marker_start") || named.count("marker_mid") || named.count("marker_end");
    auto all = named.find("marker");
    if (all != named.end() && !hasSpecific) {
      emit(MR_ALL, all->second.get(), false, 1.0, gMode, gAng);   // atajo: un Dot(MR_ALL) por subtrayecto
    } else {
      const Expr *fallback = (all != named.end()) ? all->second.get() : nullptr;  // `marker` rellena ausentes
      // El modo por extremo cae al override si se dio (mode!=0), si no al global.
      auto chan = [&](const char *key, MarkerRange range, bool useShift, double shift, int cmode, double cang) {
        int m = (cmode != 0) ? cmode : gMode;
        double a = (cmode != 0) ? cang : gAng;
        auto it = named.find(key);
        if (it != named.end())  emit(range, it->second.get(), useShift, shift, m, a);
        else if (fallback)      emit(range, fallback, useShift, shift, m, a);
      };
      chan("marker_start", MR_FIRST, hasStartShift, startShift, sMode, sAng);
      chan("marker_mid",   MR_MID,   false,         1.0,        0,     0);   // mid: solo global
      chan("marker_end",   MR_LAST,  hasEndShift,   endShift,   eMode, eAng);
    }
    wrapMarkers(s, out, mk);
  }

  // Envuelve los Dots de marcador (mk) en su alcance de estado (§B.4). El marcador es
  // parte de la LÍNEA, así que por DEFAULT toma SU color (trazo y relleno): un marcador
  // sobre línea roja sale rojo sin pedir nada. `marker_color` es el OVERRIDE explícito
  // (para un marcador de otro color); `marker_fill` sobreescribe solo el relleno
  // ("none" = abierto). Sutileza de orden: el `color=` por-primitiva (§7.5) se envuelve
  // en push/pop alrededor del TRAZO y ya se hizo pop antes de estos marcadores, así que
  // NO está vigente en el dispositivo — se reusa `named["color"]` aquí explícitamente.
  // Sin `color=` propio, el trazo hereda el color de línea ambiente y el relleno lo
  // SIGUE en draw-time (AT_FCOLOR_FROM_LINE). Compartido por polyline (emitMarkers) y
  // arco (emitArcMarkers).
  void wrapMarkers(Scope &s, GraphicsItemList &out, GraphicsItemList &mk) const {
    if (mk.empty()) return;
    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
    bool haveFill = named.count("marker_fill") != 0;
    const Expr *mc = named.count("marker_color") ? named.at("marker_color").get()
                   : named.count("color")        ? named.at("color").get() : nullptr;
    if (mc) {
      int c = colorFromValue(mc->eval(s));
      auto lc = std::make_unique<Attribute>(); lc->set(AT_LCOLOR, c); out.push_back(std::move(lc));
      auto fc = std::make_unique<Attribute>(); fc->set(AT_FCOLOR, c); out.push_back(std::move(fc));
    } else if (!haveFill) {
      auto fc = std::make_unique<Attribute>(); fc->set(AT_FCOLOR_FROM_LINE, 0); out.push_back(std::move(fc));
    }
    bool open = false;
    if (haveFill) {
      Value fv = named.at("marker_fill")->eval(s);
      if (fv.type == Value::STRING && fv.str == "none") open = true;   // abierto
      else { auto fc = std::make_unique<Attribute>(); fc->set(AT_FCOLOR, colorFromValue(fv)); out.push_back(std::move(fc)); }
    }
    out.push_back(std::make_unique<GraphicsState>(open ? GS_NOFILL : GS_FILL));
    for (auto &it : mk) out.push_back(std::move(it));
    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }

  // §4.11 en `arc`: marcador en el EXTREMO del arco (start/end), orientado a su
  // TANGENTE. A diferencia de polyline —donde el path SON los vértices— el path de
  // un arco son CENTROS; el punto y su tangente se calculan de (centro, rx, ry,
  // a0, a1). Solo start/end tienen sentido (un arco no tiene vértices interiores);
  // `marker` a secas = ambos extremos. `marker_orient` ajusta el sentido: ausente/
  // "auto" = tangente del barrido; "reverse" = tangente + 180° (flecha al revés);
  // "fixed" = +x; un número = ángulo absoluto en grados.
  void emitArcMarkers(Scope &s, MetaGrafica &mg, GraphicsItemList &out,
                      const Path &centers, double rx, double ry, double a0, double a1) const {
    // §4.5 — `marker=` significa "en ambos extremos" SOLO mientras no se diga dónde.
    // Con `marker_at` presente pasa a ser únicamente la FORMA, y los extremos hay
    // que pedirlos aparte con marker_start/marker_end: si no, pedir una flecha a
    // media órbita te daría además dos en las puntas sin haberlas pedido.
    const bool hasAt = named.count("marker_at") != 0;
    const Expr *start = named.count("marker_start") ? named.at("marker_start").get()
                      : (!hasAt && named.count("marker")) ? named.at("marker").get() : nullptr;
    const Expr *end   = named.count("marker_end")   ? named.at("marker_end").get()
                      : (!hasAt && named.count("marker")) ? named.at("marker").get() : nullptr;
    if (!start && !end && !hasAt) return;
    double msize = namedOr(s, "marker_size", 4);
    double dir = (a1 >= a0) ? 1.0 : -1.0;             // sentido del barrido
    // Override de orientación (§B.3): "auto"=tangente, "reverse"=+180°, "fixed"=+x,
    // número=absoluto. Modos: 0=tangente, 1=reverse, 2=fixed, 3=absoluto. `marker_orient`
    // fija el global; `marker_start_orient`/`marker_end_orient` lo sobreescriben por
    // extremo (para invertir SOLO uno — la flecha curva bidireccional).
    auto parseOrient = [&](const char *key, int gMode, double gAbs, int &mode, double &abs) {
      auto it = named.find(key);
      if (it == named.end()) { mode = gMode; abs = gAbs; return; }
      Value ov = it->second->eval(s);
      mode = 0; abs = 0;
      if (ov.type == Value::NUMBER)  { mode = 3; abs = ov.numero(); }
      else if (ov.str == "auto")     mode = 0;
      else if (ov.str == "reverse")  mode = 1;
      else if (ov.str == "fixed")    mode = 2;
      else evalError("marker_orient debe ser \"auto\", \"reverse\", \"fixed\" o un ángulo en grados: ", ov.str);
    };
    int gMode, eMode, sMode; double gAbs, eAbs, sAbs;
    parseOrient("marker_orient", 0, 0, gMode, gAbs);          // global (default tangente)
    parseOrient("marker_start_orient", gMode, gAbs, sMode, sAbs);
    parseOrient("marker_end_orient",   gMode, gAbs, eMode, eAbs);
    GraphicsItemList mk;
    auto add = [&](const Expr *e, double angDeg, int mode, double abs) {
      std::string nm = e->eval(s).str;
      MarkerId id; bool builtin = markerIdForName(nm, id);
      std::vector<Path> subs; bool fillable = false;
      if (!builtin && !markerShapeFromStruct(s, mg, nm, subs, fillable)) {
        evalError("marcador desconocido (ni builtin ni struct): ", nm); return;
      }
      double th = angDeg * M_PI / 180.0;
      // Tangente = sentido · d/dθ (rx cosθ, ry sinθ) = sentido · (-rx sinθ, ry cosθ).
      double tang = std::atan2(dir * ry * std::cos(th), dir * (-rx) * std::sin(th)) * 180.0 / M_PI;
      double useAng = tang;
      if      (mode == 1) useAng = tang + 180.0;   // reverse
      else if (mode == 2) useAng = 0.0;            // fixed (+x)
      else if (mode == 3) useAng = abs;            // absoluto
      for (const point &c : centers) {
        auto d = std::make_unique<Dot>();
        d->setPath({ point(c.x + rx * std::cos(th), c.y + ry * std::sin(th)) });
        if (builtin) d->setMarker(id); else d->setCustomShape(subs, fillable);
        d->setRadius(msize); d->setFixedAngle(useAng);
        mk.push_back(std::move(d));
      }
    };
    // §4.5 — marcadores en posiciones PARAMÉTRICAS del arco, no solo en los
    // extremos. La maquinaria no cambia: `add` ya sabe estampar en un ángulo
    // cualquiera con la tangente correcta; hasta ahora solo se le pasaban from/to.
    //
    // Los ángulos van en GRADOS, el mismo espacio de parámetros que `from`/`to` de
    // esta misma primitiva. NO son t∈[0,1] como en point_at/sample: ese t recorre
    // por LONGITUD DE ARCO, y tener dos parametrizaciones en un solo comando se
    // presta a confusión. ⚠️ En una elipse los ángulos paramétricos no quedan
    // equiespaciados sobre la curva; repartir marcadores parejos pide un
    // `marker_count` por longitud de arco, que espera una figura que lo pida.
    if (hasAt) {
      auto mit = named.find("marker");
      if (mit == named.end())
        evalError("marker_at necesita `marker=` (la forma que se estampa)");
      Value av = named.at("marker_at")->eval(s);
      if (av.type == Value::LIST)
        for (const Value &e : av.items) add(mit->second.get(), e.numero(), gMode, gAbs);
      else
        add(mit->second.get(), av.numero(), gMode, gAbs);
    }
    if (start) add(start, a0, sMode, sAbs);
    if (end)   add(end, a1, eMode, eAbs);
    wrapMarkers(s, out, mk);
  }
};

// Texto (§4.8): text("s") { p1 p2 … } estampa la cadena en cada coordenada.
// El contenido pasa por parse_text (mismo markup que V1); una llamada por punto
// porque el GraphicsItem resultante es no-copiable (siembra múltiple, §4).
static void formatLabel(char *out, size_t n, const char *fmt, double v);
static std::string conMenos(const char *num);

struct TextStmt : Stmt {
  ExprPtr content;
  std::map<std::string, ExprPtr> named;   // §7.5: estilo por-primitiva (font_size/size, font, align, valign, color)
  std::vector<ExprPtr> coords;            // coordenadas (Term), en pares x y

  // Atributos que text() reconoce. Lista PROPIA y no la de las primitivas
  // (primArgs): los ejes no se solapan —`align`/`valign`/`font` no tienen
  // sentido en un polyline, ni `hatch`/`closed`/`marker_*` en un text— y
  // compartirla dejaría pasar sinsentidos en las dos direcciones.
  static bool isKnownAttr(const std::string &k) {
    return k == "font_size" || k == "size" || k == "color" ||
           k == "align" || k == "valign" || k == "font" ||
           k == "side" || k == "side_gap";
  }

  // side= (§4.8): de qué lado del punto va el rótulo. Es align+valign más una separación
  // en pt, porque la letra también mide pt: en unidades de la figura cambiaría con la escala.
  void emitSide(Scope &s, GraphicsItemList &attrs) const {
    auto it = named.find("side");
    if (it == named.end()) {
      if (named.count("side_gap"))
        evalError("text: side_gap= separa el rótulo de su punto y necesita ", "side=");
      return;
    }
    for (const char *k : {"align", "valign"})
      if (named.count(k))
        evalError("text: side= ya decide la alineación; quita ", std::string(k) + "=");
    const int i = valorDeLista("side", it->second->eval(s),
                               {"top", "bottom", "left", "right", "top-left", "top-right",
                                "bottom-left", "bottom-right"});
    static const int kx[] = {0, 0, -1, 1, -1, 1, -1, 1}, ky[] = {1, -1, 0, 0, 1, 1, -1, -1};
    const double gap = namedNum(s, named, "side_gap", 3.0);
    emitStyleAttr("align", Value(std::string(kx[i] < 0 ? "right" : kx[i] > 0 ? "left" : "center")), attrs);
    emitStyleAttr("valign", Value(std::string(ky[i] < 0 ? "top" : ky[i] > 0 ? "bottom" : "middle")), attrs);
    auto dx = std::make_unique<Attribute>(); dx->setF(AT_TOFFSETX, kx[i] * gap); attrs.push_back(std::move(dx));
    auto dy = std::make_unique<Attribute>(); dy->setF(AT_TOFFSETY, ky[i] * gap); attrs.push_back(std::move(dy));
  }

  void exec(Scope &s, MetaGrafica &, GraphicsItemList &out) override {
    // Mismo silencio que tenían las primitivas: `text("h", tamano=20)` o un
    // `colour=` compilaban sin hacer nada y sin avisar. (Una cara de fuente
    // inválida —`font="Helvetika"`— ya avisaba con warn y cae a Times, que es el
    // criterio no-fatal que ya usaban los colores desconocidos.)
    for (const auto &kv : named)
      if (!isKnownAttr(kv.first))
        evalError("atributo desconocido en text(): ",
                  "`" + kv.first + "=` no existe (¿mal escrito?)");
    Value c = content->eval(s);
    std::string str;
    if (c.type == Value::STRING) str = c.str;
    else { char buf[64]; formatLabel(buf, sizeof buf, "%g", c.numero()); str = conMenos(buf); }

    // Estilo por-primitiva (§7.5), acotado a este text() con push/pop de estado
    // (como PrimStmt); sin esto los parámetros nombrados se parsean pero se
    // ignoran. En el contexto de text(), `size` es alias de `font_size`. `color`
    // tiñe el texto (color de trazo, que es con el que `show` pinta).
    GraphicsItemList attrs;
    for (const char *k : {"font_size", "size", "color", "align", "valign"}) {
      auto it = named.find(k);
      if (it != named.end())
        emitStyleAttr(std::string(k) == "size" ? "font_size" : k, it->second->eval(s), attrs);
    }
    emitSide(s, attrs);
    bool scoped = !attrs.empty();
    if (scoped) {
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      for (auto &a : attrs) out.push_back(std::move(a));
    }
    // `font=` (cara de fuente, §14.3): no va por el estado del Display sino como
    // cara INICIAL de parse_text (queda horneada en el Text; Text::draw la resuelve).
    // El markup interno del string ($…$, /i…) sigue pudiendo cambiarla desde ahí.
    //
    // Sin `font=` la cara es FN_NOFACE = "hereda la ambiente", igual que los rótulos
    // de axis/numbers/legend. Antes se horneaba FN_DEFAULT, y eso hacía que `text()`
    // fuera la ÚNICA primitiva de texto que ignoraba la cara ambiente: `font "italic"`
    // como sentencia surtía efecto en un rótulo de eje y NO en un `text()`, sin avisar
    // —dos maneras de escribir lo mismo con resultados distintos, y una muda—.
    // Coincidía por casualidad en el caso corriente porque FN_DEFAULT == FN_SERIF ==
    // FN_TIMES_ROMAN == 0, que es justo la cara que hereda una figura sin `font`.
    FontFace tface = FN_NOFACE;
    auto fit = named.find("font");
    if (fit != named.end()) tface = caraDe("font", fit->second->eval(s));
    const Path pts = puntosDe(s, coords, "text");
    for (size_t i = 0; i < pts.size(); i++) {
      point p = pts[i];
      auto gs = std::make_unique<GraphicsState>();
      gs->setPosition(p);                                  // GS_PLUMEPOSITION
      out.push_back(std::move(gs));
      out.push_back(parse_text(str, tface, g_flags.using_reencode, g_flags.using_fontcmmi));
    }
    if (scoped)
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// numbers (§13.2): serie de etiquetas numéricas. El valor arranca en `from` y
// crece `by` por paso; `count` etiquetas con `decimals` decimales, envueltas por
// `prefix`/`suffix` (cadenas literales). La POSICIÓN arranca en `at` y avanza
// `advance` por paso (§13; forma compacta at/advance, sin pluma). Las etiquetas
// heredan el estado de texto vigente, como text(). V1: GNNUM i0 inc n decimals.
// Formatea un número para un rótulo y MATA el "-0" (y "-0.00"). Un cero con signo
// no es correcto en ningún eje, y sale en cuanto el paso es fraccionario: con
// `yaxis(step=0.5)` los rótulos eran «-1 -1 -0 0 1 1». Lo destapó una prueba en
// frío de la referencia (2026-07-23) — es lo primero que escribe quien quiere
// marcas cada medio.
static void formatLabel(char *out, size_t n, const char *fmt, double v) {
  std::snprintf(out, n, fmt, v);
  if (out[0] != '-') return;
  for (const char *p = out + 1; *p; ++p)
    if (*p != '0' && *p != '.') return;          // hay un dígito significativo
  std::memmove(out, out + 1, std::strlen(out));  // era -0, -0.0, -0.00…
}

// Un número que FORMATEA `mg` lleva signo MENOS (U+2212), no guion (2026-11-24). El
// generador sabe que es un número; el texto del usuario no se toca (su `-` es guion,
// y `$-5$` da el menos de LM Math). parse_text lo lleva a la ranura de `minus`.
// Solo el signo inicial: un "1e-05" de `%g` es un exponente, pero lo escribe snprintf
// y no aparece en rótulos de eje (que van con `%.Nf`).
static std::string conMenos(const char *num) {
  if (num[0] != '-') return num;
  return std::string("\xE2\x88\x92") + (num + 1);
}

// Decimales por default de un eje: los que hacen falta para que el PASO se
// distinga. Con step=0.5 y el default viejo (0), dos marcas vecinas se rotulaban
// IGUAL —«-1 -1 -0 0 1 1»: seis marcas, tres parejas repetidas—. Solo se aplica
// cuando el documento no dijo `decimals=`; un `decimals=` explícito manda siempre.
static int decimalsForStep(double step) {
  double a = std::fabs(step);
  if (!(a > 0)) return 0;
  double p = 1.0;
  for (int d = 0; d <= 6; ++d, p *= 10.0) {
    double escalado = a * p;
    if (std::fabs(escalado - (double)std::llround(escalado)) < 1e-9 * (escalado > 1 ? escalado : 1))
      return d;
  }
  return 6;
}

struct NumbersStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &out) override {
    checkKnownArgs("numbers", named, kNumbersArgs);
    double from = namedNum(s, named, "from", 0);
    double by   = namedNum(s, named, "by", 1);
    int    count = (int)namedNum(s, named, "count", 0);
    int    dec  = (int)namedNum(s, named, "decimals", 0);
    std::string prefix = namedStr(s, named, "prefix");
    std::string suffix = namedStr(s, named, "suffix");
    point at  = namedPoint(s, named, "at", 0, 0);
    point adv = namedPoint(s, named, "advance", 0, 0);
    char fmt[8];
    std::snprintf(fmt, sizeof fmt, "%%.%df", dec < 0 ? 0 : dec);
    for (int i = 0; i < count; i++) {
      char num[64];
      formatLabel(num, sizeof num, fmt, from + i * by);
      std::string label = prefix + conMenos(num) + suffix;
      auto gs = std::make_unique<GraphicsState>();
      gs->setPosition(point(at.x + i * adv.x, at.y + i * adv.y));
      out.push_back(std::move(gs));
      out.push_back(parse_text(label, FN_NOFACE, g_flags.using_reencode, g_flags.using_fontcmmi));  // hereda font ambiente
    }
  }
};

// ticks (§13.1): genera `count` marcas; cada una es un segmento mark=(dx,dy)
// dibujado en la posición de pluma, que avanza `advance` por paso (forma
// compacta at/advance, sin pluma). V1: TICKS n dx dy. Motor: Polyline(GI_TICKS)
// con path = [mark, pos0, pos1, …]; Polyline::draw traza pos→pos+mark por marca.
struct TicksStmt : Stmt {
  std::vector<ExprPtr> pos;                // count posicional (§13.1)
  std::map<std::string, ExprPtr> named;
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &out) override {
    checkKnownArgs("ticks", named, kTicksArgs);
    int count = pos.empty() ? (int)namedNum(s, named, "count", 0) : (int)pos[0]->eval(s).numero();
    point mark = namedPoint(s, named, "mark", 0, 0);
    point at   = namedPoint(s, named, "at", 0, 0);
    point adv  = namedPoint(s, named, "advance", 0, 0);
    if (count <= 0) return;
    Path p;
    p.push_back(mark);                                // path[0] = vector de marca
    for (int i = 0; i < count; i++)
      p.push_back(point(at.x + i * adv.x, at.y + i * adv.y));
    auto pl = std::make_unique<Polyline>(GI_TICKS);
    pl->setPath(p);
    out.push_back(std::move(pl));
  }
};

// grid (§13.6): retícula sobre el rectángulo dado por el bloque (esquina
// inf-izq, esquina sup-der), con líneas verticales cada xstep y horizontales
// cada ystep (inclusivo en ambos extremos, incluye la línea del cero). El
// estilo (color/line_width) queda acotado a la retícula (push/pop). Cada haz
// es un Polyline(GI_TICKS) cuyo mark barre todo el alto/ancho del rectángulo
// (V1: TICKS con dx/dy = tamaño del campo).
struct GridStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  std::vector<ExprPtr> coords;              // 2 puntos: (x0 y0) (x1 y1)
  void exec(Scope &s, MetaGrafica &, GraphicsItemList &out) override {
    checkKnownArgs("grid", named, kGridArgs);
    const Path esq = dosPuntos(s, coords, "grid");
    double x0 = esq[0].x, y0 = esq[0].y, x1 = esq[1].x, y1 = esq[1].y;
    double xstep = namedNum(s, named, "xstep", 0);
    double ystep = namedNum(s, named, "ystep", 0);
    GraphicsItemList attrs;
    for (const char *k : {"color", "line_width"}) {
      auto it = named.find(k);
      if (it != named.end()) emitStyleAttr(k, it->second->eval(s), attrs);
    }
    bool wrap = !attrs.empty();
    if (wrap) {
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      for (auto &a : attrs) out.push_back(std::move(a));
    }
    const double eps = 1e-9;
    if (xstep > 0) {                        // verticales: mark = alto del campo
      Path p; p.push_back(point(0, y1 - y0));
      for (double x = x0; x <= x1 + eps; x += xstep) p.push_back(point(x, y0));
      auto pl = std::make_unique<Polyline>(GI_TICKS); pl->setPath(p); out.push_back(std::move(pl));
    }
    if (ystep > 0) {                        // horizontales: mark = ancho del campo
      Path p; p.push_back(point(x1 - x0, 0));
      for (double y = y0; y <= y1 + eps; y += ystep) p.push_back(point(x0, y));
      auto pl = std::make_unique<Polyline>(GI_TICKS); pl->setPath(p); out.push_back(std::move(pl));
    }
    if (wrap) out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// axis (§13.5): eje declarativo = línea + marcas + etiquetas + título. El bloque
// da los dos extremos físicos { p1 p2 }; los argumentos, el rango numérico y la
// decoración. pos(v) = p1 + (v-from)/(to-from)·(p2-p1). La orientación de marcas
// y etiquetas se deriva de la tangente de la línea; el LADO "out" por heurística:
// eje ~horizontal → abajo, ~vertical → izquierda (cubre X/Y). tick_size y
// label_gap son FÍSICOS (pt), inmunes a la ventana/stretch (como line_width,
// §3.2): se convierten a unidades de usuario con la escala device de mg.
// ticks: "out"|"in"|"both"|"none"|"grid" (grid barre el campo, §13.6-como-eje).
// Título vertical SIN rotar aún (2º corte). title_font (roman/italic) pendiente
// del estado font §7.3; title_size sí se aplica (AT_THEIGHT). V1: TICKS+GNNUM+PL.
//
// scale="log" (§13.5 "Propuesta para estudiar", plan_plot.md Fase 1): from/to
// siguen siendo VALORES de datos (p.ej. 1e-15/1e5), no exponentes — mismo
// contrato que el eje lineal. Las marcas MAYORES caen en cada década (o cada
// `step` décadas, step entero); las etiquetas son "10^n" vía markup matemático
// (§14), n=0 → "1" (estilo del libro). `minor=true` añade marcas 2·10ⁿ..9·10ⁿ
// sin rótulo. `strip_zero=true` (solo eje lineal) pule "0.30"→".30".

// Renombre a la nomenclatura de §13.0 (2026-07-16). Los nombres viejos FALLAN en
// compilación apuntando al nuevo, para que nadie los use por inercia ni queden
// aceptándose en silencio dos vocabularios.
//
// ⚠️ No se puede hacer lo mismo con `label_font`/`label_size`/`label_gap`: son válidos
// ANTES y DESPUÉS con DISTINTO significado (antes = rótulos de marca; ahora = nombre del
// eje). Un `label_gap=2` viejo no es un error, es un cambio de sentido silencioso — el
// parser no puede verlo. Ahí la red golden es la única guardia (§13.0, "trampa del
// renombre"): el renombre es puro, así que cualquier golden que se mueva delata un sitio
// mal portado.
static void checkRenamedAxisArgs(const std::map<std::string, ExprPtr> &named) {
  static const struct { const char *from, *to; } moved[] = {
    { "title",         "label"             },   // era el NOMBRE DEL EJE, no el encabezado
    { "title_font",    "label_font"        },
    { "title_size",    "label_size"        },
    { "title_gap",     "label_gap"         },
    { "labels",        "tick_labels"       },
    { "label_align",   "tick_label_align"  },
    { "label_valign",  "tick_label_valign" },
  };
  for (const auto &m : moved)
    if (named.count(m.from))
      evalError((std::string("axis: `") + m.from + "=` se renombró a `" + m.to +
                 "=` (§13.0 de la spec)").c_str());
}

struct AxisStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  std::vector<ExprPtr> coords;              // 2 puntos: p1 p2
  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    // ORDEN IMPORTANTE: el de renombrados va PRIMERO. Los nombres viejos
    // (`title=`, `labels=`…) tampoco están en kAxisArgs, así que si la compuerta
    // genérica corre antes, se traga el mensaje que dice a qué se renombraron —
    // que es justo el que hace barata la migración. Lo cazó test/errors.
    checkRenamedAxisArgs(named);
    checkKnownArgs("axis", named, kAxisArgs);
    const Path ext = dosPuntos(s, coords, "axis");
    point p1 = ext[0], p2 = ext[1];
    double from = namedNum(s, named, "from", 0), to = namedNum(s, named, "to", 1);
    double step = namedNum(s, named, "step", 1);
    double startv = named.count("start") ? namedNum(s, named, "start", from) : from;
    std::string tdir = "out";
    if (named.count("ticks")) {
      Value tv = named.at("ticks")->eval(s);
      valorDeLista("ticks", tv, {"out", "in", "both", "none", "grid"});
      tdir = tv.str;
    }
    bool tickLabels = named.count("tick_labels") ? namedNum(s, named, "tick_labels", 1) != 0.0 : true;
    int decimals = named.count("decimals")
                 ? (int)namedNum(s, named, "decimals", 0)
                 : decimalsForStep(namedNum(s, named, "step", 1));
    // label = NOMBRE DEL EJE (§13.0; el `xlabel`/`ylabel` de matplotlib). NO es el
    // encabezado del plot: ese nombre (`title`) queda reservado para `plot`.
    std::string axisLabel = namedStr(s, named, "label");
    double labelSize = namedNum(s, named, "label_size", 0);
    double tickSize = namedNum(s, named, "tick_size", 3.0);   // pt
    // tick_label_gap: distancia FÍSICA (pt) del eje al BORDE cercano del rótulo de marca
    // (arriba para el eje X, derecha para el Y), tras la auto-alineación (Fase 1.5).
    // Default 4: libra las marcas de 3 pt de `ticks="out"` con ~1 pt de margen sin quedar lejos.
    double tickLabelGap = namedNum(s, named, "tick_label_gap", 4.0);   // pt

    // extend=: alarga SOLO la línea del eje más allá de sus extremos, en unidades
    // del eje (las mismas del bloque {p1 p2}), sin mover marcas/etiquetas. Escalar
    // = ambos extremos por igual; lista [lo hi] = lo antes de p1, hi después de p2.
    // Reproduce el "sobrante estilo libro" (eje que rebasa la primera/última marca,
    // p.ej. fig6-4: la vertical baja hasta el eje x). Default 0 → cero churn.
    double extLo = 0, extHi = 0;
    { auto it = named.find("extend");
      if (it != named.end()) {
        Value ev = it->second->eval(s);
        if (ev.type == Value::LIST && ev.items.size() >= 2) { extLo = ev.items[0].numero(); extHi = ev.items[1].numero(); }
        else extLo = extHi = ev.numero();
      } }

    // scale="log": from/to en valores (no exponentes); step = décadas enteras
    // entre marcas mayores (default 1). minor/strip_zero: ver comentario arriba.
    bool isLog = escalaLog(s, named, "scale");
    bool minorTicks = named.count("minor") ? namedNum(s, named, "minor", 0) != 0.0 : false;
    bool stripZero = named.count("strip_zero") ? namedNum(s, named, "strip_zero", 0) != 0.0 : false;
    int stepDec = 1;
    if (isLog) {
      if (from <= 0 || to <= 0) {
        evalError("axis(scale=\"log\") requiere from/to positivos"); return;
      }
      double r = std::round(step);
      if (std::fabs(step - r) > 1e-9 || r <= 0) {
        evalError("axis(scale=\"log\"): step debe ser un entero positivo (décadas)"); return;
      }
      stepDec = (int)r;
    }

    double dx = p2.x - p1.x, dy = p2.y - p1.y, L = std::sqrt(dx * dx + dy * dy);
    if (L <= 0 || step == 0) return;
    double ux = dx / L, uy = dy / L;
    bool horiz = std::fabs(ux) >= std::fabs(uy);
    double px = uy, py = -ux;                 // una perpendicular; ajusta el lado "out"
    if (horiz) { if (py > 0) { px = -px; py = -py; } }   // abajo (y<0)
    else       { if (px > 0) { px = -px; py = -py; } }   // izquierda (x<0)

    // Escala física: cm por unidad de usuario en cada eje (meet o stretch).
    double dcx, dcy; mg.getDimension(dcx, dcy);
    double wx, wy, wdx, wdy; mg.getWindow(wx, wy, wdx, wdy);
    double scx = dcx / wdx, scy = dcy / wdy;
    if (!mg.getStretch()) { double m = scx < scy ? scx : scy; scx = scy = m; }
    const double PT_PER_CM = 72.0 / 2.54;
    auto physOut = [&](double pt) {           // offset físico (pt) en dirección out → usuario
      double cm = pt / PT_PER_CM;
      return point(px * (cm / scx), py * (cm / scy));
    };
    auto posOf = [&](double v) {
      double t;
      if (isLog) {
        double lf = std::log10(from), lt = std::log10(to);
        t = (lt == lf) ? 0 : (std::log10(v) - lf) / (lt - lf);
      } else {
        t = (to == from) ? 0 : (v - from) / (to - from);
      }
      return point(p1.x + t * dx, p1.y + t * dy);
    };
    const double eps = 1e-9;

    // Valores de las marcas MAYORES, precomputados UNA vez y reusados por
    // marcas/etiquetas/grid (mismo cómputo que antes en el caso lineal ⇒ cero
    // churn: los `v` resultantes son bit-idénticos a los tres loops previos).
    std::vector<double> majors;
    if (isLog) {
      double lTo = std::log10(to), lStart = std::log10(startv);
      bool asc = to >= from;
      int n = asc ? (int)std::ceil(lStart - eps) : (int)std::floor(lStart + eps);
      int dn = asc ? stepDec : -stepDec;
      for (; asc ? (n <= lTo + eps) : (n >= lTo - eps); n += dn)
        majors.push_back(std::pow(10.0, n));
      if (majors.empty())
        warn("axis(scale=\"log\"): el rango no contiene ninguna década completa, sin marcas mayores");
    } else {
      for (double v = startv; v <= to + eps; v += step) majors.push_back(v);
    }

    // Estilo por-eje (line_width/color): acotado con push/pop alrededor de TODO el
    // eje (línea + marcas + etiquetas + título), como GridStmt. Desacopla el ancho
    // del eje del line_width del contenido — necesario dentro de plot, donde los
    // ejes se dibujan FUERA del envoltorio de contenido (plan_plot.md Fase 4). Sin
    // estos args, estado ambiente como antes → cero churn en ejes sueltos.
    GraphicsItemList styleAttrs;
    for (const char *k : {"color", "line_width", "dash"}) {
      auto it = named.find(k);
      if (it != named.end()) emitStyleAttr(k, it->second->eval(s), styleAttrs);
    }
    bool styleWrap = !styleAttrs.empty();
    if (styleWrap) {
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      for (auto &a : styleAttrs) out.push_back(std::move(a));
    }

    // 1. línea del eje (con el sobrante opcional extend=, a lo largo de la tangente)
    { point a1(p1.x - extLo * ux, p1.y - extLo * uy);
      point a2(p2.x + extHi * ux, p2.y + extHi * uy);
      auto pl = std::make_unique<Polyline>(GI_POLYLINE); Path pp;
      pp.push_back(a1); pp.push_back(a2); pl->setPath(pp); out.push_back(std::move(pl)); }

    // 2. marcas
    if (tdir == "grid") {                     // barren el campo perpendicular (ventana o field=)
      double field = named.count("field") ? namedNum(s, named, "field", 0) : (horiz ? wdy : wdx);
      // La retícula arranca en la LÍNEA del eje (coord perpendicular de p1), no en el
      // origen de ventana: así barre el campo desde el eje (dentro de plot, desde el
      // borde de la caja). Coinciden cuando el eje está en el origen (cero churn en
      // ejes sueltos; ningún ejemplo usa ticks="grid").
      double base  = horiz ? p1.y : p1.x;
      Path pp; pp.push_back(horiz ? point(0, field) : point(field, 0));
      for (double v : majors) {
        point q = posOf(v); pp.push_back(horiz ? point(q.x, base) : point(base, q.y));
      }
      auto pl = std::make_unique<Polyline>(GI_TICKS); pl->setPath(pp); out.push_back(std::move(pl));
    } else if (tdir != "none") {
      point o = physOut(tickSize), mark = o, off(0, 0);
      if (tdir == "in")        mark = point(-o.x, -o.y);
      else if (tdir == "both") { off = point(-o.x, -o.y); mark = point(2 * o.x, 2 * o.y); }
      Path pp; pp.push_back(mark);
      for (double v : majors) {
        point q = posOf(v); pp.push_back(point(q.x + off.x, q.y + off.y));
      }
      auto pl = std::make_unique<Polyline>(GI_TICKS); pl->setPath(pp); out.push_back(std::move(pl));
    }

    // 2b. marcas MENORES (solo log; sin rótulo, mitad de tamaño; §13.5 "minor=").
    // Barren TODAS las décadas del rango (2·10ⁿ..9·10ⁿ), no solo entre marcas
    // mayores (stepDec puede saltarse décadas). En "grid" no barren el campo:
    // siguen siendo marcas cortas sobre la línea, como en "out"/"in"/"both".
    if (isLog && minorTicks && tdir != "none") {
      point o = physOut(tickSize * 0.5), mark = o, off(0, 0);
      if (tdir == "in")        mark = point(-o.x, -o.y);
      else if (tdir == "both") { off = point(-o.x, -o.y); mark = point(2 * o.x, 2 * o.y); }
      Path pp; pp.push_back(mark);
      double lo = std::min(from, to), hi = std::max(from, to);
      int nStart = (int)std::floor(std::log10(lo) - eps);
      int nEnd   = (int)std::ceil(std::log10(hi) + eps);
      for (int n = nStart; n <= nEnd; n++) {
        for (int m = 2; m <= 9; m++) {
          double v = m * std::pow(10.0, n);
          if (v < lo - eps || v > hi + eps) continue;
          point q = posOf(v); pp.push_back(point(q.x + off.x, q.y + off.y));
        }
      }
      if (pp.size() > 1) {
        auto pl = std::make_unique<Polyline>(GI_TICKS); pl->setPath(pp); out.push_back(std::move(pl));
      }
    }

    // 3. etiquetas numéricas (heredan el estado de texto vigente, §14)
    if (tickLabels) {
      // Alineación de los rótulos de marca, derivada del lado del eje, para que NO se
      // encimen con la línea (plan_plot.md Fase 1.5): eje ~horizontal → centrados
      // y colgando bajo la marca (center/top); eje ~vertical → pegados por la
      // derecha y centrados en vertical (right/middle). Override explícito con
      // tick_label_align=/tick_label_valign= (nombres = sentencias align/valign, §4.8).
      int alignCode  = horiz ? 1 : 2;    // 1=center, 2=right
      int valignCode = horiz ? 1 : 2;    // 1=top,    2=middle
      if (named.count("tick_label_align"))
        alignCode = ::alignCode("tick_label_align", named.at("tick_label_align")->eval(s));
      if (named.count("tick_label_valign"))
        valignCode = ::valignCode("tick_label_valign", named.at("tick_label_valign")->eval(s));
      // tick_label_font/tick_label_size: cara y tamaño de los RÓTULOS DE MARCA, hermanos
      // de label_font/label_size (que son los del NOMBRE DEL EJE, §13.0). Sin
      // tick_label_font, FN_NOFACE = hereda la cara ambiente. tick_label_size se acota con
      // el push/pop de alineación de abajo (AT_THEIGHT), como label_size.
      std::string tickLabelFont = namedStr(s, named, "tick_label_font");
      FontFace lff = tickLabelFont.empty() ? FN_NOFACE
                     : caraDe("tick_label_font", Value(tickLabelFont));
      double tickLabelSize = namedNum(s, named, "tick_label_size", 0);
      // El prólogo EPS /cshow /rshow solo se emite si esta bandera se activó en
      // parse-time — exec() corre ANTES de EPSDisplay::start(), que la lee. Sin
      // ella el EPS llamaría al operador cshow REAL de PS y truena en typecheck
      // (misma clase de trampa que el proc /ellipse). Solo aplica a center/right.
      if (alignCode != 0) g_flags.using_textalign = true;

      // Estado de alineación acotado con push/pop, igual que el nombre del eje aísla
      // label_size (AT_THEIGHT): no se filtra a los text() que sigan al eje.
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      { auto a = std::make_unique<Attribute>(); a->set(AT_TALIGN, alignCode);  out.push_back(std::move(a)); }
      { auto a = std::make_unique<Attribute>(); a->set(AT_TVALIGN, valignCode); out.push_back(std::move(a)); }
      if (tickLabelSize > 0) { auto a = std::make_unique<Attribute>(); a->set(AT_THEIGHT, (int)tickLabelSize); out.push_back(std::move(a)); }

      point g = physOut(tickLabelGap);
      char fmt[8]; std::snprintf(fmt, sizeof fmt, "%%.%df", decimals < 0 ? 0 : decimals);
      for (double v : majors) {
        point q = posOf(v); char num[64];
        if (isLog) {
          int n = (int)std::llround(std::log10(v));
          if (n == 0) std::snprintf(num, sizeof num, "1");
          else        std::snprintf(num, sizeof num, "$10^{%d}$", n);
        } else {
          formatLabel(num, sizeof num, fmt, v);
          if (stripZero) {
            size_t len = std::strlen(num);
            if (len >= 2 && num[0] == '0' && num[1] == '.')
              std::memmove(num, num + 1, len);
            else if (len >= 3 && num[0] == '-' && num[1] == '0' && num[2] == '.')
              std::memmove(num + 1, num + 2, len - 1);
          }
        }
        auto gs = std::make_unique<GraphicsState>(); gs->setPosition(point(q.x + g.x, q.y + g.y));
        out.push_back(std::move(gs));
        out.push_back(parse_text(conMenos(num), lff, g_flags.using_reencode, g_flags.using_fontcmmi));  // label_font, o FN_NOFACE=ambiente
      }
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    }

    // 4. NOMBRE DEL EJE (§13.0: `label`, el xlabel/ylabel de matplotlib — no el
    //    encabezado del plot). Eje vertical → texto girado con el ángulo de la línea
    //    (MTLC), acotado con save/restore del dispositivo para cerrar el grupo de rotación.
    if (!axisLabel.empty()) {
      // label_at (§13.0): posición del nombre A LO LARGO del eje. Elige entre las dos
      // convenciones reales, ambas en el corpus: "center" (default) = centrado, lo de
      // matplotlib/asymptote (fig2-3); "start"/"end" = al extremo, estilo de libro
      // (los rótulos `x` de fig4-5). La alineación se deriva: al extremo el texto
      // ARRANCA en p2 (end, align=left) o TERMINA en p1 (start, align=right), para que
      // crezca alejándose del eje en vez de encimarse con él.
      std::string labelAt = namedStr(s, named, "label_at");
      if (labelAt.empty()) labelAt = "center";
      double lfrac = 0.5; int lalign = 1;                          // center
      if (labelAt == "start")    { lfrac = 0.0; lalign = 2; }      // align=right
      else if (labelAt == "end") { lfrac = 1.0; lalign = 0; }      // align=left
      else if (labelAt != "center")
        evalError("axis: label_at debe ser \"center\", \"start\" o \"end\": ", labelAt);

      // label_gap: distancia FÍSICA (pt) del eje a la LÍNEA BASE de su nombre,
      // DESACOPLADA de tick_label_gap. El default depende de label_at porque **lo que
      // estorba depende de dónde lo pongas**: centrado tiene que librar la fila de
      // rótulos de marca (tick_label_gap + 20 ≈ 1 alto de fuente + aire); al extremo NO
      // —va más allá de ellos a lo largo del eje— y basta el hueco pequeño. Override propio.
      double labelGap = namedNum(s, named, "label_gap",
                                 labelAt == "center" ? tickLabelGap + 20.0 : tickLabelGap);
      point m(p1.x + lfrac * dx, p1.y + lfrac * dy);
      point t = physOut(labelGap);
      point tp(m.x + t.x, m.y + t.y);
      double ang = horiz ? 0.0 : std::atan2(uy, ux) * 57.29577951308232;   // rad→grados
      std::string labelFont = namedStr(s, named, "label_font");
      // Cara del nombre: label_font la hornea en el Text (override propio, §13.5);
      // sin él, FN_NOFACE → hereda la ambiente. label_size se aísla con push/pop.
      FontFace tff = labelFont.empty() ? FN_NOFACE
                     : caraDe("label_font", Value(labelFont));
      // El anclaje opera sobre la base ROTADA en el eje vertical (cshow/text-anchor),
      // así que center/start/end miden a lo largo de la línea en ambas orientaciones.
      // El estado se acota con push/pop (no se filtra). using_textalign activa el
      // prólogo /cshow de EPS (misma trampa que los rótulos de marca, §Fase 1.5);
      // seguro en parse-time, y se deja incondicional para no mover goldens.
      g_flags.using_textalign = true;
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      { auto a = std::make_unique<Attribute>(); a->set(AT_TALIGN, lalign); out.push_back(std::move(a)); }
      if (labelSize > 0) { auto a = std::make_unique<Attribute>(); a->set(AT_THEIGHT, (int)labelSize); out.push_back(std::move(a)); }
      if (ang != 0.0) out.push_back(std::make_unique<GraphicsState>(GS_DEVSAVE));
      { auto gs = std::make_unique<GraphicsState>(); gs->setPosition(tp); out.push_back(std::move(gs)); }
      if (ang != 0.0) {
        auto tr = std::make_unique<Transform>();
        tr->setOperation(OPMRT); tr->setRotation(ang); tr->setPredefinedMatrix(MTLC);
        out.push_back(std::move(tr));
      }
      out.push_back(parse_text(axisLabel, tff, g_flags.using_reencode, g_flags.using_fontcmmi));
      if (ang != 0.0) out.push_back(std::make_unique<GraphicsState>(GS_DEVRESTORE));
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    }

    if (styleWrap) out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));   // cierra el estilo por-eje
  }
};

// compound (§9.4): une varias primitivas de trazo en UN path (V1 OPPT…CLPT). Se
// abre el path (GS_OPENPATH: las sub-primitivas acumulan sin trazar por separado),
// se ejecutan las sub-primitivas, y al cerrar (GS_CLOSEPATH) el path acumulado se
// rellena/traza con el estilo del compound (color/fill/hatch). fill_rule="even-odd"
// → pendiente (default non-zero; ningún ejemplo lo usa aún).
// clip(&p) { … } (§4.15): lo de dentro solo se ve en el interior del trayecto. El cuerpo es un
// bloque corriente, con su ámbito, su estado y sus transformaciones.
static bool g_inCompound = false;
struct ClipStmt : Stmt {
  PathExprPtr shape;
  StmtPtr body;
  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    if (g_inCompound)
      evalError("clip no va dentro de compound, que une sus piezas en un solo trazo; "
                "ponlo por fuera: clip(&p) { compound { … } }");
    PathValue p = evalPathValue(*shape, s);
    if (p.pts.size() < 3)
      evalError("clip necesita una forma con área, de tres puntos o más, y recibió ",
                std::to_string(p.pts.size()));
    out.push_back(std::make_unique<Clip>(std::move(p.pts), p.bezier));
    body->run(s, mg, out);
    out.push_back(std::make_unique<Clip>());
  }
};

struct CompoundStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  std::vector<StmtPtr> body;               // sub-primitivas (polyline/arc/…)
  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    checkKnownArgs("compound", named, kStyleArgs);
    GraphicsItemList attrs;
    emitPrimStyle(named, s, attrs);
    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
    for (auto &a : attrs) out.push_back(std::move(a));
    out.push_back(std::make_unique<GraphicsState>(GS_OPENPATH));
    const bool antes = g_inCompound;
    g_inCompound = true;
    for (auto &st : body) st->run(s, mg, out);
    g_inCompound = antes;
    out.push_back(std::make_unique<GraphicsState>(GS_CLOSEPATH));   // cierra → rellena/traza
    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// rule (§13.8, el VALOR NOTABLE): hijo del `plot`, coords EXTERIORES como
// xaxis/yaxis/legend. Es la otra mitad de "las marcas de un eje son DOS conceptos":
// la malla regular se LEE (sale del rango, uniforme, rotulada con su número), el
// valor notable SEÑALA UN HECHO (sale de la física, arbitrario, con nombre propio).
//
// Es hijo del PLOT y no del AXIS porque el eje no sabe dónde está la curva —así que
// no podría dar la extensión `to=`— y porque la leyenda es del plot. El costo
// aceptado de esa elección: el rótulo no hereda gratis el acomodo del eje, así que
// PlotStmt le pasa dónde pondría el eje ese rótulo (labelAnchor/labelGap). Es la
// misma cuenta que el eje ya hace para sus marcas: acoplamiento, no maquinaria nueva.
//
// Toda la geometría llega YA MAPEADA desde PlotStmt (que es quien tiene el mapper
// datos→caja): con eso, la escala log sale gratis, igual que le salió a `base=`.
struct RuleStmt : Stmt {
  std::map<std::string, ExprPtr> named;

  // Resuelto por PlotStmt antes de exec(), como la caja de legend (§13.9).
  bool   vertical = true;      // x=v → línea vertical (barre y); y=v → horizontal
  double at = 0;               // posición ya mapeada, sobre el eje propio
  double lo = 0, hi = 1;       // extensión ya mapeada, sobre el eje perpendicular
  double labelAnchor = 0;      // coord perpendicular de la LÍNEA DEL EJE (respeta base=)
  double labelGap = 4.0;       // tick_label_gap del eje al que pertenece (pt)
  // Cuántas sentencias del cuerpo del plot preceden a este rule EN EL FUENTE. Lo
  // fija parsePlot al interceptarlo: los rule se sacan del cuerpo a su propio
  // vector, así que sin esto su posición —que es lo que decide qué estilo hereda—
  // se perdería en el camino.
  size_t bodyIndex = 0;
  // El cuerpo mismo. Lo fija PlotStmt::exec y NO parsePlot: mientras se parsea, el
  // vector crece y su dirección no es estable.
  const std::vector<StmtPtr> *body = nullptr;

  // El estilo que este rule HEREDA del bloque (§11). Lo emiten DOS sitios —la línea
  // del notable y su muestra en la leyenda automática— y tiene que ser el mismo en
  // los dos: que muestra y línea no puedan divergir es la propiedad por la que esa
  // leyenda existe (§13.9), y sin este emisor común la muestra se quedaría con el
  // estilo de fuera del plot mientras la línea toma el del bloque. Va ANTES de
  // emitStyle, que son los argumentos propios y por tanto el override.
  void emitInherited(Scope &s, MetaGrafica &mg, GraphicsItemList &out) const {
    if (!body) return;
    for (size_t i = 0; i < bodyIndex && i < body->size(); ++i)
      (*body)[i]->replay(s, mg, out);
  }

  bool toLegend(Scope &s) const {
    std::string la = namedStr(s, named, "label_at");
    return la == "legend";
  }
  std::string labelOf(Scope &s) const { return namedStr(s, named, "label"); }

  // Estilo propio (§13.8: "rojo punteado"). Mismo mecanismo que el estilo por-eje de
  // AxisStmt, más `dash` — que es justo lo que distingue visualmente a un notable de
  // la malla. Lo comparte la muestra de la leyenda, para que muestra y línea no
  // puedan divergir (el defecto que la leyenda explícita sí tiene).
  void emitStyle(Scope &s, GraphicsItemList &attrs) const {
    for (const char *k : {"color", "line_width", "dash"}) {
      auto it = named.find(k);
      if (it != named.end()) emitStyleAttr(k, it->second->eval(s), attrs);
    }
  }

  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    checkKnownArgs("rule", named, kRuleArgs);
    GraphicsItemList attrs;
    emitStyle(s, attrs);
    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
    for (auto &a : attrs) out.push_back(std::move(a));

    { auto pl = std::make_unique<Polyline>(GI_POLYLINE); Path pp;
      pp.push_back(vertical ? point(at, lo) : point(lo, at));
      pp.push_back(vertical ? point(at, hi) : point(hi, at));
      pl->setPath(pp); out.push_back(std::move(pl)); }

    // label_at="axis" (default): el nombre va DONDE IRÍA EL RÓTULO DE MARCA de ese
    // valor — misma perpendicular, mismo tick_label_gap y misma auto-alineación por
    // lado que AxisStmt (center/top en el horizontal, right/middle en el vertical).
    // Con label_at="legend" no se emite aquí: lo recoge la leyenda (§13.9).
    std::string label = labelOf(s);
    if (!label.empty() && !toLegend(s)) {
      double dcx, dcy; mg.getDimension(dcx, dcy);
      double wx, wy, wdx, wdy; mg.getWindow(wx, wy, wdx, wdy);
      double scx = dcx / wdx, scy = dcy / wdy;
      if (!mg.getStretch()) { double m = scx < scy ? scx : scy; scx = scy = m; }
      const double PT_PER_CM = 72.0 / 2.54;
      double gapW = (labelGap / PT_PER_CM) / (vertical ? scy : scx);
      int alignCode  = vertical ? 1 : 2;    // 1=center, 2=right
      int valignCode = vertical ? 1 : 2;    // 1=top,    2=middle
      g_flags.using_textalign = true;       // prólogo /cshow de EPS (misma trampa que el eje)
      point tp = vertical ? point(at, labelAnchor - gapW)
                          : point(labelAnchor - gapW, at);
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      { auto a = std::make_unique<Attribute>(); a->set(AT_TALIGN, alignCode);   out.push_back(std::move(a)); }
      { auto a = std::make_unique<Attribute>(); a->set(AT_TVALIGN, valignCode); out.push_back(std::move(a)); }
      double sz = namedNum(s, named, "label_size", 0);
      if (sz > 0) { auto a = std::make_unique<Attribute>(); a->set(AT_THEIGHT, (int)sz); out.push_back(std::move(a)); }
      { auto gs = std::make_unique<GraphicsState>(); gs->setPosition(tp); out.push_back(std::move(gs)); }
      out.push_back(parse_text(label, FN_NOFACE, g_flags.using_reencode, g_flags.using_fontcmmi));
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    }

    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// legend (§13.9, forma EXPLÍCITA de series): hijo de `plot`, coords EXTERIORES
// (física, la caja) — nunca mapeada por datos, así que su tamaño no se deforma
// con plot log ni con el stretch (mismo trato que xaxis/yaxis). Cada `entry()`
// declara su propia muestra: un bloque arbitrario en caja unitaria 0..1, ajustado
// con el fitMatrix MEET-centrado de `fit`/colocación de struct (stretch=false) —
// preserva forma, así un marker circular no sale elipse.
//
// at= ancla una ESQUINA de la caja del plot con margin= (pt) de inset. El lado
// ("left"/"right") fija el borde de la COLUMNA DE MUESTRAS, no del texto: el
// compilador no puede medir el ancho de una cadena en parse-time (ningún backend
// lo expone ahí — EPS usa `stringwidth`, PDF `HPDF_Page_TextWidth`, SVG
// `text-anchor`, los tres en DRAW-TIME). "-left" arranca la muestra en el margen
// y el texto CRECE a la derecha (align=left, natural); "-right" TERMINA la
// muestra en el margen y el texto CRECE a la izquierda desde ahí (align=right,
// nativo del backend) — cero necesidad de medir texto en ningún caso.
struct LegendEntry { ExprPtr label; std::vector<StmtPtr> sample; };
struct LegendStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  std::vector<LegendEntry> entries;
  // Entradas AUTOMÁTICAS (§13.9 fuente 1): los `rule` con label_at="legend" del plot
  // que contiene esta leyenda. PlotStmt los recoge y los apunta aquí antes de exec()
  // (no los posee). Aquí la autocolección SÍ es limpia —correspondencia 1:1 entre
  // valor notable y entrada, y la muestra ES su propia línea—, a diferencia de las
  // series, donde una entrada puede ser varias primitivas (las 3 pasadas de un
  // polybar) y por eso hay que declararla a mano.
  std::vector<RuleStmt *> autoRules;
  double boxX0 = 0, boxY0 = 0, boxX1 = 1, boxY1 = 1;   // caja del plot; PlotStmt la fija antes de exec()

  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    checkKnownArgs("legend", named, kLegendArgs);
    if (entries.empty() && autoRules.empty()) return;
    std::string at = namedStr(s, named, "at"); if (at.empty()) at = "top-right";
    bool top    = at.compare(0, 3, "top") == 0;
    bool bottom = at.compare(0, 6, "bottom") == 0;
    bool center = at.compare(0, 6, "center") == 0;   // centrado en vertical (el loc='center right')
    bool right  = at.size() >= 5 && at.compare(at.size() - 5, 5, "right") == 0;
    bool left   = at.size() >= 4 && at.compare(at.size() - 4, 4, "left") == 0;
    if ((!top && !bottom && !center) || (!left && !right)) {
      evalError("legend: at= debe ser \"top\"/\"bottom\"/\"center\" + \"-left\"/\"-right\": ", at);
      return;
    }

    double margin       = namedNum(s, named, "margin", 6.0);        // pt
    double sampleWidth  = namedNum(s, named, "sample_width", 18.0); // pt
    double sampleHeight = namedNum(s, named, "sample_height", 10.0);// pt
    double gap          = namedNum(s, named, "gap", 4.0);           // pt
    double rowGap        = namedNum(s, named, "row_gap", 4.0);       // pt (aire extra entre renglones)
    double fontSize      = namedNum(s, named, "font_size", 8.0);     // pt

    // Escala física (cm por unidad de usuario), como axis (§13.5): pt→mundo por eje.
    double dcx, dcy; mg.getDimension(dcx, dcy);
    double wx, wy, wdx, wdy; mg.getWindow(wx, wy, wdx, wdy);
    double scx = dcx / wdx, scy = dcy / wdy;
    if (!mg.getStretch()) { double m = scx < scy ? scx : scy; scx = scy = m; }
    const double PT_PER_CM = 72.0 / 2.54;
    auto ptX = [&](double pt) { return (pt / PT_PER_CM) / scx; };
    auto ptY = [&](double pt) { return (pt / PT_PER_CM) / scy; };

    double rowH = ptY(std::max(sampleHeight, fontSize * 1.2) + rowGap);
    double marginX = ptX(margin), marginY = ptY(margin);
    size_t nAuto = autoRules.size();
    double n = (double)(nAuto + entries.size());
    // El margen solo aplica al borde con el que se ancla; centrado no toca ningún
    // borde horizontal, así que el bloque se reparte sobre el medio de la caja.
    double topEdgeY = top    ? (boxY1 - marginY)
                    : center ? ((boxY0 + boxY1) / 2 + n * rowH / 2)
                             : (boxY0 + marginY + n * rowH);

    double sw = ptX(sampleWidth), sh = ptY(sampleHeight), gp = ptX(gap);
    double sampleLeft, sampleRight;
    if (right) { sampleRight = boxX1 - marginX; sampleLeft = sampleRight - sw; }
    else       { sampleLeft  = boxX0 + marginX; sampleRight = sampleLeft + sw; }
    double textX = right ? (sampleLeft - gp) : (sampleRight + gp);
    int alignCode = right ? 2 : 0;   // 0=left, 2=right (nativo del backend, sin medir texto)

    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
    { auto a = std::make_unique<Attribute>(); a->set(AT_TALIGN, alignCode); out.push_back(std::move(a)); }
    { auto a = std::make_unique<Attribute>(); a->set(AT_TVALIGN, 2); out.push_back(std::move(a)); }   // middle
    { auto a = std::make_unique<Attribute>(); a->set(AT_THEIGHT, (int)fontSize); out.push_back(std::move(a)); }
    if (alignCode != 0) g_flags.using_textalign = true;   // prólogo /cshow de EPS (align=right)

    // fill=: un fondo que tapa la malla y la curva. Va antes que todo, y mide los rótulos,
    // que se le apuntan abajo al crearlos.
    TextBackdrop *fondo = nullptr;
    if (named.count("fill")) {
      Value fv = named.at("fill")->eval(s);
      if (fv.type != Value::STRING || fv.str != "none") {
        const double aire = std::min(3.0, margin);        // pt; sin pisar los ejes
        out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
        { auto a = std::make_unique<Attribute>(); a->set(AT_FCOLOR, colorFromValue(fv)); out.push_back(std::move(a)); }
        out.push_back(std::make_unique<GraphicsState>(GS_FILL));
        auto f = std::make_unique<TextBackdrop>();
        fondo = f.get();
        fondo->setBox(right ? sampleRight : sampleLeft, textX, topEdgeY - n * rowH, topEdgeY,
                      right ? -1 : 1, ptX(aire), ptX(1.0));
        out.push_back(std::move(f));
        out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
      }
    }

    Box unit{0, 0, 1, 1};
    // Las automáticas van primero, luego las explícitas; dentro de cada grupo, en
    // orden de escritura. Ambas comparten renglonado y emisión de texto: la única
    // diferencia es de dónde sale la muestra.
    for (size_t i = 0; i < nAuto + entries.size(); i++) {
      double cy = topEdgeY - (i + 0.5) * rowH;
      std::string str;

      if (i < nAuto) {
        // Muestra AUTOMÁTICA: la línea del propio `rule`, con su propio estilo. No
        // se declara ni se repite — por eso esta fuente no puede divergir de lo que
        // señala, que es el defecto que la explícita acepta a cambio de control.
        RuleStmt *r = autoRules[i];
        GraphicsItemList attrs;
        r->emitStyle(s, attrs);
        out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
        r->emitInherited(s, mg, out);            // lo heredado del bloque, primero
        for (auto &a : attrs) out.push_back(std::move(a));
        { auto pl = std::make_unique<Polyline>(GI_POLYLINE); Path pp;
          pp.push_back(point(sampleLeft, cy)); pp.push_back(point(sampleRight, cy));
          pl->setPath(pp); out.push_back(std::move(pl)); }
        out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
        str = r->labelOf(s);
      } else {
        // Muestra: fit MEET-centrado (preserva forma) de la caja unitaria al rectángulo
        // de esta fila. Inline con OPMPUSH/OPMPOP, como fit de struct.
        LegendEntry &e = entries[i - nAuto];
        Matrix M = FitStmt::fitMatrix(unit, sampleLeft, cy - sh / 2, sampleRight, cy + sh / 2, /*stretch=*/false);
        out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
        { auto t = std::make_unique<Transform>(); t->setOperation(OPMPUSH); t->setMatrix(M); out.push_back(std::move(t)); }
        for (auto &st : e.sample) st->run(s, mg, out);
        popTransforms(countTransforms(e.sample), out);
        { auto t = std::make_unique<Transform>(); t->setOperation(OPMPOP); out.push_back(std::move(t)); }
        out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));

        Value lv = e.label->eval(s);
        if (lv.type == Value::STRING) str = lv.str;
        else { char buf[64]; formatLabel(buf, sizeof buf, "%g", lv.numero()); str = conMenos(buf); }
      }

      // Texto de la entrada (hereda align/valign/font_size del push de arriba).
      auto gs = std::make_unique<GraphicsState>(); gs->setPosition(point(textX, cy));
      out.push_back(std::move(gs));
      auto rotulo = parse_text(str, FN_NOFACE, g_flags.using_reencode, g_flags.using_fontcmmi);
      if (fondo) fondo->addText(rotulo.get());
      out.push_back(std::move(rotulo));
    }
    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// plot (§13.7): marco de datos declarativo. Bloque de contenido (sentencias de
// datos, EN UNIDADES DE DATOS) + rangos como args (x=/y=) + caja física box=
// (world coords; default = ventana vigente). El contenido se mapea datos→caja;
// los ejes se piden con xaxis(...)/yaxis(...) DENTRO del bloque (interceptados por
// table (§13.10): rejilla de celdas de texto con anchos DECLARADOS.
//
// No es una leyenda: una leyenda lista muestras gráficas con su nombre, y su ancho
// no se conoce hasta dibujar (`legend(fill=)` lo mide entonces, con TextBackdrop).
// Una tabla declara `col_widths=`, así que su caja mide
// sum(anchos) × (filas·alto) y bordes, fondos y centrado son aritmética conocida.
// Esa es la inversión que hace viable el constructo: tener que dar los anchos es
// justo lo que compra el marco.
//
// NO es hija exclusiva de plot, a diferencia de rule (§13.8): `rule` no puede existir
// fuera porque su significado ES un valor en unidades de datos, mientras que una tabla
// no depende del mapeo ni del rango ni de los ejes — solo necesita un rectángulo. Las
// dos formas de `at=` resuelven ese rectángulo y el resto del código es común.
struct TableRow { std::vector<ExprPtr> cells; };
struct TableStmt : Stmt {
  std::map<std::string, ExprPtr> named;
  std::vector<TableRow> rows;
  // Caja de la que colgar cuando va dentro de un plot; PlotStmt la fija antes de exec().
  double boxX0 = 0, boxY0 = 0, boxX1 = 1, boxY1 = 1;
  bool inPlot = false;

  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    checkKnownArgs("table", named, kTableArgs);
    if (rows.empty()) return;

    // Anchos de columna (pt). Su tamaño fija el nº de columnas.
    std::vector<double> cw;
    { auto it = named.find("col_widths");
      if (it == named.end()) { evalError("table: requiere col_widths=(…) en puntos"); return; }
      Value v = it->second->eval(s);
      if (v.type == Value::LIST) for (auto &e : v.items) cw.push_back(e.numero());
      else cw.push_back(v.numero());
    }
    if (cw.empty()) { evalError("table: col_widths= vacío"); return; }
    for (auto &r : rows)
      if (r.cells.size() > cw.size()) {
        evalError("table: una fila tiene más celdas que columnas declaradas en col_widths");
        return;
      }

    double fontSize  = namedNum(s, named, "font_size", 8.0);
    double rowH      = namedNum(s, named, "row_height", fontSize * 1.8);
    double margin    = namedNum(s, named, "margin", 6.0);
    int    decimals  = (int)namedNum(s, named, "decimals", 3);

    // Escala física pt→mundo por eje, idéntica a la de legend/axis (§13.5).
    double dcx, dcy; mg.getDimension(dcx, dcy);
    double wx, wy, wdx, wdy; mg.getWindow(wx, wy, wdx, wdy);
    double scx = dcx / wdx, scy = dcy / wdy;
    if (!mg.getStretch()) { double m = scx < scy ? scx : scy; scx = scy = m; }
    const double PT_PER_CM = 72.0 / 2.54;
    auto ptX = [&](double pt) { return (pt / PT_PER_CM) / scx; };
    auto ptY = [&](double pt) { return (pt / PT_PER_CM) / scy; };

    double totW = 0; for (double w : cw) totW += w;
    double W = ptX(totW), H = ptY(rowH * (double)rows.size());

    // --- Esquina superior izquierda -----------------------------------------
    // at= sobrecargado (§13.10): cadena = ancla a la caja que contiene; tupla =
    // punto en coordenadas de mundo. La primera solo tiene sentido dentro de un plot.
    double x0, y1;
    auto itAt = named.find("at");
    Value atv = itAt != named.end() ? itAt->second->eval(s) : Value();
    if (itAt != named.end() && atv.type == Value::LIST && atv.items.size() >= 2) {
      x0 = atv.items[0].numero(); y1 = atv.items[1].numero();
    } else {
      std::string at = (itAt != named.end() && atv.type == Value::STRING) ? atv.str : "top-right";
      if (!inPlot) {
        evalError("table: fuera de un plot, at= debe ser un punto (x,y); "
                  "las esquinas nombradas anclan a la caja del plot: ", at);
        return;
      }
      bool top    = at.compare(0, 3, "top") == 0;
      bool bottom = at.compare(0, 6, "bottom") == 0;
      bool center = at.compare(0, 6, "center") == 0;
      bool right  = at.size() >= 5 && at.compare(at.size() - 5, 5, "right") == 0;
      bool left   = at.size() >= 4 && at.compare(at.size() - 4, 4, "left") == 0;
      if ((!top && !bottom && !center) || (!left && !right)) {
        evalError("table: at= debe ser \"top\"/\"bottom\"/\"center\" + \"-left\"/\"-right\", "
                  "o un punto (x,y): ", at);
        return;
      }
      double mx = ptX(margin), my = ptY(margin);
      x0 = right ? (boxX1 - mx - W) : (boxX0 + mx);
      y1 = top   ? (boxY1 - my) : center ? ((boxY0 + boxY1) / 2 + H / 2) : (boxY0 + my + H);
    }
    double x1 = x0 + W, y0 = y1 - H;

    // --- Estilo --------------------------------------------------------------
    int  bgColor = 0xffffff; bool hasBg = true;          // fondo opaco por default
    { auto it = named.find("fill");
      if (it != named.end()) { Value v = it->second->eval(s);
        if (v.type == Value::STRING && v.str == "none") hasBg = false;
        else bgColor = colorFromValue(v); } }
    int  gridColor = 0x000000; bool hasGrid = true;
    { auto it = named.find("border");
      if (it != named.end()) { Value v = it->second->eval(s);
        if (v.type == Value::STRING) gridColor = colorFromValue(v);
        else if (v.numero() == 0.0) hasGrid = false; } }
    int  labColor = 0xf0f0f0; bool hasLab = false;       // 1ª columna, como el original
    { auto it = named.find("label_col");
      if (it != named.end()) { Value v = it->second->eval(s);
        if (v.type == Value::STRING) { hasLab = true; labColor = colorFromValue(v); }
        else if (v.numero() != 0.0) { hasLab = true; if (v.numero() != 1.0) labColor = (int)v.numero(); } } }

    auto rect = [&](double a, double b, double c, double d, int color) {
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      { auto at2 = std::make_unique<Attribute>(); at2->set(AT_FCOLOR, color); out.push_back(std::move(at2)); }
      out.push_back(std::make_unique<GraphicsState>(GS_FILL));
      { auto p = std::make_unique<Rectangle>(); Path pp;
        pp.push_back(point(a, b)); pp.push_back(point(c, d));
        p->setPath(pp); out.push_back(std::move(p)); }
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    };

    // Fondos primero (el texto y la rejilla van encima).
    if (hasBg)  rect(x0, y0, x1, y1, bgColor);
    if (hasLab) rect(x0, y0, x0 + ptX(cw[0]), y1, labColor);

    // --- Rejilla -------------------------------------------------------------
    if (hasGrid) {
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      { auto a = std::make_unique<Attribute>(); a->set(AT_LCOLOR, gridColor); out.push_back(std::move(a)); }
      auto line = [&](double ax, double ay, double bx, double by) {
        auto pl = std::make_unique<Polyline>(GI_POLYLINE); Path pp;
        pp.push_back(point(ax, ay)); pp.push_back(point(bx, by));
        pl->setPath(pp); out.push_back(std::move(pl));
      };
      for (size_t r = 0; r <= rows.size(); r++) { double y = y1 - ptY(rowH * (double)r); line(x0, y, x1, y); }
      double xacc = x0;
      for (size_t c = 0; c <= cw.size(); c++) {
        line(xacc, y0, xacc, y1);
        if (c < cw.size()) xacc += ptX(cw[c]);
      }
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    }

    // --- Texto ---------------------------------------------------------------
    int alignCode = 1;                              // 1 = center (cellLoc del original)
    if (named.count("align")) alignCode = ::alignCode("table: align", named.at("align")->eval(s));
    if (alignCode != 0) g_flags.using_textalign = true;
    std::string labFont = namedStr(s, named, "label_font");
    FontFace labFace = labFont.empty() ? FN_NOFACE
                       : caraDe("label_font", Value(labFont));

    out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
    { auto a = std::make_unique<Attribute>(); a->set(AT_TALIGN, alignCode);  out.push_back(std::move(a)); }
    { auto a = std::make_unique<Attribute>(); a->set(AT_TVALIGN, 2);         out.push_back(std::move(a)); }  // middle
    { auto a = std::make_unique<Attribute>(); a->set(AT_THEIGHT, (int)fontSize); out.push_back(std::move(a)); }
    char fmt[8]; std::snprintf(fmt, sizeof fmt, "%%.%df", decimals < 0 ? 0 : decimals);
    for (size_t r = 0; r < rows.size(); r++) {
      double cy = y1 - ptY(rowH * ((double)r + 0.5));
      double xacc = x0;
      for (size_t c = 0; c < rows[r].cells.size(); c++) {
        double w = ptX(cw[c]);
        // Ancla según la alineación: centro de celda, o su borde con un respiro.
        double pad = ptX(3.0);
        double tx = (alignCode == 1) ? (xacc + w / 2)
                  : (alignCode == 2) ? (xacc + w - pad) : (xacc + pad);
        Value v = rows[r].cells[c]->eval(s);
        std::string str;
        if (v.type == Value::STRING) str = v.str;
        else { char buf[64]; formatLabel(buf, sizeof buf, fmt, v.numero()); str = conMenos(buf); }
        // La cara de la 1ª columna se ACOTA con push/pop: `parse_text` la hornea en el
        // Text y `Text::draw` la deja puesta en el dispositivo, así que sin esto un
        // label_font="bold" se fugaría a las celdas de valor de la misma fila (que van
        // con FN_NOFACE = heredar la ambiente, y la ambiente ya sería la negrita).
        bool isLabel = (c == 0 && labFace != FN_NOFACE);
        if (isLabel) out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
        auto gs = std::make_unique<GraphicsState>(); gs->setPosition(point(tx, cy));
        out.push_back(std::move(gs));
        out.push_back(parse_text(str, (c == 0 ? labFace : FN_NOFACE),
                                 g_flags.using_reencode, g_flags.using_fontcmmi));
        if (isLabel) out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
        xacc += w;
      }
    }
    out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
  }
};

// el parser) y se dibujan en coords exteriores, heredando from/to/scale de plot.
//
// Mecanismo (plan_plot.md Fase 4): plot TRANSFORMA las coordenadas de su
// contenido. Ruta 100% LINEAL → matriz envolvente datos→box (= FitStmt::fitMatrix
// con stretch, la misma idea que fit de struct). La ruta LOG (mapper puntual,
// porque log no es afín) se añade después; por ahora xscale/yscale="log" es error.
// Huella en el motor: CERO elementos nuevos (igual que axis).
struct PlotStmt : Stmt {
  std::map<std::string, ExprPtr> named;    // x, y, xscale, yscale, box
  std::vector<StmtPtr> content;            // sentencias de datos (mapeadas)
  std::unique_ptr<AxisStmt> xaxis, yaxis;  // ejes interceptados (coords exteriores)
  std::unique_ptr<LegendStmt> legend;      // leyenda interceptada (coords exteriores, §13.9)
  std::vector<std::unique_ptr<TableStmt>> tables;   // tablas §13.10, coords exteriores
  std::vector<std::unique_ptr<RuleStmt>> rules;   // valores notables (§13.8), coords exteriores

  void exec(Scope &s, MetaGrafica &mg, GraphicsItemList &out) override {
    checkKnownArgs("plot", named, kPlotArgs);
    // Rangos de datos (x=(from,to), y=(from,to)). Deben ser TUPLAS, igual que box=:
    // un escalar (`x=5`) es error, no se acepta en silencio cayendo al default (0,1).
    auto getRange = [&](const char *k, point &r) -> bool {
      auto it = named.find(k);
      if (it == named.end()) { r = point(0, 1); return true; }   // omitido = default
      Value v = it->second->eval(s);
      if (v.type != Value::LIST || v.items.size() < 2) {
        evalError("plot: requiere una tupla (from,to) en el arg ", k); return false;
      }
      r = point(v.items[0].numero(), v.items[1].numero()); return true;
    };
    point xr, yr;
    if (!getRange("x", xr) || !getRange("y", yr)) return;
    double x0 = xr.x, x1 = xr.y, y0 = yr.x, y1 = yr.y;
    std::string xscale = namedStr(s, named, "xscale");
    std::string yscale = namedStr(s, named, "yscale");
    bool xlog = escalaLog(s, named, "xscale"), ylog = escalaLog(s, named, "yscale");

    // Caja física en world coords: box=(bx0,by0, bx1,by1); default = ventana vigente.
    double bx0, by0, bx1, by1;
    if (named.count("box")) {
      Value bv = named.at("box")->eval(s);
      if (bv.type != Value::LIST || bv.items.size() < 4) {
        evalError("plot: box= requiere 4 valores (x0,y0, x1,y1)"); return;
      }
      bx0 = bv.items[0].numero(); by0 = bv.items[1].numero();
      bx1 = bv.items[2].numero(); by1 = bv.items[3].numero();
    } else {
      double wx, wy, wdx, wdy; mg.getWindow(wx, wy, wdx, wdy);
      bx0 = wx; by0 = wy; bx1 = wx + wdx; by1 = wy + wdy;
    }

    // grid=: retícula opcional. `true` (número 1) → gris default; un color (cadena
    // "azul"/hex, o RGB de gray()/entero) → ese color; `false`/0/ausente → sin
    // retícula. (grid=gray(0)=0 cae en "sin retícula": una malla negra no se usa.)
    //
    // Aquí es el DEFAULT DE AMBOS EJES; cada uno puede pedir el suyo con
    // xaxis(grid=…)/yaxis(grid=…), que gana sobre este (§13.6). El caso corriente
    // —malla solo horizontal, como en cualquier gráfica de barras— es
    // `yaxis(grid=true)` sin tocar el plot.
    //
    // ⚠️ Y por eso NO se hizo `grid="y"`: `grid=` ya está sobrecargado con color,
    // así que la "y" se leería como nombre de color, avisaría y daría una malla
    // NEGRA en los dos ejes. Además la retícula ES la marca del eje barrida por el
    // campo (este código reusa axis(ticks="grid") con su step y su start), así que
    // pedirla por eje es donde conceptualmente vive.
    auto readGrid = [&](const std::map<std::string, ExprPtr> &m, bool &on, int &color) {
      auto it = m.find("grid");
      if (it == m.end()) return;                       // no dice nada: hereda
      Value gv = it->second->eval(s);
      if (gv.type == Value::STRING) { on = true; color = colorFromValue(gv); }
      else if (gv.numero() != 0.0) { on = true; if (gv.numero() != 1.0) color = (int)gv.numero(); }
      else on = false;                                 // grid=false apaga explícitamente
    };
    bool hasGrid = false;
    int gridColor = 0x808080;
    readGrid(named, hasGrid, gridColor);
    bool gridX = hasGrid, gridY = hasGrid;
    int  gcolX = gridColor, gcolY = gridColor;
    if (xaxis) readGrid(xaxis->named, gridX, gcolX);
    if (yaxis) readGrid(yaxis->named, gridY, gcolY);
    // grid_dash: el original de casi cualquier gráfica de barras es punteado.
    std::string gridDash = namedStr(s, named, "grid_dash");
    std::string gdX = gridDash, gdY = gridDash;
    if (xaxis && xaxis->named.count("grid_dash")) gdX = namedStr(s, xaxis->named, "grid_dash");
    if (yaxis && yaxis->named.count("grid_dash")) gdY = namedStr(s, yaxis->named, "grid_dash");

    // Rango de datos ≤ 0 en un eje log → error (el axis lo revalida, pero aquí el
    // mensaje es específico del plot).
    if ((xlog && (x0 <= 0 || x1 <= 0)) || (ylog && (y0 <= 0 || y1 <= 0))) {
      evalError("plot: un eje log requiere rango (x=/y=) positivo"); return;
    }

    // Mapper puntual valor→caja por eje (lineal o log). Lo usa la ruta LOG (abajo);
    // la lineal usa una matriz envolvente. t = fracción a lo largo del eje; en log
    // t interpola en el exponente (log no es afín → ninguna Matrix 3×3 lo expresa).
    auto mapAxis = [](double v, double from, double to, double b0, double b1, bool log) {
      double t;
      // El rango ya se validó; un DATO ≤ 0 daba nan en la salida, sin aviso.
      if (log && v <= 0)
        evalError("un eje logarítmico no llega a 0 ni a valores negativos, y aquí hay un ",
                  valueToStr(Value(v)) + "; usa valores positivos, o el extremo del eje si querías "
                  "bajar hasta el borde");
      if (log) { double lf = std::log10(from), lt = std::log10(to);
                 t = (lt == lf) ? 0 : (std::log10(v) - lf) / (lt - lf); }
      else     { t = (to == from) ? 0 : (v - from) / (to - from); }
      return b0 + t * (b1 - b0);
    };
    auto mapPt = [&](point p) {
      return point(mapAxis(p.x, x0, x1, bx0, bx1, xlog),
                   mapAxis(p.y, y0, y1, by0, by1, ylog));
    };

    // --- Contenido de datos → caja ------------------------------------------
    // Retícula (grid=): capa de FONDO, ANTES del contenido → z-order correcto
    // (contenido y ejes encima). Reusa axis(ticks="grid"): los pasos salen del
    // `step` de xaxis/yaxis, así se auto-alinea con las marcas (y log sale gratis
    // cuando llegue). Estilo propio (gris 0.1 pt), desacoplado de ejes/contenido.
    // La pasada de grid dibuja también su línea de eje (gris, sobre el borde de la
    // caja), pero el eje real —negro, pintado después— la cubre → sin artefacto.
    if (gridX || gridY) {
      auto emitGrid = [&](AxisStmt *src, bool isX, int gcol, const std::string &gdash) {
        if (!src) return;                       // sin eje en esa dirección, sin retícula
        const SrcPos plotPos = g_evalPos;
        g_evalPos = src->pos;                   // la retícula sale de los args del eje
        double from = isX ? x0 : y0, to = isX ? x1 : y1;
        const std::string &scale = isX ? xscale : yscale;
        double field = isX ? (by1 - by0) : (bx1 - bx0);
        double gx2 = isX ? bx1 : bx0, gy2 = isX ? by0 : by1;
        AxisStmt g;
        g.coords.push_back(ExprPtr(new NumExpr(bx0)));
        g.coords.push_back(ExprPtr(new NumExpr(by0)));
        g.coords.push_back(ExprPtr(new NumExpr(gx2)));
        g.coords.push_back(ExprPtr(new NumExpr(gy2)));
        g.named["from"] = ExprPtr(new NumExpr(from));
        g.named["to"]   = ExprPtr(new NumExpr(to));
        if (!scale.empty()) g.named["scale"] = ExprPtr(new StrExpr(scale));
        g.named["step"]       = ExprPtr(new NumExpr(namedNum(s, src->named, "step", 1)));
        // `start` va junto con `step`: la retícula ES la marca barrida por el campo,
        // así que tiene que nacer donde nacen las marcas. Sin esto arrancaba en
        // `from` y bastaba un start= fuera de la malla `from + k·step` para dejarla
        // en contrafase con su propio eje (p.ej. step=2 start=1 → marcas en 1,3,5…
        // y líneas en 0,2,4…). En fig2-3/fig6-4 alineaba de casualidad: su start=
        // cae a un número entero de pasos de from.
        if (src->named.count("start"))
          g.named["start"] = ExprPtr(new NumExpr(namedNum(s, src->named, "start", from)));
        g.named["ticks"]      = ExprPtr(new StrExpr("grid"));
        g.named["tick_labels"] = ExprPtr(new NumExpr(0));          // sin rótulos de marca
        g.named["field"]      = ExprPtr(new NumExpr(field));
        g.named["line_width"] = ExprPtr(new NumExpr(0.1));
        g.named["color"]      = ExprPtr(new NumExpr((double)gcol));
        if (!gdash.empty()) g.named["dash"] = ExprPtr(new StrExpr(gdash));
        g.exec(s, mg, out);
        g_evalPos = plotPos;
      };
      if (gridX) emitGrid(xaxis.get(), true,  gcolX, gdX);
      if (gridY) emitGrid(yaxis.get(), false, gcolY, gdY);
    }

    // El `smooth` del contenido se mide en la página (ver PlotScale).
    const PlotScale outerScale = g_plotScale;
    {
      PlotScale ps;
      const double dx = xlog ? std::log10(x1) - std::log10(x0) : x1 - x0;
      const double dy = ylog ? std::log10(y1) - std::log10(y0) : y1 - y0;
      ps.xlog = xlog;  ps.ylog = ylog;
      ps.on = dx != 0 && dy != 0 && bx1 != bx0 && by1 != by0;
      if (ps.on) { ps.kx = (bx1 - bx0)/dx;  ps.ky = (by1 - by0)/dy; }
      g_plotScale = ps;
    }

    if (!xlog && !ylog) {
      // Ruta LINEAL: matriz envolvente datos→box (stretch), como fit de struct. Se
      // ejecuta el contenido dentro del envoltorio OPMPUSH/OPMPOP; los transforms
      // locales §11.1 del cuerpo se cierran antes del OPMPOP (como en FitStmt).
      // Ruta general: hasta structs invocadas dentro funcionan (matrices componen).
      Box w{x0, y0, x1 - x0, y1 - y0};
      Matrix M = FitStmt::fitMatrix(w, bx0, by0, bx1, by1, /*stretch=*/true);
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      { auto t = std::make_unique<Transform>(); t->setOperation(OPMPUSH); t->setMatrix(M); out.push_back(std::move(t)); }
      for (auto &st : content) st->run(s, mg, out);
      popTransforms(countTransforms(content), out);
      { auto t = std::make_unique<Transform>(); t->setOperation(OPMPOP); out.push_back(std::move(t)); }
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    } else {
      // Ruta LOG: mapper puntual. El contenido se ejecuta a una lista temporal (con
      // la bandera de contexto activa → bloquea colocación de structs, cuya matriz
      // de draw-time NO compone con el mapper no afín) y luego se remapean SOLO los
      // PUNTOS de cada item. Radios/anchos/line_width/font son miembros aparte o
      // Attributes → el mapper no los alcanza (invariante físico gratis, Lección 4).
      GraphicsItemList tmp;
      bool prevLogCtx = g_plotLogContext;   // save/restore (soporta plots anidados)
      g_plotLogContext = true;
      std::vector<size_t> hasta;             // dónde acaba en tmp cada sentencia del contenido
      for (auto &st : content) { st->run(s, mg, tmp); hasta.push_back(tmp.size()); }
      g_plotLogContext = prevLogCtx;
      // Acota el estado del contenido (fill/color/line_width/dash) con push/pop, como
      // la ruta lineal lo hace vía el envoltorio de matriz. Sin esto un `fill "black"`
      // del contenido se FUGA a los ejes (que se dibujan después) → en PDF/SVG las
      // líneas del eje salen rellenas sin trazo = invisibles (EPS lo toleraba).
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      bool sawBareTicks = false;
      const SrcPos plotPos = g_evalPos;
      size_t nItem = 0, nSt = 0;
      for (auto &it : tmp) {
        while (nSt < hasta.size() && nItem >= hasta[nSt]) nSt++;
        // Un dato imposible se señala en su sentencia, no en el plot entero.
        g_evalPos = nSt < hasta.size() && content[nSt]->pos.line ? content[nSt]->pos : plotPos;
        nItem++;
        switch (it->getType()) {
          case GI_POLYLINE: case GI_POLYGON: case GI_BEZIER: case GI_DOT:
          case GI_RECTANGLE: case GI_ARC: case GI_CIRCLE: case GI_ELLIPSE:
          case GI_POLYBAR: case GI_CLIP: {
            auto *gp = static_cast<GraphicsItemWithPath *>(it.get());
            Path p = gp->getPath();
            for (point &pt : p) pt = mapPt(pt);
            gp->setPath(std::move(p));
            break;
          }
          case GI_STATE: {                       // ancla de text(): solo GS_PLUMEPOSITION lleva punto
            auto *gs = static_cast<GraphicsState *>(it.get());
            if (gs->getGraphicsStateType() == GS_PLUMEPOSITION)
              gs->setPosition(mapPt(gs->getPosition()));
            break;
          }
          case GI_TICKS:
            // grid()/ticks()/axis() PELADO en el contenido: su path[0] es un VECTOR,
            // no un punto → el mapper lo destruiría. La retícula va con grid= (arg de
            // plot); marcas/ejes con xaxis/yaxis. Se reporta UNA vez (tras el loop) y
            // el item corrupto NO se emite (abajo se salta al volcar).
            sawBareTicks = true;
            break;
          default: break;                        // Attribute/HatchAttr/Transform/glifos: intactos
        }
      }
      g_evalPos = plotPos;
      if (sawBareTicks)
        evalError("plot log: grid()/ticks()/axis() en el contenido corrompe coords; usa grid= o xaxis/yaxis");
      for (auto &it : tmp) {
        if (it->getType() == GI_TICKS) continue;   // no emitir el item corrupto (ya se avisó)
        out.push_back(std::move(it));
      }
      popTransforms(countTransforms(content), out);   // §11.1 del cuerpo (raro en log)
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
    }

    g_plotScale = outerScale;

    // --- frame=: caja completa alrededor del plot (§13.7) --------------------
    // Reusa el `box=` que el plot ya tiene, en vez de obligar a repetir sus cuatro
    // números en un `rectangle` por panel — que es lo que había que hacer antes y
    // se desincroniza en cuanto un panel se mueve. `true` = negro, un color = ese,
    // ausente/`false` = sin marco. Va DESPUÉS del contenido y ANTES de los ejes:
    // las líneas de eje caen sobre el borde de la caja y deben quedar encima.
    {
      auto it = named.find("frame");
      if (it != named.end()) {
        Value fv = it->second->eval(s);
        bool on = true; int fcol = 0x000000;
        if (fv.type == Value::STRING) fcol = colorFromValue(fv);
        else if (fv.numero() == 0.0) on = false;
        else if (fv.numero() != 1.0) fcol = (int)fv.numero();
        if (on) {
          out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
          { auto a = std::make_unique<Attribute>(); a->set(AT_LCOLOR, fcol); out.push_back(std::move(a)); }
          auto pl = std::make_unique<Polyline>(GI_POLYLINE); Path pp;
          pp.push_back(point(bx0, by0)); pp.push_back(point(bx1, by0));
          pp.push_back(point(bx1, by1)); pp.push_back(point(bx0, by1));
          pl->setPath(pp); pl->setClosed(true);        // cierra sin repetir el vértice
          out.push_back(std::move(pl));
          out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
        }
      }
    }

    // --- Ejes: coords exteriores, NO mapeados -------------------------------
    // p1 p2 = borde de la caja; from/to/scale heredados de los args de plot. axis
    // ya sabe log, alinear, centrar título, extend → reuso directo.
    auto setup = [](AxisStmt &ax, double px1, double py1, double px2, double py2,
                    double from, double to, const std::string &scale) {
      ax.coords.clear();
      ax.coords.push_back(ExprPtr(new NumExpr(px1)));
      ax.coords.push_back(ExprPtr(new NumExpr(py1)));
      ax.coords.push_back(ExprPtr(new NumExpr(px2)));
      ax.coords.push_back(ExprPtr(new NumExpr(py2)));
      ax.named["from"] = ExprPtr(new NumExpr(from));
      ax.named["to"]   = ExprPtr(new NumExpr(to));
      if (!scale.empty()) ax.named["scale"] = ExprPtr(new StrExpr(scale));
    };
    // base= (opcional): valor —en unidades de datos del eje PERPENDICULAR— donde
    // cruza este eje. Default = borde de la caja (by0 para x, bx0 para y). Es lo que
    // permite el eje V centrado y el eje x sobre V=0 de las figuras de potenciales
    // (fig4-5); sin él todo eje queda pegado al borde. NO mueve la retícula: el grid
    // barre la caja completa, cruce donde cruce el eje.
    auto baseOf = [&](AxisStmt &ax, double from, double to, double b0, double b1,
                      bool log, double dflt, const char *which) {
      auto it = ax.named.find("base");
      if (it == ax.named.end()) return dflt;
      const SrcPos plotPos = g_evalPos;
      g_evalPos = ax.pos;
      double v = it->second->eval(s).numero();
      if (log && v <= 0) {
        evalError("plot: base= requiere un valor positivo en eje log, en ", which);
        return dflt;
      }
      g_evalPos = plotPos;
      return mapAxis(v, from, to, b0, b1, log);
    };
    // La posición de cada línea de eje se calcula ANTES de dibujarlas porque los
    // `rule` también la necesitan (su `to=` mide desde la línea del eje, y su rótulo
    // cuelga de donde el eje pondría el de esa marca). Sin eje en esa dirección, el
    // borde de la caja: es donde el eje habría caído sin `base=`.
    double yb = xaxis ? baseOf(*xaxis, y0, y1, by0, by1, ylog, by0, "xaxis") : by0;
    double xb = yaxis ? baseOf(*yaxis, x0, x1, bx0, bx1, xlog, bx0, "yaxis") : bx0;
    if (xaxis) { setup(*xaxis, bx0, yb, bx1, yb, x0, x1, xscale); xaxis->run(s, mg, out); }
    if (yaxis) { setup(*yaxis, xb, by0, xb, by1, y0, y1, yscale); yaxis->run(s, mg, out); }

    // --- rule (§13.8): valores notables ---------------------------------------
    // Coords EXTERIORES como los ejes: se resuelven con el mapper del plot (log
    // incluido) y se dibujan ENCIMA del contenido, debajo de la leyenda.
    const SrcPos plotPos = g_evalPos;
    for (auto &r : rules) {
      g_evalPos = r->pos;
      bool hasX = r->named.count("x") != 0, hasY = r->named.count("y") != 0;
      if (hasX == hasY) {
        evalError("rule: requiere exactamente uno de x= o y= (el valor, y de qué eje es hijo)");
        continue;
      }
      std::string la = namedStr(s, r->named, "label_at");
      if (!la.empty() && la != "axis" && la != "legend") {
        evalError("rule: label_at debe ser \"axis\" o \"legend\": ", la);
        continue;
      }
      double v = namedNum(s, r->named, hasX ? "x" : "y", 0);
      bool selfLog = hasX ? xlog : ylog, perpLog = hasX ? ylog : xlog;
      if (selfLog && v <= 0) {
        evalError("rule: en un eje log el valor debe ser positivo");
        continue;
      }
      r->vertical = hasX;
      r->at = hasX ? mapAxis(v, x0, x1, bx0, bx1, xlog) : mapAxis(v, y0, y1, by0, by1, ylog);
      // Extensión: sin `to=`, la caja entera (el axvline de matplotlib). Con `to=`,
      // desde la LÍNEA DEL EJE hasta ese valor — la línea corta de cortesía que va
      // del dato al eje, que es lo que pide una figura de libro.
      double axisLine = hasX ? yb : xb;
      if (r->named.count("to")) {
        double tv = namedNum(s, r->named, "to", 0);
        if (perpLog && tv <= 0) {
          evalError("rule: en un eje log el `to=` debe ser positivo");
          continue;
        }
        r->lo = axisLine;
        r->hi = hasX ? mapAxis(tv, y0, y1, by0, by1, ylog) : mapAxis(tv, x0, x1, bx0, bx1, xlog);
      } else {
        r->lo = hasX ? by0 : bx0;
        r->hi = hasX ? by1 : bx1;
      }
      r->labelAnchor = axisLine;
      AxisStmt *owner = hasX ? xaxis.get() : yaxis.get();
      r->labelGap = owner ? namedNum(s, owner->named, "tick_label_gap", 4.0) : 4.0;
      // El estilo del bloque hasta donde está ESCRITO el rule (§5: una sentencia de
      // estado vale desde donde aparece). Va en su propio push/pop para no filtrarse
      // al rule siguiente, y ANTES del exec del rule, cuyo push interior emite sus
      // argumentos: así `color=` gana sobre el `color` del bloque, que es la
      // precedencia de los dos registros de siempre.
      r->body = &content;
      out.push_back(std::make_unique<GraphicsState>(GS_PUSHSTATE));
      r->emitInherited(s, mg, out);
      r->run(s, mg, out);
      out.push_back(std::make_unique<GraphicsState>(GS_POPSTATE));
      if (la == "legend" && legend) legend->autoRules.push_back(r.get());
    }
    g_evalPos = plotPos;
    if (!legend) {
      for (auto &r : rules)
        if (namedStr(s, r->named, "label_at") == "legend") {
          warn("rule: label_at=\"legend\" pero el plot no tiene legend(...); el rótulo no se dibuja");
          break;
        }
    }
    // Leyenda: ENCIMA de contenido+ejes (última en pintarse), en coords exteriores
    // (la caja física, no mapeada por datos).
    if (legend) {
      legend->boxX0 = bx0; legend->boxY0 = by0; legend->boxX1 = bx1; legend->boxY1 = by1;
      legend->run(s, mg, out);
    }
    // Tablas (§13.10): como la leyenda, coords exteriores y encima del contenido.
    for (auto &t : tables) {
      t->boxX0 = bx0; t->boxY0 = by0; t->boxX1 = bx1; t->boxY1 = by1;
      t->inPlot = true;
      t->run(s, mg, out);
    }
  }
};

// Controles del documento (§18): valores sueltos separados por espacio, sin
// paréntesis ni bloque. max_depth va aquí y no con las sentencias de estado
// porque no es estado gráfico: no se acota por bloque ni se restaura con
// gsave/grestore — es un tope del compilador, como display_size.
static bool isConfig(const std::string &n) {
  return n == "display_size" || n == "world_window" || n == "max_depth";
}
static int configArity(const std::string &n) {
  if (n == "display_size") return 2;
  if (n == "max_depth")    return 1;
  return 4;                                   // world_window
}
// Sentencia de transformación local (§11.1) → operación de matriz, o -1 si no lo es.
static int transformOp(const std::string &n) {
  if (n == "translate") return OPMTL;
  if (n == "rotate")    return OPMRT;
  if (n == "scale")     return OPMSC;
  if (n == "shear")     return OPMSH;
  return -1;
}
// Nombres que como sentencia fijan algo, y que por eso sorprenden como variable.
static bool isSetting(const std::string &n) {
  static const char *estado[] = {
    "color", "fill", "line_width", "dash", "cap", "join", "hatch", "hatch_gap", "gradient",
    "gradient_angle", "outlinefill", "font", "font_size", "align", "valign",
  };
  for (const char *e : estado) if (n == e) return true;
  return isConfig(n) || transformOp(n) != -1;
}
static bool isPrim(const std::string &n) {
  return n == "polyline" || n == "polygon" || n == "circle" || n == "rectangle" ||
         n == "dot" || n == "marker" || n == "arc" || n == "ellipse" || n == "bezier" ||
         n == "polybar" || n == "brace" || n == "smooth";   // smooth: primitiva §9.2 Y expresión de path (como sine)
}
// `pi`, `true` y `false` los resuelve IdentExpr ANTES de mirar las variables
// (include/ast.h), así que ligarlos no tenía efecto: `pi = 3` compilaba y `pi` seguía
// valiendo 3.14159, sin una palabra (hallado 2026-11-25). Lo mismo con la variable de un
// for o el parámetro de una struct. Se señala el nombre. (Los paths, `&pi`, viven en
// otro espacio de nombres y no chocan.)
static void rejectConstantName(int line, int col, const std::string &n, const char *what) {
  if (n != "pi" && n != "true" && n != "false") return;
  std::fprintf(stderr, "Error de sintaxis en %s: '%s' es una constante del lenguaje y no "
               "se puede usar como %s: se ignoraría y '%s' seguiría valiendo lo de siempre. "
               "Usa otro nombre.\n", lugar(line, col).c_str(), n.c_str(), what, n.c_str());
  std::exit(1);
}

// Nombres que parseStatement despacha ANTES de llegar a parseInvoke: una struct que se
// llame así no se puede invocar nunca —el comando gana siempre—, y sin este control
// `struct circle(r) {…}` + `circle(r=4) {…}` dibujaba un círculo sin decir nada.
// ⚠️ Tiene que seguir a parseStatement: un comando nuevo despachado por nombre antes
// de la invocación va también aquí. Los transforms (`rotate`…) NO: seguidos de '('
// caen en parseInvoke, así que una struct con ese nombre sí se puede invocar.
static bool shadowsStruct(const std::string &n) {
  static const char *const kCmds[] = {
    "path", "repeat", "fit", "place", "sine", "text", "numbers", "ticks", "compound", "clip",
    "axis", "view3d", "plane3d", "plot", "table", "grid", "exit", "rule", "row",
  };
  if (isConfig(n) || isPrim(n)) return true;
  for (const char *c : kCmds) if (n == c) return true;
  return false;
}

// Las funciones que ya trae el lenguaje: `sin(x) = …` cambiaría figuras a escondidas.
// Tiene que seguir a CallExpr::eval y a parseAtom.
bool esFuncionDelLenguaje(const std::string &n) {
  static const std::set<std::string> f = {
    "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "deg", "rad", "sqrt", "abs", "min", "max",
    "exp", "ln", "mod", "xyz", "rotate", "scale", "translate", "shear", "length", "len", "str", "gray",
    "path_width", "path_x_min_at_y", "path_x_max_at_y", "point_at", "angle_at",
    "transpose", "flip_x", "flip_y", "reverse", "concat", "sample",
  };
  return f.count(n) > 0;
}

// `f(x, y) = …`: un nombre, una lista de nombres entre paréntesis y `=`. Una invocación de
// struct nunca lleva `=` tras el paréntesis, así que mirar adelante basta. Se reconoce
// también con el paréntesis separado o vacío, para decir qué sobra o qué falta.
static bool esDefFuncion(const Lexer &lx) {
  if (lx.peek().type != T_IDENTIFIER || lx.peek(1).type != T_LPAREN) return false;
  int k = 2;
  if (lx.peek(k).type != T_RPAREN)
    for (;; k++) {
      if (lx.peek(k).type == T_AMP) k++;
      if (lx.peek(k++).type != T_IDENTIFIER) return false;
      if (lx.peek(k).type != T_COMMA) break;
    }
  return lx.peek(k).type == T_RPAREN && lx.peek(k+1).type == T_ASSIGN;
}

[[noreturn]] static void errorFuncion(const Tok &t, const std::string &m) {
  std::fprintf(stderr, "Error de sintaxis en %s: %s\n", lugar(t.line, t.col).c_str(), m.c_str());
  std::exit(1);
}

static StmtPtr parseBlock(Lexer &, const char *bodyOf = nullptr);   // adelantadas (mutuamente recursivas)
static StmtPtr parseStructDef(Lexer &);
static StmtPtr parseFor(Lexer &);
static StmtPtr parseIf(Lexer &);
static StmtPtr parseRepeat(Lexer &);
static StmtPtr parseFit(Lexer &);
static StmtPtr parsePlace(Lexer &);
static StmtPtr parseSine(Lexer &);
static StmtPtr parsePlot(Lexer &);
static std::unique_ptr<TableStmt> parseTableBody(Lexer &);   // §13.10 (también suelta)
static StmtPtr parseInclude(Lexer &);
static StmtPtr parseInvoke(Lexer &, const std::string &);
static StmtPtr parsePathDecl(Lexer &, const std::string &, bool suma);   // p = …, p += …
static PathExprPtr parsePathExpr(Lexer &);   // álgebra de paths (§9)
static void parseSineArgs(Lexer &, std::map<std::string, ExprPtr> &,
                          std::vector<ExprPtr> &);   // `(args) { base }` de sine

// Un nombre de atributo puede coincidir con una palabra de control: `to`/`step`
// son keywords (for i = a to b) pero también nombres nombrados (arc(from=, to=)).
// Dentro de (…) se desambigua por contexto: keyword seguida de '=' = nombre.
// ¿El punto actual empieza un PathExpr (§9)? Una referencia `&nombre` o una op de
// path (`transpose`/`flip_x`/`flip_y`/`concat`). Sirve para bifurcar polyline/fit
// entre su forma clásica y la de álgebra de paths.
static bool startsPathExpr(const Lexer &lx, int k = 0) {
  int tt = lx.peek(k).type;
  if (tt == T_AMP) return true;
  if (tt == T_IDENTIFIER && lx.peek(k+1).type != T_ASSIGN) {  // `sine=` sería arg nombrado
    const std::string &n = lx.peek(k).str;
    if (n == "transpose" || n == "flip_x" || n == "flip_y" || n == "reverse" ||
        n == "concat" || n == "sine" || n == "smooth" || n == "sample") return true;
    // Una variable puede llamarse así: solo es un contorno si trae su '(' o su '{'.
    if (n == "circle" || n == "ellipse" || n == "rectangle")
      return lx.peek(k+1).type == T_LPAREN ||
             (n == "rectangle" && lx.peek(k+1).type == T_LBRACE);
    // `rotate(&p, 30)` es un trayecto; `rotate(A, 30)`, un punto; `rotate(30)`, el valor de
    // transform=. Lo decide lo que lleva dentro.
    if (transformOp(n) >= 0 && lx.peek(k+1).type == T_LPAREN)
      return lx.peek(k+2).type == T_LBRACE || startsPathExpr(lx, k+2);
  }
  return false;
}

// Lo mismo entre coordenadas, donde un nombre puede ser también una variable: `reverse (2)`
// son dos valores y `reverse(&p)` una operación, la regla de siempre para las llamadas.
static bool abreTrayecto(const Lexer &lx, bool pegado) {
  if (!startsPathExpr(lx)) return false;
  if (lx.peek().type == T_AMP) return true;
  if (lx.peek(1).type == T_LBRACE) return lx.peek().str == "smooth" || lx.peek().str == "rectangle";
  return lx.peek(1).type == T_LPAREN && (!pegado || lx.peek(1).glued);
}
static ExprPtr parseTrayectoCoord(Lexer &lx) {
  return ExprPtr(new TrayectoExpr(parsePathExpr(lx)));
}

static bool attrNameHere(const Lexer &lx, std::string &out) {
  int tt = lx.peek().type;
  if (lx.peek(1).type != T_ASSIGN) return false;
  if (tt == T_IDENTIFIER) { out = lx.peek().str; return true; }
  if (tt == T_TO)   { out = "to";   return true; }
  if (tt == T_STEP) { out = "step"; return true; }
  return false;
}

// Lista de args ( … ): posicionales (Expression) y nombrados (nombre = Expression).
// Asume que '(' ya se consumió; consume hasta ')'.
// `maxPos`: cuántos posicionales sabe leer `quien`; los de más se evaluaban y se perdían
// (`grid(1, 1)` no dibujaba retícula). -1 = lo valida quien llama, al ejecutar.
static void parseArgList(Lexer &lx, std::vector<ExprPtr> &pos,
                         std::map<std::string, ExprPtr> &named,
                         const char *quien = "", int maxPos = -1) {
  if (lx.peek().type != T_RPAREN) {
    do {
      std::string k;
      if (attrNameHere(lx, k)) {
        if (named.count(k)) {
          std::fprintf(stderr, "Error de sintaxis en %s: `%s=` está dos veces\n",
                       lugar(lx.peek().line, lx.peek().col).c_str(), k.c_str());
          std::exit(1);
        }
        lx.next(); lx.next();                 // nombre y '='
        named[k] = ExprPtr(new ArgExpr(k, parseExpression(lx)));
      } else {
        if (maxPos >= 0 && (int)pos.size() >= maxPos) {
          std::fprintf(stderr, "Error de sintaxis en %s: sobra un valor sin nombre en %s; %s\n",
                       lugar(lx.peek().line, lx.peek().col).c_str(), quien,
                       maxPos == 0 ? "todos sus argumentos van con nombre (nombre=valor)"
                                   : "solo el primero va sin nombre");
          std::exit(1);
        }
        pos.push_back(parseExpression(lx));
      }
    } while (lx.accept(T_COMMA));
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
}
static void parseNamedArgs(Lexer &lx, std::map<std::string, ExprPtr> &named, const char *quien) {
  std::vector<ExprPtr> ninguno;
  parseArgList(lx, ninguno, named, quien, 0);
}

// Lista de args mixta (§8.x): como parseArgList, pero cada arg es Expression O
// PathExpr (nunca ambos, ver `Arg`) — solo la usan la invocación de struct
// (InvokeStmt) y la invocación interior de fit (§10.2), que son las únicas
// formas que aceptan un parámetro &path.
static void parseMixedArgList(Lexer &lx, std::vector<Arg> &pos,
                              std::map<std::string, Arg> &named) {
  if (lx.peek().type != T_RPAREN) {
    do {
      std::string k;
      bool isNamed = attrNameHere(lx, k);
      if (isNamed) { lx.next(); lx.next(); }      // nombre y '='
      Arg a;
      if (startsPathExpr(lx)) a.p = parsePathExpr(lx);
      else                    a.e = parseExpression(lx);
      if (isNamed) named[k] = std::move(a);
      else         pos.push_back(std::move(a));
    } while (lx.accept(T_COMMA));
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
}

// Una primitiva o un text SIN coordenadas (sin bloque, o con `{ }` vacío) compilaba con
// exit 0 y no dibujaba nada: `circle(4)`, `text("hola")`. V3 no tiene posición de pluma
// de la que tomar el punto (§12, descartada 2026-11-25), así que es un error. Se señala
// al NOMBRE, que es donde empieza la sentencia incompleta. Pasar de error a válido es
// compatible si algún día hiciera falta; lo contrario cambiaría figuras en silencio.
// El bloque BAJADO a la línea siguiente (`rectangle(fill="red")` + `{ 0 0 4 3 }` abajo)
// tiene su propio diagnóstico, más preciso, en parseBlock («este '{' abre un bloque de
// ámbito»). Si lo que sigue, saltando renglones, es un '{', se le cede el paso.
static bool braceOnNextLines(const Lexer &lx) {
  int k = 0;
  while (lx.peek(k).type == T_NEWLINE) k++;
  return k > 0 && lx.peek(k).type == T_LBRACE;
}

[[noreturn]] static void missingCoords(int line, int col, const std::string &name, bool hadBlock) {
  std::string hint;
  if (name == "text")           hint = "text(\"…\") { x y }";
  else if (name == "rectangle") hint = "rectangle { x1 y1  x2 y2 }, o rectangle(w=, h=, at=)";
  else                          hint = name + "(…) { x y … }, o un trayecto: " + name + "(&p)";
  std::fprintf(stderr, "Error de sintaxis en %s: '%s' %s, así que no dibujaría nada. "
               "Forma: %s\n", lugar(line, col).c_str(), name.c_str(),
               hadBlock ? "tiene el bloque de coordenadas vacío" : "no tiene bloque de coordenadas",
               hint.c_str());
  std::exit(1);
}

static StmtPtr parseStatementBody(Lexer &lx);

// Posición del token que el parser tiene delante, para anotarla en el AST.
static SrcPos posAqui(const Lexer &lx) {
  return SrcPos{yyarchivo, lx.peek().line, lx.peek().col};
}

// Toda sentencia sale de aquí con la posición donde empieza (la usa Stmt::run).
static StmtPtr parseStatement(Lexer &lx) {
  const SrcPos pos = posAqui(lx);
  StmtPtr st = parseStatementBody(lx);
  if (st) st->pos = pos;
  return st;
}

static StmtPtr parseStatementBody(Lexer &lx) {
  const Tok &t = lx.peek();
  if (t.type == T_LBRACE) return parseBlock(lx);      // bloque anónimo (§7.1)
  if (t.type == T_STRUCT) return parseStructDef(lx);  // struct Nombre(...) { … }
  if (t.type == T_FOR)    return parseFor(lx);        // for v = a to b [step s] { … }
  if (t.type == T_IF)     return parseIf(lx);         // if cond { … } [else { … }]
  if (t.type == T_INCLUDE) return parseInclude(lx);   // include "archivo.mg" (§15)
  if (t.type == T_SEMICOLON) {
    // `;` es el comentario de Lisp y de los ensambladores, y el fin de sentencia de
    // C. En MG solo corta subtrayectos dentro de un bloque de coordenadas, así que
    // al inicio de una sentencia no tiene lectura: se dicen las dos salidas.
    std::fprintf(stderr, "Error de sintaxis en %s: ';' solo separa subtrayectos dentro de "
                 "un bloque de coordenadas; las sentencias terminan con el fin de línea, y "
                 "los comentarios empiezan con '%%'\n", lugar(t.line, t.col).c_str());
    std::exit(1);
  }
  if (t.type != T_IDENTIFIER) parseError(lx, "un comando, asignación, struct o '{'");
  if (esDefFuncion(lx))
    errorFuncion(t, "la función `" + t.str + "` se define fuera de structs, lazos y bloques, antes de usarla");
  std::string name = t.str;
  const int nameLine = t.line, nameCol = t.col;   // para señalar AL NOMBRE, no a lo que le sigue

  if (lx.peek(1).type == T_PLUSASSIGN) {      // ID += <PathExpr>: acumular (§9)
    rejectConstantName(nameLine, nameCol, name, "trayecto");
    lx.next(); lx.next();
    if (lx.peek().type != T_LBRACE && !startsPathExpr(lx)) {
      std::fprintf(stderr, "Error de sintaxis en %s: `+=` añade puntos a un trayecto, %s += { x y }; "
                   "un número se suma con %s = %s + …\n", lugar(nameLine, nameCol).c_str(),
                   name.c_str(), name.c_str(), name.c_str());
      std::exit(1);
    }
    return parsePathDecl(lx, name, true);
  }
  if (lx.peek(1).type == T_ASSIGN) {          // asignación: ID = Expr, o ID = <PathExpr>
    rejectConstantName(nameLine, nameCol, name, "variable");
    lx.next(); lx.next();
    bool alReves = false;                       // rotate(30, &p): que lo diga parsePathExpr
    if (lx.peek().type == T_IDENTIFIER && transformOp(lx.peek().str) >= 0 && lx.peek(1).type == T_LPAREN)
      for (int k = 2, hondo = 1; hondo > 0 && lx.peek(k).type != T_EOF; k++) {
        const int tt = lx.peek(k).type;
        if (tt == T_LPAREN) hondo++;
        else if (tt == T_RPAREN) hondo--;
        else if (tt == T_AMP && hondo == 1) alReves = true;
      }
    if (alReves || lx.peek().type == T_AMP || lx.peek().type == T_LBRACE ||
        (startsPathExpr(lx) && (lx.peek(1).type == T_LPAREN || lx.peek(1).type == T_LBRACE)))
      return parsePathDecl(lx, name, false);    // el lado derecho dice que es un trayecto
    if (isSetting(name)) {
      // El arreglo se muestra entero si el valor es un literal suelto; si no, «…».
      const Tok &v = lx.peek();
      const int sig = lx.peek(1).type;
      const bool solo = sig == T_NEWLINE || sig == T_EOF || sig == T_RBRACE;
      std::string valor = "…";
      if (configArity(name) == 1 || !isConfig(name)) {
        if (solo && v.type == T_STRING) valor = "\"" + v.str + "\"";
        if (solo && v.type == T_NUMBER) {
          char b[64]; std::snprintf(b, sizeof b, "%g", v.num); valor = b;
        }
      }
      g_asignaEstado.push_back({SrcPos{yyarchivo, nameLine, nameCol}, name, valor});
    }
    auto st = std::make_unique<AssignStmt>();
    st->name = name;
    st->val = parseExpression(lx);
    return st;
  }
  lx.next();                                   // consume el nombre del comando

  if (name == "path") {                        // `path p = …`, la forma anterior a 3.2: avisa
    if (lx.peek().type != T_IDENTIFIER) parseError(lx, "el nombre del trayecto");
    if (!g_conPath++) g_conPathPos = SrcPos{yyarchivo, nameLine, nameCol};
    const std::string pname = lx.peek().str;
    rejectConstantName(lx.peek().line, lx.peek().col, pname, "trayecto");
    lx.next();
    const bool suma = lx.accept(T_PLUSASSIGN);
    if (!suma && !lx.accept(T_ASSIGN)) parseError(lx, "'=' o '+=' tras el nombre del trayecto");
    if (!suma) return parsePathDecl(lx, pname, false);
    auto st = parsePathDecl(lx, pname, true);
    static_cast<PathAppendStmt *>(st.get())->siembra = true;
    return st;
  }
  if (isConfig(name)) {
    auto st = std::make_unique<ConfigStmt>();
    st->which = name;
    int n = configArity(name);
    for (int i = 0; i < n; i++) st->args.push_back(parseSpaced(lx));   // valores por espacio
    std::string k;                              // world_window ... stretch=true (§13.7)
    if (attrNameHere(lx, k) && k == "stretch") { lx.next(); lx.next(); st->stretchE = parseExpression(lx); }
    return st;
  }
  if (isPrim(name)) {
    auto st = std::make_unique<PrimStmt>();
    st->name = name;
    if (lx.accept(T_LPAREN)) {
      if (startsPathExpr(lx)) {                 // polyline(<PathExpr>): álgebra §9
        st->pathArg = parsePathExpr(lx);
        // De dónde sale el path y CÓMO SE DIBUJA son cosas ortogonales, así que tras
        // la expresión se admiten los mismos args nombrados que en la forma con
        // bloque: `polybar(&hist, width=w, fill=…)`, `polyline(&p, color="red")`.
        // Antes se exigía ')' aquí mismo, lo que obligaba a envolver el path en un
        // bloque solo para poder darle estilo (o a rodearlo con sentencias de estado).
        if (lx.accept(T_COMMA)) parseArgList(lx, st->pos, st->named);
        else if (!lx.accept(T_RPAREN)) parseError(lx, "')' o ',' tras la expresión de path");
      } else {
        parseArgList(lx, st->pos, st->named);   // args (Expression)
      }
    }
    bool hadBlock = false;
    if (lx.accept(T_LBRACE)) {                  // { coords }  (Term; ';' abre subtrayecto §4; newline se salta)
      hadBlock = true;
      while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
        if (lx.accept(T_SEMICOLON)) { st->breaks.push_back(st->coords.size()); continue; }
        if (lx.accept(T_NEWLINE)) continue;
        st->coords.push_back(parseCoord(lx));
      }
      // allowsPoints=true: una coordenada puede ser un punto [x,y] (point_at, un
      // literal [a,b] o una variable-punto). La paridad se valida en eval-time
      // (coordsToPath). bezier NO acepta puntos: sus controles son escalares y el
      // conteo 3k+1 se sigue validando en parse-time.
      checkCoordPairs(lx, name, st->coords, st->breaks, /*allowsPoints=*/name != "bezier" || llevaTrayecto(st->coords));
      // Con un &trayecto no se sabe aún cuántos puntos son: el conteo pasa a exec.
      if (name == "bezier" && !llevaTrayecto(st->coords)) checkBezierControlCount(lx, st->coords, st->breaks);
      if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
    }
    // Sin trayecto ni coordenadas no hay nada que dibujar. La única forma legítima así
    // es rectangle(w=, h=, at=), que lleva su posición en los argumentos (§4.4).
    bool atForm = name == "rectangle" &&
                  (st->named.count("w") || st->named.count("h") || st->named.count("at"));
    if (!st->pathArg && st->coords.empty() && !atForm && (hadBlock || !braceOnNextLines(lx)))
      missingCoords(nameLine, nameCol, name, hadBlock);
    return st;
  }
  if (name == "repeat") return parseRepeat(lx);   // repeat(Struct, count=…, …) (§17)
  if (name == "fit")    return parseFit(lx);      // fit(Struct[, stretch=]) { rect } (§10.2)
  if (name == "place")  return parsePlace(lx);    // place(Struct, …) { locus } (§10.1)
  if (name == "sine")   return parseSine(lx);     // sine(half_cycles=, …) { base } (§4.13)
  if (name == "text") {                       // text("s") { coords }  (§4.8)
    auto st = std::make_unique<TextStmt>();
    if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras text");
    std::vector<ExprPtr> pos;
    parseArgList(lx, pos, st->named, "text", 1);   // 1er posicional = contenido; resto nombrado
    if (pos.empty()) parseError(lx, "el contenido del texto");
    st->content = std::move(pos[0]);
    if (lx.accept(T_LBRACE)) {
      while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
        if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
        st->coords.push_back(parseCoord(lx));
      }
      // allowsPoints=true: una coordenada puede ser un punto [x,y] (xyz, point_at),
      // que vale por dos siendo un término, así que la paridad se difiere al
      // eval-time de TextStmt, que sí conoce el tipo.
      checkCoordPairs(lx, "text", st->coords, {});
      if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
      if (st->coords.empty()) missingCoords(nameLine, nameCol, "text", true);
    } else if (!braceOnNextLines(lx)) {
      missingCoords(nameLine, nameCol, "text", false);
    }
    return st;
  }
  if (name == "numbers") {                    // numbers(from=, by=, count=, …) (§13.2)
    auto st = std::make_unique<NumbersStmt>();
    if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras numbers");
    parseNamedArgs(lx, st->named, "numbers");
    return st;
  }
  if (name == "ticks") {                       // ticks(count, mark=, at=, advance=) (§13.1)
    auto st = std::make_unique<TicksStmt>();
    if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras ticks");
    parseArgList(lx, st->pos, st->named, "ticks", 1);
    return st;
  }
  if (name == "clip") {                        // clip(<PathExpr>) { sentencias } (§4.15)
    auto mal = [&](const char *falta) {
      std::fprintf(stderr, "Error de sintaxis en %s: a clip le falta %s. Forma: clip(&p) { … }, o "
                   "clip(circle(r) { x y }) { … }\n", lugar(nameLine, nameCol).c_str(), falta);
      std::exit(1);
    };
    auto st = std::make_unique<ClipStmt>();
    if (!lx.accept(T_LPAREN) || (!startsPathExpr(lx) && lx.peek().type != T_LBRACE))
      mal("el trayecto que recorta");
    st->shape = parsePathExpr(lx);
    if (lx.peek().type == T_COMMA)
      parseError(lx, "')': clip solo lleva el trayecto; el contorno no se dibuja, y si lo quieres va "
                     "aparte, polyline(&p)");
    if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
    if (lx.peek().type != T_LBRACE) mal("el bloque con lo que se recorta, en la misma línea");
    st->body = parseBlock(lx);
    return st;
  }
  if (name == "compound") {                    // compound(…) { sub-primitivas } (§9.4)
    auto st = std::make_unique<CompoundStmt>();
    if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "compound");
    if (lx.accept(T_LBRACE)) {
      while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
        if (lx.accept(T_NEWLINE)) continue;
        st->body.push_back(parseStatement(lx));
      }
      if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
    }
    return st;
  }
  if (name == "axis") {                        // axis(from=, to=, step=, …) { p1 p2 } (§13.5)
    auto st = std::make_unique<AxisStmt>();
    if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "axis");
    if (lx.accept(T_LBRACE)) {
      while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
        if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
        st->coords.push_back(parseCoord(lx));
      }
      if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
    }
    return st;
  }
  // Cámara y planos de la escena (plan_pseudo3d.md §4). Los dos llevan solo args
  // nombrados entre paréntesis y NO llevan bloque de coordenadas: `view3d` fija
  // estado y `plane3d` empuja una matriz; lo que se dibuje va después.
  if (name == "view3d") {
    auto st = std::make_unique<View3dStmt>();
    if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "view3d");
    return st;
  }
  if (name == "plane3d") {
    auto st = std::make_unique<Plane3dStmt>();
    if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "plane3d");
    return st;
  }
  if (name == "plot") return parsePlot(lx);    // plot(x=, y=, box=, …) { contenido + xaxis/yaxis } (§13.7)
  // table (§13.10) NO es hija exclusiva de plot: fuera de él se posiciona con at=(x,y).
  // (Dentro, parsePlot la intercepta antes de llegar aquí, para anclarla a su caja.)
  if (name == "table") return parseTableBody(lx);
  if (name == "grid") {                        // grid(xstep=, ystep=, …) { rect } (§13.6)
    auto st = std::make_unique<GridStmt>();
    if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "grid");
    if (lx.accept(T_LBRACE)) {
      while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
        if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
        st->coords.push_back(parseCoord(lx));
      }
      if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
    }
    return st;
  }
  // Transformación local como sentencia (§11.1): translate/rotate/scale/shear sin
  // paréntesis, args por espacio hasta fin de línea. Con paréntesis sería el
  // constructor de valor de transform= (§17), que no aparece en posición de sentencia.
  int top = transformOp(name);
  const bool daTrayecto = lx.peek().type == T_LPAREN &&
      (lx.peek(1).type == T_AMP || lx.peek(1).type == T_LBRACE) &&
      (top >= 0 || name == "reverse" || name == "flip_x" || name == "flip_y" ||
       name == "transpose" || name == "concat" || name == "sample");
  if (daTrayecto || (top >= 0 && lx.peek().type == T_LPAREN)) {
    std::fprintf(stderr, daTrayecto
                   ? "Error de sintaxis en %s: `%s(…)` da un trayecto nuevo, que hay que guardar o dibujar: "
                     "q = %s(…), o polyline(%s(…))\n"
                   : "Error de sintaxis en %s: la sentencia `%s` va sin paréntesis ni comas: %s 2; con "
                     "paréntesis es el valor de transform=, transform=%s(2)\n",
                 lugar(nameLine, nameCol).c_str(), name.c_str(), name.c_str(), name.c_str());
    std::exit(1);
  }
  if (top >= 0) {
    auto st = std::make_unique<TransformStmt>();
    st->mop = top;
    // Aridad FIJA (no "hasta newline"): la spec §11.1 permite varias sentencias
    // por línea (`translate 5 5  rotate 30  Flecha(...)`), así que cada transform
    // consume solo sus argumentos. scale: 1, con 2º opcional si sigue un número.
    if (top == OPMSC) {
      // `scale` es el único transform de aridad VARIABLE (1 = uniforme, 2 = por eje),
      // y eso choca de frente con «varias sentencias por línea»: en `scale s  Flecha()`
      // o `scale s  color "red"`, lo que sigue es OTRA sentencia, no el factor en y.
      // Un identificador suelto NO se puede desambiguar ahí —cualquier nombre puede
      // ser un comando o una struct—, así que la regla es sintáctica:
      //   - número o '-': segundo factor (como siempre).
      //   - '(' : segundo factor. Es INEQUÍVOCO porque ninguna sentencia empieza con
      //     '(' → `scale sx (sy)` es la forma de dar dos factores con variables.
      //   - identificador: NO se toma. Antes se descartaba en silencio y el escalado
      //     quedaba uniforme con el primer factor (bug de 2026-07-22).
      st->args.push_back(parseSpaced(lx));
      int t = lx.peek().type;
      bool second = (t == T_NUMBER || t == T_MINUS || t == T_LPAREN);
      if (!second && t == T_IDENTIFIER) {
        // Un identificador seguido de FIN DE SENTENCIA no puede SER una sentencia: las
        // de estado piden argumento y una invocación pide '('. Luego se escribió como
        // segundo factor, y se toma. La deducción es lo que permite `scale sx sy` sin
        // romper `scale s  color "red"` ni `scale s  Flecha()`, donde lo que sigue NO
        // termina ahí.
        int after = lx.peek(1).type;
        bool endsStmt = (after == T_NEWLINE || after == T_SEMICOLON ||
                         after == T_RBRACE  || after == T_EOF);
        // `outlinefill` es la ÚNICA sentencia de estado de cero argumentos (§4.11), o
        // sea el único identificador que legítimamente aparece solo y termina ahí.
        second = endsStmt && lx.peek().str != "outlinefill";
      }
      if (second) st->args.push_back(parseSpaced(lx));
    } else {
      int arity = (top == OPMRT) ? 1 : 2;      // rotate=1; translate/shear=2
      for (int i = 0; i < arity; i++) st->args.push_back(parseSpaced(lx));
    }
    return st;
  }

  // `rule` (§13.8) es hijo del plot y solo parsePlot lo intercepta; suelto caería en
  // parseInvoke y fallaría como "struct no definida", que no dice nada del problema.
  // Mensaje directo (no parseError) por lo mismo que la rama de `polylnie` de abajo:
  // la plantilla "se esperaba X, pero se encontró Y" no aplica a una frase completa,
  // y hay que señalar al NOMBRE, no al '(' que le sigue.
  // `exit` (§18) lo consume parseProgram, que es el nivel de archivo. Si llega aquí
  // es que está ANIDADO, y eso no puede funcionar: es un control de PARSE-TIME, así
  // que dentro de un `if` cortaría el archivo siempre —la condición se evalúa
  // después— y dentro de un bloque o un struct dejaría las llaves sin cerrar.
  if (name == "exit") {
    std::fprintf(stderr, "Error de sintaxis en %s: 'exit' solo va al nivel superior "
                 "del archivo (§18). Es un control de parse-time: dentro de un if no "
                 "sería condicional, y dentro de un bloque dejaría las llaves abiertas.\n",
                 lugar(nameLine, nameCol).c_str());
    std::exit(1);
  }
  if (name == "rule") {
    std::fprintf(stderr, "Error de sintaxis en %s: 'rule' solo es válido dentro de "
                 "un plot { } (es hijo del plot, §13.8)\n", lugar(nameLine, nameCol).c_str());
    std::exit(1);
  }
  // `row` (§13.10) solo existe dentro de table { }; suelto caeria en parseInvoke y
  // fallaria como "struct no definida", que no dice nada del problema real.
  if (name == "row") {
    std::fprintf(stderr, "Error de sintaxis en %s: 'row' solo es válido dentro de "
                 "un table { } (§13.10)\n", lugar(nameLine, nameCol).c_str());
    std::exit(1);
  }

  if (lx.peek().type == T_LPAREN) return parseInvoke(lx, name);   // invocación: Nombre( … )

  // Resto: sentencia de estado (color, line_width, …). ARIDAD ACOTADA por nombre
  // (antes leía "hasta T_NEWLINE", lo que se tragaba una sentencia escrita en el
  // mismo renglón: `line_width 0.5  P()` → P() era arg de line_width). Así varias
  // sentencias por línea funcionan, igual que translate/rotate (§11.1). Casi todas
  // toman 1 arg; `hatch` 1-2 (ángulo/estilo + paso opcional); `outlinefill` 0-1.
  auto st = std::make_unique<StateStmt>();
  st->name = name;
  auto parseArg = [&](SArg &a) {
    if (lx.peek().type == T_STRING) { a.isStr = true; a.str = lx.next().str; }
    else                            { a.isStr = false; a.num = parseSpaced(lx); }
  };
  if (name == "outlinefill") {
    // 0 o 1: bare = on; también `outlinefill true|false` (bareword → cadena) o un
    // número/cadena. Un identificador que NO sea true/false se deja como la
    // siguiente sentencia (no se consume).
    int t = lx.peek().type;
    if (t == T_IDENTIFIER && (lx.peek().str == "true" || lx.peek().str == "false")) {
      SArg a; a.isStr = true; a.str = lx.next().str; st->args.push_back(std::move(a));
    } else if (t == T_NUMBER || t == T_MINUS || t == T_STRING) {
      SArg a; parseArg(a); st->args.push_back(std::move(a));
    }
  } else {
    // Un '{' NO puede ser el argumento de una sentencia de estado (todas toman
    // número o cadena), así que el identificador no era un comando: el caso
    // típico es una PRIMITIVA MAL ESCRITA, `polylnie { … }`. Sin esta rama el
    // error señalaba al '{' pidiendo "una expresión" y no nombraba nunca la
    // palabra, que es lo único que hay que corregir. Se apunta a la posición del
    // NOMBRE, no a la del '{'. `outlinefill { … }` sí es legítimo (0 args +
    // bloque), por eso la comprobación vive en esta rama y no antes.
    if (lx.peek().type == T_LBRACE) {
      std::fprintf(stderr, "Error de sintaxis en %s: '%s' no es un comando conocido "
                   "(¿primitiva mal escrita?)\n", lugar(nameLine, nameCol).c_str(), name.c_str());
      std::exit(1);
    }
    SArg a; parseArg(a); st->args.push_back(std::move(a));           // 1er arg (obligatorio)
    if ((name == "hatch" || name == "gradient") &&
        (lx.peek().type == T_NUMBER || lx.peek().type == T_MINUS)) {
      SArg g; parseArg(g); st->args.push_back(std::move(g));         // paso / ángulo opcional
    }
  }
  return st;
}

// bodyOf: null = bloque de ámbito suelto (§7.1); "for"/"if" = cuerpo de ese
// constructo. Solo cambia el diagnóstico de abajo, que en un cuerpo tiene otra causa.
static StmtPtr parsePathDecl(Lexer &lx, const std::string &name, bool suma) {
  if (suma) {
    auto st = std::make_unique<PathAppendStmt>();
    st->name = name;
    st->expr = parsePathExpr(lx);
    return st;
  }
  auto st = std::make_unique<PathDeclStmt>();
  st->name = name;
  st->expr = parsePathExpr(lx);
  return st;
}

static StmtPtr parseBlock(Lexer &lx, const char *bodyOf) {
  const Tok &brace = lx.peek();              // el '{', para señalarlo si resulta ser el error
  lx.next();                                 // consume '{'

  // Un '{' que ARRANCA una sentencia es el bloque de ámbito de §7.1, así que su
  // contenido son sentencias — y ninguna sentencia empieza por un número. Si aquí
  // hay uno, casi siempre es un bloque de COORDENADAS que se quedó huérfano al
  // bajarlo a la línea siguiente:
  //
  //     rectangle(fill="red")
  //         { 0 0  4 3 }        <- el '{' tiene que ir arriba, tras el ')'
  //
  // Sin esta rama el error salía del parseStatement de adentro y decía «se esperaba
  // un comando… pero se encontró el número 0» señalando la primera coordenada: cierto,
  // pero nombra el síntoma y no la causa, y no menciona la línea que hay que juntar.
  // Es el mismo defecto (y el mismo remedio) que la rama de «no es un comando conocido
  // (¿primitiva mal escrita?)» de parseStateStmt.
  //
  // Vive AQUÍ y no en la rama de PrimStmt porque así vale para todas las formas con
  // bloque —`text`, `place`, `fit`, `sine`, `compound`— con una sola implementación.
  //
  // En el cuerpo de un `for` o un `if` la primera línea vale igual (tampoco puede
  // empezar una sentencia con un número) pero la CAUSA es otra —querer generar
  // coordenadas con un lazo—, así que la segunda línea cambia: juntar las líneas no
  // arreglaría nada ahí.
  if (lx.peek().type == T_NUMBER ||
      (lx.peek().type == T_MINUS && lx.peek(1).type == T_NUMBER)) {
    // La línea de la sentencia anterior: se busca hacia atrás saltando los saltos de
    // línea. Es lo que hay que juntar con este '{', y darla ahorra buscarla.
    int prevLine = 0;
    for (size_t i = lx.pos; i-- > 0; ) {
      if (lx.toks[i].type == T_LBRACE || lx.toks[i].type == T_NEWLINE) continue;
      prevLine = lx.toks[i].line;
      break;
    }
    std::fprintf(stderr,
        "Error de sintaxis en %s: este '{' abre un bloque de ámbito y su contenido "
        "son sentencias, pero empieza con un número.\n", lugar(brace.line, brace.col).c_str());
    if (bodyOf)
      std::fprintf(stderr,
          "        El cuerpo de un '%s' lleva sentencias, no coordenadas. Para generar "
          "puntos con un lazo, acumúlalos en un trayecto con '+='.\n", bodyOf);
    else if (prevLine > 0)
      std::fprintf(stderr,
          "        Si son las coordenadas de la sentencia de la línea %d, tienen que "
          "empezar en SU MISMA LÍNEA (el '{' va tras el ')').\n", prevLine);
    std::exit(1);
  }

  auto blk = std::make_unique<BlockStmt>();
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_NEWLINE)) continue;      // saltar líneas en blanco dentro del bloque
    blk->body.push_back(parseStatement(lx));
  }
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
  return blk;
}

// plot(args) { contenido… xaxis(...) yaxis(...) }  (§13.7). Calcado de parseCompound:
// args nombrados + loop de parseStatement hasta '}', INTERCEPTANDO xaxis/yaxis (que
// solo son válidos aquí) → AxisStmt sin bloque de coords (plot fija p1 p2 y from/to).
// legend( ... ) { entry("texto") { <bloque de la muestra, coords 0..1> } ... }
// Solo válido dentro de plot (como xaxis/yaxis); `entry` solo dentro de legend.
// table( … ) { row(a, b, …)  row(…) … }   (§13.10)
// Válida dentro de plot (ancla a su caja) y suelta (at=(x,y)); `row` solo aquí.
static std::unique_ptr<TableStmt> parseTableBody(Lexer &lx) {
  auto st = std::make_unique<TableStmt>();
  if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "table");
  if (!lx.accept(T_LBRACE)) parseError(lx, "'{' tras table(...)");
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_NEWLINE)) continue;
    if (lx.peek().type != T_IDENTIFIER || lx.peek().str != "row")
      parseError(lx, "'row(...)' dentro de table");
    lx.next();
    if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras row");
    TableRow r;
    if (lx.peek().type != T_RPAREN)
      do { r.cells.push_back(parseExpression(lx)); } while (lx.accept(T_COMMA));
    if (!lx.accept(T_RPAREN)) parseError(lx, "')' de row");
    st->rows.push_back(std::move(r));
  }
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}' de table");
  return st;
}

static std::unique_ptr<LegendStmt> parseLegendBody(Lexer &lx) {
  auto st = std::make_unique<LegendStmt>();
  if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "legend");
  // Sin bloque: leyenda 100% AUTOMÁTICA (§13.9 fuente 1) — `legend(at="top-left")`
  // solo declara DÓNDE va, y sus entradas las ponen los `rule` con label_at="legend".
  // Es la forma que quiere una figura de varios paneles, donde lo único que cambia
  // de panel a panel es la esquina que queda libre.
  if (lx.peek().type != T_LBRACE) return st;
  if (!lx.accept(T_LBRACE)) parseError(lx, "'{' tras legend(...)");
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_NEWLINE)) continue;
    if (lx.peek().type != T_IDENTIFIER || lx.peek().str != "entry")
      parseError(lx, "'entry(...)' dentro de legend");
    lx.next();
    LegendEntry e;
    if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras entry");
    e.label = parseExpression(lx);
    if (!lx.accept(T_RPAREN)) parseError(lx, "')' tras el texto de entry");
    while (lx.accept(T_NEWLINE)) {}              // '{' puede ir en la línea siguiente
    if (!lx.accept(T_LBRACE)) parseError(lx, "'{' del cuerpo de entry");
    while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
      if (lx.accept(T_NEWLINE)) continue;
      e.sample.push_back(parseStatement(lx));
    }
    if (!lx.accept(T_RBRACE)) parseError(lx, "'}' del cuerpo de entry");
    st->entries.push_back(std::move(e));
  }
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}' de legend");
  return st;
}

// Un segundo xaxis/yaxis/legend reemplazaba al primero, sin aviso.
static void soloUnoPorPlot(const std::string &que, bool yaHay, const SrcPos &pos) {
  if (!yaHay) return;
  std::fprintf(stderr, "Error de sintaxis en %s: este plot ya tiene %s; pon todos sus argumentos en "
               "una sola llamada\n", lugar(pos).c_str(), que.c_str());
  std::exit(1);
}

static StmtPtr parsePlot(Lexer &lx) {
  auto st = std::make_unique<PlotStmt>();
  if (lx.accept(T_LPAREN)) parseNamedArgs(lx, st->named, "plot");
  if (!lx.accept(T_LBRACE)) parseError(lx, "'{' tras plot(...)");
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_NEWLINE)) continue;
    const Tok &tk = lx.peek();
    if (tk.type == T_IDENTIFIER && (tk.str == "xaxis" || tk.str == "yaxis")) {
      bool isX = tk.str == "xaxis";
      const SrcPos pos = posAqui(lx);
      soloUnoPorPlot(isX ? "un xaxis" : "un yaxis", (isX ? st->xaxis : st->yaxis) != nullptr, pos);
      lx.next();
      auto ax = std::make_unique<AxisStmt>();
      ax->pos = pos;
      if (lx.accept(T_LPAREN)) parseNamedArgs(lx, ax->named, "un eje");
      // Sin bloque { }: plot suministra coords y from/to. Un bloque aquí es error.
      if (lx.peek().type == T_LBRACE) parseError(lx, "xaxis/yaxis dentro de plot no llevan bloque { }");
      if (isX) st->xaxis = std::move(ax); else st->yaxis = std::move(ax);
      continue;
    }
    if (tk.type == T_IDENTIFIER && tk.str == "legend") {
      const SrcPos pos = posAqui(lx);
      soloUnoPorPlot("una legend", st->legend != nullptr, pos);
      lx.next();
      st->legend = parseLegendBody(lx);
      st->legend->pos = pos;
      continue;
    }
    if (tk.type == T_IDENTIFIER && tk.str == "table") {
      const SrcPos pos = posAqui(lx);
      lx.next();
      st->tables.push_back(parseTableBody(lx));
      st->tables.back()->pos = pos;
      continue;
    }
    // rule (§13.8): como xaxis/yaxis, sin bloque — sus args lo dicen todo.
    if (tk.type == T_IDENTIFIER && tk.str == "rule") {
      const SrcPos pos = posAqui(lx);
      lx.next();
      auto r = std::make_unique<RuleStmt>();
      r->pos = pos;
      if (lx.accept(T_LPAREN)) parseNamedArgs(lx, r->named, "rule");
      if (lx.peek().type == T_LBRACE) parseError(lx, "rule no lleva bloque { } (el valor va en x=/y=)");
      r->bodyIndex = st->content.size();          // su sitio en el cuerpo (§11)
      st->rules.push_back(std::move(r));
      continue;
    }
    st->content.push_back(parseStatement(lx));
  }
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
  return st;
}

static StmtPtr parseStructDef(Lexer &lx) {
  lx.next();                                   // 'struct'
  if (lx.peek().type != T_IDENTIFIER) parseError(lx, "el nombre de la struct");
  auto def = std::make_unique<StructDef>();
  const Tok &nameTok = lx.peek();
  if (shadowsStruct(nameTok.str)) {
    std::string sug = nameTok.str;
    sug[0] = (char)std::toupper((unsigned char)sug[0]);
    std::fprintf(stderr, "Error de sintaxis en %s: '%s' es un comando de MetaGráfica; "
                 "una struct con ese nombre no se podría invocar nunca (el comando gana "
                 "siempre). Usa otro nombre, p. ej. '%s'.\n",
                 lugar(nameTok.line, nameTok.col).c_str(), nameTok.str.c_str(), sug.c_str());
    std::exit(1);
  }
  def->name = lx.next().str;
  if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras el nombre de la struct");
  if (lx.peek().type != T_RPAREN) {            // parámetros: [&]ID [= default]  (§8.x: & = tipo path)
    do {
      bool isPath = lx.accept(T_AMP);
      if (lx.peek().type != T_IDENTIFIER) parseError(lx, "un nombre de parámetro");
      if (!isPath) rejectConstantName(lx.peek().line, lx.peek().col, lx.peek().str, "parámetro");
      def->params.push_back(lx.next().str);
      def->paramIsPath.push_back(isPath);
      def->defaults.push_back(lx.accept(T_ASSIGN) ? parseExpression(lx) : nullptr);
    } while (lx.accept(T_COMMA));
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  while (lx.accept(T_NEWLINE)) {}              // '{' puede ir en la línea siguiente
  if (!lx.accept(T_LBRACE)) parseError(lx, "'{' del cuerpo de la struct");
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_NEWLINE)) continue;
    // world_window dentro del cuerpo = ventana LOCAL del struct (§16): la captura
    // place/fit para normalizar; NO fija la ventana del documento ni va al cuerpo.
    if (lx.peek().type == T_IDENTIFIER && lx.peek().str == "world_window" &&
        lx.peek(1).type != T_ASSIGN) {
      lx.next();
      for (int i = 0; i < 4; i++) def->localWindow.push_back(parseSpaced(lx));
      continue;
    }
    def->body.push_back(parseStatement(lx));
  }
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
  auto stmt = std::make_unique<StructDefStmt>();
  stmt->def = std::move(def);
  return stmt;
}

static StmtPtr parseFor(Lexer &lx) {
  lx.next();                                   // 'for'
  if (lx.peek().type != T_IDENTIFIER) parseError(lx, "la variable del for");
  auto st = std::make_unique<ForStmt>();
  rejectConstantName(lx.peek().line, lx.peek().col, lx.peek().str, "variable del for");
  st->var = lx.next().str;
  if (!lx.accept(T_ASSIGN)) parseError(lx, "'=' en el for");
  st->start = parseExpression(lx);
  if (!lx.accept(T_TO)) parseError(lx, "'to' en el for");
  st->end = parseExpression(lx);
  if (lx.accept(T_STEP)) st->step = parseExpression(lx);
  while (lx.accept(T_NEWLINE)) {}              // '{' puede ir en la línea siguiente
  if (lx.peek().type != T_LBRACE) parseError(lx, "'{' del cuerpo del for");
  st->body = parseBlock(lx, "for");            // BlockStmt: estado + ámbito por iteración
  return st;
}

static StmtPtr parseIf(Lexer &lx) {
  lx.next();                                   // 'if'
  auto st = std::make_unique<IfStmt>();
  st->cond = parseExpression(lx);
  while (lx.accept(T_NEWLINE)) {}              // '{' puede ir en la línea siguiente
  if (lx.peek().type != T_LBRACE) parseError(lx, "'{' del cuerpo del if");
  st->thenB = parseBlock(lx, "if");
  // else opcional: puede llevar newlines entre el '}' y el 'else'. Si no hay
  // else, restaura la posición para que el newline siga siendo terminador.
  size_t save = lx.pos;
  while (lx.accept(T_NEWLINE)) {}
  if (lx.accept(T_ELSE)) {
    while (lx.accept(T_NEWLINE)) {}
    if (lx.peek().type == T_IF)          st->elseB = parseIf(lx);      // else if …
    else if (lx.peek().type == T_LBRACE) st->elseB = parseBlock(lx, "if");
    else parseError(lx, "'{' o 'if' tras else");
  } else {
    lx.pos = save;
  }
  return st;
}

// transform= (§17): secuencia de constructores de matriz yuxtapuestos
// (rotate(a) scale(b) …), compuestos en orden de escritura. Se detiene al ver
// algo que no sea uno de los cuatro constructores (típicamente ',' o ')').
static int ctorOp(const std::string &fn) {
  if (fn == "translate") return OPMTL;
  if (fn == "rotate")    return OPMRT;
  if (fn == "scale")     return OPMSC;
  if (fn == "shear")     return OPMSH;
  return -1;
}
static void parseTransformValue(Lexer &lx, std::vector<MatrixCtor> &out) {
  while (lx.peek().type == T_IDENTIFIER) {
    int op = ctorOp(lx.peek().str);
    if (op < 0) break;
    lx.next();
    if (!lx.accept(T_LPAREN)) parseError(lx, "'(' en el constructor de transform");
    MatrixCtor c; c.op = op;
    if (lx.peek().type != T_RPAREN) {
      c.args.push_back(parseExpression(lx));
      while (lx.accept(T_COMMA)) c.args.push_back(parseExpression(lx));
    }
    if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
    out.push_back(std::move(c));
  }
  if (out.empty()) parseError(lx, "un constructor de transform (rotate/scale/translate/shear)");
}

// Parsea un PathExpr (§9): literal `{ x y … }`, referencia `&nombre`, u op de path
// `transpose/flip_x/flip_y(<PathExpr>)` / `concat(<PathExpr>, <PathExpr>)`. Anidable.
// circle, ellipse y rectangle como EXPRESIÓN DE PATH: el contorno, sin dibujarlo. El
// trayecto vuelve a su primer punto, como el de smooth(closed=true), para que sample y
// point_at recorran el contorno entero. El círculo va en cuatro cúbicas, de radio exacto a
// 0.03 %, empezando en 0° y en sentido antihorario.
static bool esFigura(const std::string &n) {
  return n == "circle" || n == "ellipse" || n == "rectangle";
}
struct PathShape : PathExpr {
  PrimStmt prim;                               // solo nombre, argumentos y coordenadas
  Path evalPath(Scope &s) const override {
    const Path c = prim.evalPath(s, 0, prim.coords.size());
    if (prim.name == "rectangle") {
      const Path e = prim.rectCorners(s, c);
      if (e.size() != 2)
        evalError("un trayecto es un solo contorno: rectangle lleva dos esquinas, y recibió puntos: ",
                  std::to_string(e.size()));
      return Path{e[0], point(e[1].x, e[0].y), e[1], point(e[0].x, e[1].y), e[0]};
    }
    if (c.size() != 1)
      evalError(("un trayecto es un solo contorno: " + prim.name + " lleva un centro, y recibió ").c_str(),
                std::to_string(c.size()));
    double rx, ry;
    prim.resolveRadii(s, prim.name == "circle", rx, ry);
    const double k = 0.5522847498307936;       // 4/3 (raíz de 2 - 1)
    const double u[13][2] = {{1,0}, {1,k}, {k,1}, {0,1}, {-k,1}, {-1,k}, {-1,0},
                             {-1,-k}, {-k,-1}, {0,-1}, {k,-1}, {1,-k}, {1,0}};
    Path p;
    for (const auto &q : u) p.push_back(point(c[0].x + rx*q[0], c[0].y + ry*q[1]));
    return p;
  }
  bool isBezier(Scope &) const override { return prim.name != "rectangle"; }
};
static PathExprPtr parsePathShape(Lexer &lx) {
  auto f = std::make_unique<PathShape>();
  PrimStmt &pr = f->prim;
  const Tok t = lx.next();
  pr.name = t.str;
  if (lx.accept(T_LPAREN)) parseArgList(lx, pr.pos, pr.named);
  const bool rect = pr.name == "rectangle";
  for (const auto &kv : pr.named) {
    const std::string &k = kv.first;
    if (rect ? (k == "w" || k == "h" || k == "at")
             : (k == "r" || (pr.name == "ellipse" && (k == "rx" || k == "ry")))) continue;
    std::fprintf(stderr, "Error de sintaxis en %s: `%s=` no va en un trayecto, que solo guarda el contorno; "
                 "el estilo se pone al dibujarlo: %s\n", lugar(t.line, t.col).c_str(), k.c_str(),
                 rect ? "polygon(&p, fill=\"red\")" : "bezier(&p, fill=\"red\")");
    std::exit(1);
  }
  const bool sinBloque = rect && !pr.named.empty();
  if (!lx.accept(T_LBRACE)) {
    if (sinBloque) return f;
    parseError(lx, rect ? "'{' y dos esquinas: rectangle { x1 y1  x2 y2 }"
                        : "'{' y el centro: circle(r) { x y }");
  }
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
    pr.coords.push_back(parseCoord(lx));
  }
  checkCoordPairs(lx, pr.name, pr.coords, {});
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
  return f;
}

static PathExprPtr parsePathExpr(Lexer &lx) {
  const Tok &t = lx.peek();
  if (t.type == T_LBRACE) {                      // literal { x y  x y … }
    lx.next();
    auto lit = std::make_unique<PathLiteral>();
    while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
      if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
      lit->coords.push_back(parseCoord(lx));
    }
    checkCoordPairs(lx, "el literal de path", lit->coords, {});
    if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
    return lit;
  }
  if (t.type == T_AMP) {                         // &ID
    lx.next();
    if (lx.peek().type != T_IDENTIFIER) parseError(lx, "el nombre del path tras '&'");
    auto r = std::make_unique<PathRef>();
    r->name = lx.next().str;
    return r;
  }
  if (t.type == T_IDENTIFIER) {
    std::string n = t.str;
    if (n == "transpose" || n == "flip_x" || n == "flip_y" || n == "reverse") {
      lx.next();
      if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras la operación de path");
      auto u = std::make_unique<PathUnary>();
      u->op = (n == "transpose") ? PathUnary::TRANSPOSE
            : (n == "flip_x")    ? PathUnary::FLIP_X
            : (n == "flip_y")    ? PathUnary::FLIP_Y : PathUnary::REVERSE;
      u->arg = parsePathExpr(lx);
      if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
      return u;
    }
    if (esFigura(n)) return parsePathShape(lx);  // circle(r) { x y }, rectangle { … }
    const int top = transformOp(n);              // rotate(&p, 30), scale(&p, 2 [, 1]), …
    if (top >= 0) {
      const char *forma = top == OPMRT ? "rotate(&p, 30)"
                        : top == OPMSC ? "scale(&p, 2) o scale(&p, 2, 1)"
                        : top == OPMTL ? "translate(&p, 1, 0)" : "shear(&p, 0.4, 0)";
      const int linea = t.line, col = t.col;
      auto mal = [&]() {
        std::fprintf(stderr, "Error de sintaxis en %s: %s de un trayecto lleva primero el trayecto y "
                     "luego sus valores: %s; para un punto, B = %s(A, …)\n", lugar(linea, col).c_str(), n.c_str(), forma, n.c_str());
        std::exit(1);
      };
      lx.next();
      if (!lx.accept(T_LPAREN)) mal();
      if (!startsPathExpr(lx) && lx.peek().type != T_LBRACE) mal();
      auto tr = std::make_unique<PathTransform>();
      tr->mop = top;
      tr->arg = parsePathExpr(lx);
      while (lx.accept(T_COMMA)) tr->args.push_back(parseExpression(lx));
      if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
      const size_t k = tr->args.size();
      if (top == OPMRT ? k != 1 : top == OPMSC ? (k != 1 && k != 2) : k != 2) mal();
      return tr;
    }
    if (n == "concat") {                         // variádico (§9): concat(a, b, c, …)
      lx.next();
      if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras concat");
      auto c = std::make_unique<PathConcat>();
      c->parts.push_back(parsePathExpr(lx));
      while (lx.accept(T_COMMA)) c->parts.push_back(parsePathExpr(lx));
      if (c->parts.size() < 2) parseError(lx, "al menos dos paths en concat(a, b, …)");
      if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
      return c;
    }
    if (n == "sine") {                           // sine(args) { base } como path (§9/§4.13)
      lx.next();
      auto ps = std::make_unique<PathSine>();
      parseSineArgs(lx, ps->named, ps->coords);
      return ps;
    }
    if (n == "sample") {                         // sample(&p, n [, curve=b]) (§9, α+β)
      lx.next();
      if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras sample");
      auto sp = std::make_unique<PathSample>();
      sp->arg = parsePathExpr(lx);
      if (!lx.accept(T_COMMA)) parseError(lx, "',' y el número de puntos");
      sp->count = parseExpression(lx);
      if (lx.accept(T_COMMA)) {                  // curve= nombrado, o posicional
        std::string k;
        if (attrNameHere(lx, k) && k == "curve") { lx.next(); lx.next(); }
        sp->curve = parseExpression(lx);
      }
      if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
      return sp;
    }
    if (n == "smooth") {                         // smooth { pts } | smooth(<PathExpr>) (§9.2)
      lx.next();
      auto sm = std::make_unique<PathSmooth>();
      if (lx.accept(T_LPAREN)) {
        std::string k;
        const bool soloClosed = attrNameHere(lx, k) && k == "closed";
        if (!soloClosed) sm->arg = parsePathExpr(lx);
        if (soloClosed || lx.accept(T_COMMA)) {
          if (!attrNameHere(lx, k) || k != "closed")
            parseError(lx, "closed=, el único argumento de smooth al guardar la curva en un path");
          lx.next(); lx.next();
          sm->closed = parseExpression(lx);
        }
        if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
        if (sm->arg) return sm;
      }
      if (!lx.accept(T_LBRACE)) parseError(lx, "'{' de los puntos de smooth, o '(' y un path: smooth(&nodos)");
      while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
        if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
        sm->coords.push_back(parseCoord(lx));
      }
      checkCoordPairs(lx, "smooth", sm->coords, {});
      if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
      return sm;
    }
  }
  parseError(lx, "un path: '{…}', &nombre, o una operación: rotate/scale/translate/shear/"
                 "reverse/flip_x/flip_y/transpose/concat/sample/sine/smooth(…), o un contorno: "
                 "circle/ellipse/rectangle");
  return nullptr;                                // inalcanzable (parseError hace exit)
}

// path_width(&p) (paso 5 de plan_struct_params.md): puente Expr↔PathExpr,
// declarada junto a parseUnary (parseAtom la necesita) y definida aquí, donde
// PathWidthExpr y parsePathExpr ya son visibles. El '(' inicial ya se consumió
// en parseAtom (case T_IDENTIFIER); esta función consume el resto.
static ExprPtr parsePathWidthCall(Lexer &lx) {
  auto e = std::make_unique<PathWidthExpr>();
  e->arg = parsePathExpr(lx);
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  return e;
}

// path_x_min_at_y/path_x_max_at_y(&p, y [, expand]) — el '(' ya se consumió.
static ExprPtr parsePathXBoundCall(Lexer &lx, bool wantMax) {
  auto e = std::make_unique<PathXBoundExpr>();
  e->wantMax = wantMax;
  e->arg = parsePathExpr(lx);
  if (!lx.accept(T_COMMA)) parseError(lx, "',' y la altura y del corte");
  e->level = parseExpression(lx);
  if (lx.accept(T_COMMA)) e->expand = parseExpression(lx);
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  return e;
}

// point_at(&p, t [, curve=b]) / angle_at(&p, t [, curve=b]) — el '(' ya se consumió.
static ExprPtr parsePathSampleCall(Lexer &lx, bool wantAngle) {
  auto e = std::make_unique<PathPointExpr>();
  e->wantAngle = wantAngle;
  e->arg = parsePathExpr(lx);
  if (!lx.accept(T_COMMA)) parseError(lx, "',' y el parámetro t∈[0,1]");
  e->param = parseExpression(lx);
  if (lx.accept(T_COMMA)) {                     // curve= nombrado, o posicional
    std::string k;
    if (attrNameHere(lx, k) && k == "curve") { lx.next(); lx.next(); }
    e->curve = parseExpression(lx);
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  return e;
}

static StmtPtr parseRepeat(Lexer &lx) {
  if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras repeat");
  auto st = std::make_unique<RepeatStmt>();
  if (lx.peek().type != T_IDENTIFIER) parseError(lx, "el nombre de la struct a repetir");
  st->structName = lx.next().str;               // 1er argumento: nombre (sin evaluar)
  while (lx.accept(T_COMMA)) {                   // resto: argumentos nombrados
    std::string k;
    if (!attrNameHere(lx, k)) parseError(lx, "un argumento nombrado (count=, scale=, transform=, …)");
    lx.next(); lx.next();                        // nombre y '='
    if (k == "transform") parseTransformValue(lx, st->xform);
    else                  st->named[k] = ExprPtr(new ArgExpr(k, parseExpression(lx)));
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  return st;
}

static StmtPtr parseFit(Lexer &lx) {
  if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras fit");
  auto st = std::make_unique<FitStmt>();
  if (startsPathExpr(lx)) {                      // fit(<PathExpr>) { rect }  (§9)
    st->pathArg = parsePathExpr(lx);
  } else {
    if (lx.peek().type != T_IDENTIFIER) parseError(lx, "el nombre de la struct o un path (&…)");
    st->structName = lx.next().str;
    if (lx.accept(T_LPAREN)) {                   // fit(Struct(args), …) { rect } (§10.2)
      parseMixedArgList(lx, st->invokePos, st->invokeNamed);
    }
  }
  while (lx.accept(T_COMMA)) {                   // argumentos nombrados (stretch=…)
    std::string k;
    const SrcPos kPos = posAqui(lx);
    if (!attrNameHere(lx, k)) parseError(lx, "un argumento nombrado (stretch=)");
    lx.next(); lx.next();
    ExprPtr v = parseExpression(lx);
    // `fit` es el único de la familia que descarta en PARSE-time: su `named` no
    // llega a exec(), así que la compuerta de checkKnownArgs no lo alcanzaría.
    if (k != "stretch") {
      std::fprintf(stderr, "Error de sintaxis en %s: fit: `%s=` no existe (¿mal escrito?); "
                   "el único argumento nombrado de fit es `stretch=`\n",
                   lugar(kPos).c_str(), k.c_str());
      std::exit(1);
    }
    st->stretchE = std::move(v);
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  if (!lx.accept(T_LBRACE)) parseError(lx, "'{' del rectángulo de fit");
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
    st->coords.push_back(parseCoord(lx));
  }
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
  return st;
}

static StmtPtr parsePlace(Lexer &lx) {
  if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras place");
  auto st = std::make_unique<PlaceStmt>();
  if (lx.peek().type != T_IDENTIFIER) parseError(lx, "el nombre de la struct a colocar");
  st->structName = lx.next().str;
  while (lx.accept(T_COMMA)) {                   // scale/shift/count/gap/both_sides/r/from/to
    std::string k;
    if (!attrNameHere(lx, k)) parseError(lx, "un argumento nombrado (scale=, count=, r=, …)");
    lx.next(); lx.next();
    st->named[k] = ExprPtr(new ArgExpr(k, parseExpression(lx)));
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  if (!lx.accept(T_LBRACE)) parseError(lx, "'{' del locus de place");
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
    st->coords.push_back(parseCoord(lx));
  }
  checkCoordPairs(lx, "el locus de place", st->coords, {});
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
  return st;
}

// `(args nombrados) { base }` de sine — compartido por la sentencia (parseSine)
// y la expresión de path (parsePathExpr).
static void parseSineArgs(Lexer &lx, std::map<std::string, ExprPtr> &named,
                          std::vector<ExprPtr> &coords) {
  if (!lx.accept(T_LPAREN)) parseError(lx, "'(' tras sine");
  if (lx.peek().type != T_RPAREN) {             // args nombrados: half_cycles=, amplitude=, …
    do {
      std::string k;
      if (!attrNameHere(lx, k)) parseError(lx, "un argumento nombrado (half_cycles=, amplitude=, …)");
      lx.next(); lx.next();
      named[k] = ExprPtr(new ArgExpr(k, parseExpression(lx)));
    } while (lx.accept(T_COMMA));
  }
  if (!lx.accept(T_RPAREN)) parseError(lx, "')'");
  if (!lx.accept(T_LBRACE)) parseError(lx, "'{' de la base de sine");
  while (lx.peek().type != T_RBRACE && lx.peek().type != T_EOF) {
    if (lx.accept(T_SEMICOLON) || lx.accept(T_NEWLINE)) continue;
    coords.push_back(parseCoord(lx));
  }
  if (!lx.accept(T_RBRACE)) parseError(lx, "'}'");
}

// `sine { base }` (§4.13) se arma como un PrimStmt cuyo `pathArg` ES la onda.
//
// Tenía clase propia (SineStmt) y por eso se quedó fuera de todo lo que PrimStmt
// hace con los argumentos nombrados: `sine(color="red", fill=…)` compilaba sin una
// queja y no hacía NADA — la misma clase de no-op mudo que el proyecto ya había
// cerrado dos veces para las demás primitivas, y de la que `sine` se libró por tener
// parser propio. Enrutándola por PrimStmt hereda de una vez el estilo por-primitiva
// con su alcance (gsave/grestore), el `closed=` y —lo que más importa— la validación
// `checkPrimArgs`, que ahora también caza un `half_cicles=` mal escrito: los
// argumentos de GEOMETRÍA se apartan aquí, así que cualquier nombre que sobre llega
// a la lista blanca y se rechaza por su nombre.
static StmtPtr parseSine(Lexer &lx) {
  std::map<std::string, ExprPtr> named;
  std::vector<ExprPtr> coords;
  parseSineArgs(lx, named, coords);

  auto st = std::make_unique<PrimStmt>();
  st->name = "sine";
  auto wave = std::make_unique<PathSine>();
  wave->coords = std::move(coords);
  // Reparto: lo que describe la ONDA va al generador; el resto es estilo y lo
  // valida PrimStmt contra la lista blanca de §7.5.
  for (auto &kv : named) {
    const std::string &k = kv.first;
    if (k == "half_cycles" || k == "amplitude" || k == "phase" || k == "squared")
      wave->named[k] = std::move(kv.second);
    else
      st->named[k] = std::move(kv.second);
  }
  st->pathArg = std::move(wave);
  return st;
}

static StmtPtr parseInvoke(Lexer &lx, const std::string &name) {
  auto st = std::make_unique<InvokeStmt>();
  st->name = name;
  lx.next();                                   // consume '('
  parseMixedArgList(lx, st->pos, st->named);
  return st;
}

static StmtPtr parseFuncDef(Lexer &lx) {
  auto def = std::make_unique<FuncDef>();
  const Tok nombre = lx.next();
  def->name = nombre.str;
  def->pos = SrcPos{yyarchivo, nombre.line, nombre.col};
  rejectConstantName(nombre.line, nombre.col, def->name, "función");
  if (esFuncionDelLenguaje(def->name) || shadowsStruct(def->name) || isSetting(def->name))
    errorFuncion(nombre, "`" + def->name + "` ya es de MetaGráfica; usa otro nombre para la función");
  if (!lx.peek().glued)
    errorFuncion(lx.peek(), "el paréntesis de una función va pegado a su nombre: " + def->name + "(…) = …");
  lx.next();
  if (lx.peek().type == T_RPAREN)
    errorFuncion(lx.peek(), "una función lleva al menos un parámetro; para un valor fijo basta una "
                 "variable: " + def->name + " = …");
  do {
    if (lx.peek().type == T_AMP)
      errorFuncion(lx.peek(), "una función recibe números y puntos, no trayectos; para dibujar con un "
                   "trayecto, una struct: struct S(&p) { … }");
    const Tok p = lx.next();
    rejectConstantName(p.line, p.col, p.str, "parámetro");
    for (const std::string &q : def->params)
      if (q == p.str) errorFuncion(p, "el parámetro `" + q + "` está repetido");
    def->params.push_back(p.str);
  } while (lx.accept(T_COMMA));
  lx.next(); lx.next();                          // ')' y '='
  if (lx.peek().type == T_LBRACE || startsPathExpr(lx))
    errorFuncion(lx.peek(), "una función da un número o un punto, no un trayecto; una curva se arma con "
                 "`for` y `+=`, usando la función en cada punto");
  def->cuerpo = parseExpression(lx);
  auto st = std::make_unique<FuncDefStmt>();
  st->pos = def->pos;
  st->def = std::move(def);
  return st;
}

// Parsea un flujo ya tokenizado en una lista de sentencias (sin ejecutar).
static std::vector<StmtPtr> parseProgram(Lexer &lx) {
  std::vector<StmtPtr> prog;
  while (lx.peek().type != T_EOF) {
    if (lx.accept(T_NEWLINE)) continue;          // saltar líneas en blanco/separadores
    // `exit` (§18): corta el parseo DEL ARCHIVO aquí; lo que sigue no se convierte en
    // sentencias, así que un error de SINTAXIS posterior tampoco se reporta —llaves sin
    // cerrar, una primitiva mal escrita— que es justo lo que se quiere al construir la
    // figura por partes. ⚠️ Un error LÉXICO sí salta (un '@' suelto, una letra acentuada
    // fuera de una cadena): el Lexer tokeniza el archivo ENTERO antes de que este bucle
    // corra, y adelantar el corte al lexer costaría más de lo que vale.
    // Va en este bucle y no en parseStatement porque este ES el nivel de archivo:
    // parseProgram lo usan tanto el documento principal como cada `include`, de modo
    // que un `exit` en un incluido corta ESE archivo y el principal sigue, que es lo
    // que dice la spec («detiene el procesamiento del archivo»).
    if (lx.peek().type == T_IDENTIFIER && lx.peek().str == "exit") {
      warn("con 'exit' se compila hasta la línea ",
           std::to_string(lx.peek().line) +
           (*yyarchivo ? std::string(" de ") + yyarchivo : std::string()));
      break;
    }
    prog.push_back(esDefFuncion(lx) ? parseFuncDef(lx) : parseStatement(lx));
  }
  return prog;
}

// Lee un archivo completo, lo tokeniza y lo parsea (para include). El Lexer es
// local: las sentencias copian sus lexemas, así que puede destruirse al salir.
static std::vector<StmtPtr> parseFile(const std::string &path) {
  std::ifstream in(path);
  // FATAL, no aviso: un include que no resuelve deja el documento INCOMPLETO por
  // definición. Antes devolvía {} y seguía, así que si el archivo perdido solo
  // aportaba cosas opcionales —colores, structs no usadas en todas las ramas— la
  // figura se generaba a medias con código de salida 0. Es el mismo criterio por el
  // que `evalError` es fatal: un documento inconsistente no debe producir salida.
  if (!in) {
    std::fprintf(stderr, "Error: include no pudo abrir %s\n", path.c_str());
    std::exit(1);
  }
  std::stringstream ss;
  ss << in.rdbuf();
  // Se restaura al salir porque un incluido puede incluir a otro. El nombre va a
  // una tabla que no se vacía: el AST guarda el puntero (SrcPos) y lo lee al
  // EJECUTAR, cuando `path` ya no existe.
  static std::set<std::string> nombres;
  const char *anterior = yyarchivo;
  yyarchivo = nombres.insert(path).first->c_str();
  Lexer lx;
  lx.tokenize(ss.str().c_str());
  std::vector<StmtPtr> prog = parseProgram(lx);
  yyarchivo = anterior;
  return prog;
}

static bool fileReadable(const std::string &p) {
  std::ifstream f(p.c_str());
  return f.good();
}

// Directorio del ejecutable, para que la biblioteca viaje CON el programa. Solo
// Windows: allí no hay un `make install` ni un /usr/local que hornear, el reparto
// es un .zip que el usuario descomprime donde quiera, y `mg.exe` tiene que
// encontrar `lib\satellite.mg` esté ese .zip donde esté. En Unix la ruta la fija
// MG_LIBDIR al compilar y esto no se compila siquiera.
#ifdef _WIN32
#include <windows.h>
static std::string exeDir() {
  char buf[MAX_PATH];
  DWORD n = GetModuleFileNameA(NULL, buf, MAX_PATH);
  if (n == 0 || n >= MAX_PATH) return std::string();
  std::string p(buf, n);
  size_t corte = p.find_last_of("\\/");
  return corte == std::string::npos ? std::string() : p.substr(0, corte);
}
#endif

static StmtPtr parseInclude(Lexer &lx) {
  lx.next();                                     // 'include'
  if (lx.peek().type != T_STRING) parseError(lx, "el nombre de archivo (cadena) tras include");
  std::string fname = lx.next().str;
  // Búsqueda (§15): una ruta ABSOLUTA se toma tal cual; si no, LOCAL primero —junto
  // al archivo principal (g_baseDir)— y luego la BIBLIOTECA instalada (MG_LIBDIR, que
  // el Makefile hornea al compilar). Lo local PISA lo instalado: una copia junto a la
  // figura gana sobre la de la lib del sistema (útil para tantear una variante sin
  // reinstalar). Sin MG_LIBDIR (build sin la macro) solo se mira lo local.
  std::vector<std::string> cands;
  if (!fname.empty() && (fname[0] == '/'
#ifdef _WIN32
      || fname[0] == '\\' || (fname.size() > 1 && fname[1] == ':')   // C:\… o \\servidor
#endif
      ))
    cands.push_back(fname);
  else {
    cands.push_back(g_baseDir.empty() ? fname : g_baseDir + "/" + fname);
#ifdef MG_LIBDIR
    cands.push_back(std::string(MG_LIBDIR) + "/" + fname);
#endif
#ifdef _WIN32
    // …y junto al .exe, que en Windows es la única «biblioteca instalada» que hay.
    std::string dir = exeDir();
    if (!dir.empty()) cands.push_back(dir + "/lib/" + fname);
#endif
  }
  std::string path;
  for (const std::string &c : cands)
    if (fileReadable(c)) { path = c; break; }
  if (path.empty()) {
    // FATAL, como cualquier include que no resuelve: el documento queda incompleto.
    std::fprintf(stderr, "Error: include no encontró \"%s\" (busqué:", fname.c_str());
    for (const std::string &c : cands) std::fprintf(stderr, " %s", c.c_str());
    std::fprintf(stderr, ")%s%s\n", *yyarchivo ? ", pedido desde " : "", yyarchivo);
    std::exit(1);
  }
  auto st = std::make_unique<IncludeStmt>();
  st->prog = parseFile(path);                    // parseo recursivo (permite includes anidados)
  return st;
}

// --- Driver: fuente V3 -> MetaGrafica ----------------------------------------
// Declarada en parserv3.h; main.cpp (entry point) es el único llamador.
MetaGrafica *buildFromSource(const std::string &src, const char *archivo) {
  // Los mensajes nombran también el archivo PRINCIPAL, no solo un include: hasta el
  // 2026-12-08 el principal salía con `4:8` a secas. Así los dos se leen igual y
  // tienen la forma `archivo:línea:col` que un editor sabe seguir.
  yyarchivo = g_principal = archivo;
  Lexer lx;
  lx.tokenize(src.c_str());
  std::vector<StmtPtr> prog = parseProgram(lx);
  avisaEstadoAsignado();
  auto *mg = new MetaGrafica();
  mg->setName("mgv3");
  mg->setDepth(64);
  Scope scope;
  GraphicsItemList items;
  for (auto &st : prog) st->run(scope, *mg, items);
  mg->setGraphicsItems(std::move(items));
  return mg;
}
