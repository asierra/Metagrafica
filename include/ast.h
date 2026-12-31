#ifndef AST_H
#define AST_H

// AST y evaluador del parser V3. Slice 1: expresiones (§5).
// Estilo ortodoxo: sin RTTI/excepciones; unique_ptr para hijos, virtual eval.

#include <algorithm>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <cmath>
#include <cstdio>
#include <cstdlib>   // std::exit (evalError es fatal)

#include "tokens.h"   // códigos de operador (T_PLUS, T_MINUS, …)
#include "primitives.h"  // point
#include "matrix.h"   // deg2rad: la MISMA constante que usa el motor, no una copia

// --- Valor V3: número, cadena o lista (una tupla es una lista de 2) ---------
struct Value {
  enum Type { NUMBER, STRING, LIST } type = NUMBER;
  double num = 0.0;          // solo vale si type == NUMBER; para LEERLO, numero()
  std::string str;
  std::vector<Value> items;
  // Un punto es una lista de dos números escrita `(x, y)` o devuelta por una función que da
  // un punto. Solo él entra en la aritmética: `[a1, a2]` pueden ser dos valores cualesquiera.
  bool esPunto = false;
  const char *arg = nullptr;   // nombre del argumento del que salió (ArgExpr), para el error

  // El número, o error si es otra cosa. Leer `num` directamente daba 0 con un texto o
  // una lista, sin aviso: `circle("3")` tenía radio 0 y `"red" == "blue"` era verdadero.
  double numero() const;

  Value() {}
  Value(double n) : type(NUMBER), num(n) {}
  Value(const std::string &s) : type(STRING), str(s) {}
  static Value punto(double x, double y) {
    Value v;
    v.type = LIST;
    v.items = {Value(x), Value(y)};
    v.esPunto = true;
    return v;
  }
};

// --- Cámara pseudo-3D (plan_pseudo3d.md §4) --------------------------------
// Convención de ejes: x a la derecha, y arriba, z HACIA EL OBSERVADOR. El plano
// del papel es xy, y de ahí la propiedad que decidió la convención:
// `view3d(azimuth=0, elevation=0)` es la IDENTIDAD, así que la vista frontal es
// el caso por default y no un caso especial.
//
// Es estado de EVALUACIÓN, no un elemento gráfico: `xyz()` y `plane3d` la
// consultan cuando se ejecuta la sentencia, no cuando se dibuja.
struct View3D {
  bool   oblique = false;        // false = axonométrica ortográfica
  double az = 0, el = 0;         // acimut y elevación (radianes)
  double angle = 0, fore = 1;    // oblicua: dirección del escorzo (rad) y factor

  void project(double x, double y, double z, double &X, double &Y) const {
    if (oblique) {
      // Caballera/gabinete: la cara frontal (z=0) conserva su forma SIEMPRE, y
      // lo lejano (z<0) recede hacia `angle`.
      X = x - z * fore * std::cos(angle);
      Y = y - z * fore * std::sin(angle);
    } else {
      X = x * std::cos(az) + z * std::sin(az);
      Y = y * std::cos(el) + (x * std::sin(az) - z * std::cos(az)) * std::sin(el);
    }
  }
};
extern View3D g_view3d;

// Representación textual de un Value, para la concatenación con '+' (§6.1) y el
// estampado de text(). Un número se formatea con %g (entero sin punto, decimales
// mínimos), igual que TextStmt cuando el contenido evalúa a número.
inline Value evalError(const char *msg, const std::string &extra = "");
inline std::string valueToStr(const Value &v) {
  if (v.type == Value::STRING) return v.str;
  if (v.type == Value::LIST)
    evalError("una lista no se convierte en texto; usa sus elementos, p. ej. str(xs[0])");
  char buf[64];
  std::snprintf(buf, sizeof buf, "%g", v.num);
  return buf;
}

// --- Posición en el fuente --------------------------------------------------
// Los errores de evaluación salen al EJECUTAR, cuando el lexer ya no existe: cada
// sentencia del AST guarda dónde empieza y Stmt::run anota cuál está en curso.
// `file` es "" en el archivo principal; en un incluido apunta a la tabla de
// nombres de parseFile, que vive tanto como el proceso. line == 0 = sin posición.
struct SrcPos {
  const char *file = "";
  int line = 0, col = 0;
};
extern SrcPos g_evalPos;
std::string lugar(const SrcPos &p);   // "2:9" o "ruta:2:9" (parserv3.cpp)

// Cómo se llegó a la sentencia en curso: un marco por cada cuerpo en el que se
// entró. Cuando el fallo está en el cuerpo de una struct, la causa suele estar en
// la llamada, y hacen falta las dos posiciones.
struct CallFrame {
  std::string donde;   // «en la struct S, llamada desde»
  SrcPos desde;
};
extern std::vector<CallFrame> g_callStack;
void printCallStack();                 // del más interno al más externo

// Error de evaluación: FATAL (sin excepciones → aborta con código 1).
//
// Antes solo imprimía y seguía con 0, así que el documento roto llegaba a la
// salida —p.ej. `-nan -nan moveto` en el EPS— y `mg` terminaba con código 0: el
// usuario recibía un archivo inválido junto con un "todo bien". Abortar aquí es
// seguro y no deja archivo a medias: main corre buildFromSource() entero (parse
// + exec) ANTES de construir el Display y abrir la salida.
//
// Para condiciones con respaldo sensato (color desconocido → negro) está `warn`,
// que sí continúa; los sitios que llaman a evalError son errores duros.
inline Value evalError(const char *msg, const std::string &extra) {
  const std::string donde = g_evalPos.line ? " en " + lugar(g_evalPos) : std::string();
  std::fprintf(stderr, "Error de evaluación%s: %s%s\n", donde.c_str(), msg, extra.c_str());
  printCallStack();
  std::exit(1);
  return Value(0.0);                  // inalcanzable; conserva el tipo de retorno
}

inline double Value::numero() const {
  if (type == NUMBER) return num;
  const std::string quien = arg ? "`" + std::string(arg) + "=`: " : std::string();
  if (type == LIST)
    evalError((quien + "se esperaba un número y llegó una lista de ").c_str(),
              std::to_string(items.size()));
  std::string pista;
  char *fin = nullptr;
  if (str == "true" || str == "false") pista = "; true y false van sin comillas";
  else if (!str.empty() && (std::strtod(str.c_str(), &fin), *fin == '\0'))
    pista = "; los números van sin comillas";
  evalError((quien + "se esperaba un número y llegó el texto ").c_str(), "\"" + str + "\"" + pista);
  return 0;
}

// Una cuenta sin resultado (inf o NaN) acababa como `-nan` en la salida, con código 0.
inline Value finito(double r, const char *msg) {
  if (!std::isfinite(r)) evalError(msg);
  return Value(r);
}

// Aviso NO fatal: imprime y sigue, sin alterar la semántica (a diferencia de
// evalError). Para casos con respaldo sensato (p.ej. color desconocido → negro);
// la generación de salida continúa normalmente.
inline void warn(const char *msg, const std::string &extra = "") {
  std::fprintf(stderr, "Aviso: %s%s\n", msg, extra.c_str());
}

// Un trayecto con nombre, ya evaluado: `path p = …`, `path p += …` o el argumento de un
// parámetro &p de struct. `bezier` dice si son puntos de CONTROL (sine/smooth) o vértices.
struct PathValue {
  std::vector<point> pts;
  bool bezier = false;
};

// --- Ámbito léxico: variables encadenadas al padre --------------------------
struct Scope {
  std::map<std::string, Value> vars;
  std::map<std::string, PathValue> paths;   // trayectos con nombre y parámetros &onda (§8.x)
  Scope *parent = nullptr;
  // Frontera de ámbito, que marca el cuerpo de una struct (la pone execStructBody).
  // Las LECTURAS la cruzan —una struct ve las variables del archivo—; las ESCRITURAS
  // no. Ver findAssignable.
  bool barrier = false;
  explicit Scope(Scope *p = nullptr) : parent(p) {}

  Value *find(const std::string &name) {
    for (Scope *s = this; s; s = s->parent) {
      auto it = s->vars.find(name);
      if (it != s->vars.end()) return &it->second;
    }
    return nullptr;
  }

  // Como `find`, pero para ASIGNAR: sube por la cadena igual que una lectura y se
  // detiene al SALIR del cuerpo de una struct. Dentro de un if/for sigue subiendo
  // —eso es lo que hace que `if … { w = 3 }` altere el `w` de fuera del if—, pero
  // una asignación del cuerpo de una struct no puede alcanzar al llamador.
  Value *findAssignable(const std::string &name) {
    for (Scope *s = this; s; s = s->parent) {
      auto it = s->vars.find(name);
      if (it != s->vars.end()) return &it->second;
      if (s->barrier) break;
    }
    return nullptr;
  }

  const PathValue *findPath(const std::string &name) {
    for (Scope *s = this; s; s = s->parent) {
      auto it = s->paths.find(name);
      if (it != s->paths.end()) return &it->second;
    }
    return nullptr;
  }

  // El trayecto que `name = …` alcanzaría a cambiar: como findAssignable, no cruza una struct.
  const PathValue *pathAssignable(const std::string &name) {
    for (Scope *s = this; s; s = s->parent) {
      auto it = s->paths.find(name);
      if (it != s->paths.end()) return &it->second;
      if (s->barrier) break;
    }
    return nullptr;
  }

  // Guarda un trayecto en el cuerpo de struct vigente, o en el documento si no hay
  // ninguna. Como una variable, no alcanza al llamador; a diferencia de ella, no se queda
  // en el for/if donde se creó: un `if … else` puede elegir el trayecto.
  void setPath(const std::string &name, PathValue v) {
    Scope *s = this;
    while (s->parent && !s->barrier) s = s->parent;
    s->paths[name] = std::move(v);
  }

  // Ámbito global (raíz de la cadena): el cuerpo de una struct es hijo de éste
  // (ámbito léxico: ve las variables del archivo, no las locales del llamador).
  Scope *root() {
    Scope *s = this;
    while (s->parent) s = s->parent;
    return s;
  }
};

// --- Nodos de expresión -----------------------------------------------------
struct PathExpr;                // álgebra de trayectos, en parserv3.cpp
struct Expr {
  int line = 0, col = 0;
  virtual ~Expr() {}
  virtual Value eval(Scope &) const = 0;
  // ¿Podría valer un punto (x, y)? Una cuenta o un literal numérico, no: con solo eso en
  // un bloque de coordenadas, la paridad se comprueba al leer, con su línea y columna.
  virtual bool puedeSerPunto() const { return true; }
  // El trayecto, si el término de un bloque de coordenadas es `&p` o una operación,
  // `reverse(&p)`. No tiene valor propio: quien lee el bloque pone ahí sus puntos (puntosDe).
  virtual const PathExpr *trayecto() const { return nullptr; }
};
using ExprPtr = std::unique_ptr<Expr>;

// El valor de un argumento `nombre=…`: el mismo, con su nombre puesto. Quien lo lee solo
// ve un Value, y sin esto una sentencia con cinco argumentos no decía cuál venía mal.
struct ArgExpr : Expr {
  std::string nombre;
  ExprPtr e;
  ArgExpr(std::string n, ExprPtr x) : nombre(std::move(n)), e(std::move(x)) {
    line = e->line; col = e->col;
  }
  bool puedeSerPunto() const override { return e->puedeSerPunto(); }
  Value eval(Scope &sc) const override {
    Value v = e->eval(sc);
    v.arg = nombre.c_str();
    return v;
  }
};

struct NumExpr : Expr {
  double v;
  explicit NumExpr(double x) : v(x) {}
  bool puedeSerPunto() const override { return false; }
  Value eval(Scope &) const override { return Value(v); }
};

struct StrExpr : Expr {
  std::string v;
  explicit StrExpr(std::string s) : v(std::move(s)) {}
  bool puedeSerPunto() const override { return false; }
  Value eval(Scope &) const override { return Value(v); }
};

// --- Funciones del usuario: `V(x) = …` ---------------------------------------
// Una expresión con nombre. Se registra al ejecutar la definición, como una struct.
struct FuncDef {
  std::string name;
  std::vector<std::string> params;
  ExprPtr cuerpo;
  SrcPos pos;
};
extern std::map<std::string, const FuncDef *> g_funcs;
bool esFuncionDelLenguaje(const std::string &);            // parserv3.cpp
Value llamaFuncion(const FuncDef &, std::vector<Value> &args, Scope &);

struct IdentExpr : Expr {
  std::string name;
  explicit IdentExpr(std::string n) : name(std::move(n)) {}
  Value eval(Scope &sc) const override {
    if (name == "pi") return Value(M_PI);
    if (name == "true")  return Value(1.0);      // booleanos como número (§6.1)
    if (name == "false") return Value(0.0);
    if (Value *v = sc.find(name)) return *v;
    if (const PathValue *p = sc.findPath(name))
      return p->pts.size() == 1
        ? evalError(("`" + name + "` es un trayecto de un solo punto; para usarlo como punto va entre "
                     "paréntesis: ").c_str(), name + " = (x, y)")
        : evalError(("`" + name + "` es un trayecto, y se escribe con &: &").c_str(), name);
    auto f = g_funcs.find(name);
    if (f != g_funcs.end())
      return evalError(("`" + name + "` es una función; se llama con sus argumentos y el paréntesis "
                        "pegado: ").c_str(), name + "(" + f->second->params[0] + ")");
    return evalError("variable no definida: ", name);
  }
};

struct UnExpr : Expr {           // solo '-' unario (§2)
  ExprPtr e;
  explicit UnExpr(ExprPtr x) : e(std::move(x)) {}
  bool puedeSerPunto() const override { return e->puedeSerPunto(); }
  Value eval(Scope &sc) const override {
    Value a = e->eval(sc);
    if (a.esPunto) return Value::punto(-a.items[0].num, -a.items[1].num);
    return Value(-a.numero());
  }
};

// `not` lógico (§6.1). Aparte de UnExpr, que es el '-' aritmético: la verdad aquí
// es la misma convención que usan T_AND/T_OR y la condición de `if` —cero es falso,
// cualquier otra cosa verdadero— y el resultado se normaliza a 1.0/0.0.
struct NotExpr : Expr {
  ExprPtr e;
  explicit NotExpr(ExprPtr x) : e(std::move(x)) {}
  bool puedeSerPunto() const override { return false; }
  Value eval(Scope &sc) const override {
    return Value(e->eval(sc).numero() == 0.0 ? 1.0 : 0.0);
  }
};

// Aritmética de puntos: suma y resta de dos, y producto o cociente por un número. Lo demás
// es error y no se adivina: `A*B` podría ser el producto escalar o el de cada componente.
inline Value cuentaConPuntos(int op, const Value &l, const Value &r) {
  if (op == T_EQ || op == T_NE)
    return evalError("los puntos no se comparan; mira si la distancia es pequeña, length(A-B) < 0.001");
  if (op != T_PLUS && op != T_MINUS && op != T_STAR && op != T_SLASH)
    return evalError("con un punto solo valen +, -, * y /; para comparar o elevar, usa sus "
                     "coordenadas, A[0] y A[1], o su longitud, length(A)");
  const Value &otro = l.esPunto ? r : l;
  if (otro.type == Value::STRING)
    return evalError("un punto no se convierte en texto; usa sus coordenadas, p. ej. str(A[0])");
  if (otro.type == Value::LIST && !otro.esPunto)
    return evalError("un punto no se opera con una lista; un punto va entre paréntesis, (x, y)");
  const bool dos = l.esPunto && r.esPunto;
  double x, y;
  if (op == T_PLUS || op == T_MINUS) {
    if (!dos)
      return evalError("un punto solo se suma o se resta con otro punto; para mover las dos "
                       "coordenadas, A + (1, 1)");
    const double s = op == T_PLUS ? 1 : -1;
    x = l.items[0].num + s * r.items[0].num;
    y = l.items[1].num + s * r.items[1].num;
  } else if (op == T_STAR) {
    if (dos)
      return evalError("dos puntos no se multiplican; el producto escalar es "
                       "A[0]*B[0] + A[1]*B[1]");
    const Value &p = l.esPunto ? l : r;
    x = p.items[0].num * otro.numero();
    y = p.items[1].num * otro.numero();
  } else {
    if (r.esPunto) return evalError("no se puede dividir entre un punto; ¿querías su longitud, length(A)?");
    if (r.numero() == 0) return evalError("división entre cero");
    x = l.items[0].num / r.numero();
    y = l.items[1].num / r.numero();
  }
  const char *fuera = "la cuenta con puntos se sale del rango de los números";
  return Value::punto(finito(x, fuera).num, finito(y, fuera).num);
}

struct BinExpr : Expr {          // + - * / ^   y comparación/lógicos (§6.1)
  int op;
  ExprPtr l, r;
  BinExpr(int o, ExprPtr a, ExprPtr b) : op(o), l(std::move(a)), r(std::move(b)) {}
  bool puedeSerPunto() const override {
    if (op == T_PLUS || op == T_MINUS) return l->puedeSerPunto() && r->puedeSerPunto();
    if (op == T_STAR) return l->puedeSerPunto() || r->puedeSerPunto();
    return op == T_SLASH && l->puedeSerPunto();
  }
  Value eval(Scope &sc) const override {
    // and/or con cortocircuito: no evalúa la rama derecha si no hace falta
    // (permite guardas como `i < len(a) and a[i] > 0`). Booleano = número !=0.
    if (op == T_AND) return Value(l->eval(sc).numero() != 0.0 && r->eval(sc).numero() != 0.0 ? 1.0 : 0.0);
    if (op == T_OR)  return Value(l->eval(sc).numero() != 0.0 || r->eval(sc).numero() != 0.0 ? 1.0 : 0.0);
    Value lv = l->eval(sc), rv = r->eval(sc);
    if (lv.esPunto || rv.esPunto) return cuentaConPuntos(op, lv, rv);
    // '+' con al menos un operando de cadena = concatenación (§6.1); el número se
    // formatea con %g. Los demás operadores son numéricos.
    if (op == T_PLUS && (lv.type == Value::STRING || rv.type == Value::STRING))
      return Value(valueToStr(lv) + valueToStr(rv));
    // Los textos se comparan como textos. Mezclar tipos es error y no «distintos»: casi
    // siempre es un nombre sin comillas o un número con ellas.
    if (op == T_EQ || op == T_NE) {
      if (lv.type == Value::LIST || rv.type == Value::LIST)
        evalError("las listas no se comparan; compara sus elementos, xs[0] == ys[0]");
      if (lv.type != rv.type)
        evalError("se compara un texto con un número: el texto es ",
                  "\"" + (lv.type == Value::STRING ? lv : rv).str + "\"");
      if (lv.type == Value::STRING)
        return Value((lv.str == rv.str) == (op == T_EQ) ? 1.0 : 0.0);
    }
    if (op == T_PLUS && (lv.type == Value::LIST || rv.type == Value::LIST))
      evalError("las listas no se suman; escribe los elementos en una sola, [a, b, c]. Un punto, "
                "que sí se suma, va entre paréntesis: (x, y)");
    double a = lv.numero(), b = rv.numero();
    switch (op) {
      case T_PLUS:  return finito(a + b, "la suma se sale del rango de los números");
      case T_MINUS: return finito(a - b, "la resta se sale del rango de los números");
      case T_STAR:  return finito(a * b, "el producto se sale del rango de los números");
      case T_SLASH:
        if (b == 0) evalError("división entre cero");
        return finito(a / b, "el cociente se sale del rango de los números");
      case T_CARET:
        if (a < 0 && b != std::floor(b))
          evalError("una base negativa no admite exponente fraccionario: ",
                    "(" + valueToStr(lv) + ")^" + valueToStr(rv));
        if (a == 0 && b < 0) evalError("cero elevado a un exponente negativo");
        return finito(std::pow(a, b), "la potencia se sale del rango de los números");
      case T_EQ:    return Value(a == b ? 1.0 : 0.0);
      case T_NE:    return Value(a != b ? 1.0 : 0.0);
      case T_LT:    return Value(a <  b ? 1.0 : 0.0);
      case T_GT:    return Value(a >  b ? 1.0 : 0.0);
      case T_LE:    return Value(a <= b ? 1.0 : 0.0);
      case T_GE:    return Value(a >= b ? 1.0 : 0.0);
    }
    return evalError("operador binario desconocido");
  }
};

struct IndexExpr : Expr {        // lista[i]  (base 0)
  std::string name;
  ExprPtr idx;
  IndexExpr(std::string n, ExprPtr i) : name(std::move(n)), idx(std::move(i)) {}
  Value eval(Scope &sc) const override {
    Value *v = sc.find(name);
    if (!v || v->type != Value::LIST) return evalError("no es una lista: ", name);
    int i = (int)idx->eval(sc).numero();
    if (i < 0 || i >= (int)v->items.size()) return evalError("índice fuera de rango en ", name);
    return v->items[i];
  }
};

struct ArrayExpr : Expr {        // [ a, b, c ], o (a, b) si va entre paréntesis
  std::vector<ExprPtr> elems;
  bool parentesis = false;
  Value eval(Scope &sc) const override {
    Value out;
    out.type = Value::LIST;
    for (auto &e : elems) out.items.push_back(e->eval(sc));
    out.esPunto = parentesis && out.items.size() == 2 &&
                  out.items[0].type == Value::NUMBER && out.items[1].type == Value::NUMBER;
    return out;
  }
};

// rotate/scale/translate/shear como operación sobre puntos, respecto al origen. La usan el
// trayecto (PathTransform) y el punto suelto (CallExpr).
inline void transform_points(int op, double a, double b, Path &p) {
  Matrix m;
  switch (op) {
    case OPMTL: m.translate(a, b); break;
    case OPMRT: m.rotate(a); break;
    case OPMSC: m.scale(a, b); break;
    case OPMSH: m.shear(a, b); break;
  }
  for (point &q : p) {
    const double ref = std::fabs(q.x) + std::fabs(q.y);
    m.transform(q.x, q.y);
    if (op == OPMRT) { q.x = snap_zero(q.x, ref); q.y = snap_zero(q.y, ref); }
  }
}

struct CallExpr : Expr {         // función builtin: sin(x), mod(a,b), len(l)…
  std::string fn;
  std::vector<ExprPtr> args;
  explicit CallExpr(std::string f) : fn(std::move(f)) {}
  Value eval(Scope &sc) const override {
    std::vector<Value> a;
    for (auto &e : args) a.push_back(e->eval(sc));
    auto fu = g_funcs.find(fn);
    if (fu != g_funcs.end()) return llamaFuncion(*fu->second, a, sc);
    auto need = [&](size_t n) { return a.size() == n; };
    if (fn == "sin"   && need(1)) return Value(std::sin(a[0].numero()));
    if (fn == "cos"   && need(1)) return Value(std::cos(a[0].numero()));
    if (fn == "tan"   && need(1)) return Value(std::tan(a[0].numero()));
    // sqrt con GUARDA (2026-08-01). Era el último hueco por donde un NaN entraba
    // sin ruido: `sqrt(negativo)` devolvía NaN callando, y de ahí salían coordenadas
    // `-nan` con exit 0 — exactamente el modo de falla que evalError se volvió fatal
    // para eliminar. Se eligió error DURO y no tolerar un −1e−16 de redondeo: la
    // cultura del proyecto es que el autor acote a mano cuando la geometría lo pide
    // (el clamp de `angulo_solido` es eso), y una tolerancia silenciosa taparía el
    // caso real. Si alguna figura tropieza con un cero por redondeo, se revisa.
    if (fn == "sqrt"  && need(1)) {
      if (a[0].numero() < 0)
        return evalError("sqrt: argumento negativo: ", std::to_string(a[0].numero()));
      return Value(std::sqrt(a[0].numero()));
    }
    if (fn == "abs"   && need(1)) return Value(std::fabs(a[0].numero()));
    if ((fn == "min" || fn == "max") && a.size() >= 2) {
      double m = a[0].numero();
      for (size_t i = 1; i < a.size(); i++)
        m = fn == "min" ? std::min(m, a[i].numero()) : std::max(m, a[i].numero());
      return Value(m);
    }
    if (fn == "atan2" && need(2)) return Value(std::atan2(a[0].numero(), a[1].numero()));
    // asin/acos/atan (2026-08-01): antes solo estaba atan2, y la referencia ENSEÑABA
    // el rodeo —`asin(s)` = `atan2(s, sqrt(1-s*s))`—. Que la documentación tenga que
    // enseñar un rodeo para algo que cabe en cuatro líneas ya era señal; lo que lo
    // decidió es que el rodeo es INSEGURO: fuera de [-1,1] el sqrt daba NaN mudo,
    // atan2 lo propagaba y la figura salía con coordenadas -nan y código 0. Con
    // guarda de dominio el mismo error aborta diciendo qué pasó.
    if (fn == "asin"  && need(1)) {
      if (a[0].numero() < -1 || a[0].numero() > 1)
        return evalError("asin: argumento fuera de [-1, 1]: ", std::to_string(a[0].numero()));
      return Value(std::asin(a[0].numero()));
    }
    if (fn == "acos"  && need(1)) {
      if (a[0].numero() < -1 || a[0].numero() > 1)
        return evalError("acos: argumento fuera de [-1, 1]: ", std::to_string(a[0].numero()));
      return Value(std::acos(a[0].numero()));
    }
    // `atan` de un argumento entra aunque `atan2` lo exprese: quien lo busca lo
    // busca por su nombre, y `atan2(y, 1)` no se le ocurre a nadie.
    if (fn == "atan"  && need(1)) return Value(std::atan(a[0].numero()));
    // deg/rad: el corpus llevaba 15 conversiones `* 180 / pi` escritas a mano, diez
    // de ellas en una sola figura. Usan `deg2rad` de matrix.h —la misma constante
    // que el motor— para que un ángulo escrito en el .mg y uno calculado por el
    // compilador no puedan divergir en el último dígito.
    if (fn == "deg"   && need(1)) return Value(a[0].numero() / deg2rad);
    if (fn == "rad"   && need(1)) return Value(a[0].numero() * deg2rad);
    // exp/ln (§5.2): entran porque el corpus las exige — un potencial de Morse,
    // D(1-exp(-a(r-re)))², no es escribible sin ellas, y con ellas sus puntos de
    // retorno salen en forma cerrada en vez de medirse sobre la curva dibujada.
    if (fn == "exp"   && need(1)) return finito(std::exp(a[0].numero()), "exp: el resultado se sale del rango de los números");
    if (fn == "ln"    && need(1)) {
      if (a[0].numero() <= 0)
        return evalError("ln: argumento no positivo: ", std::to_string(a[0].numero()));
      return Value(std::log(a[0].numero()));
    }
    if (fn == "mod"   && need(2) && a[1].numero() == 0) return evalError("mod: el divisor es cero");
    if (fn == "mod"   && need(2)) return Value(std::fmod(a[0].numero(), a[1].numero()));
    // xyz(x,y,z): un punto del espacio de la escena, proyectado con la `view3d`
    // vigente. Devuelve un PUNTO (lista de dos), igual que point_at, así que
    // sirve donde va una coordenada — sin tocar la gramática.
    // ⚠️ Va FUERA de todo `plane3d`: el punto sale YA proyectado, en coordenadas
    // del documento, y dentro de un plane3d se transformaría dos veces.
    if (fn == "xyz" && need(3)) {
      double X, Y;
      g_view3d.project(a[0].numero(), a[1].numero(), a[2].numero(), X, Y);
      return Value::punto(X, Y);
    }
    // rotate(A, 30), translate(A, 1, 0)…: con un punto dan un punto. Con un trayecto ni
    // llegan aquí: son un PathExpr.
    const int op = fn == "rotate" ? OPMRT : fn == "scale" ? OPMSC
                 : fn == "translate" ? OPMTL : fn == "shear" ? OPMSH : -1;
    if (op >= 0) {
      const char *forma = op == OPMRT ? "rotate(A, 30)" : op == OPMSC ? "scale(A, 2) o scale(A, 2, 1)"
                        : op == OPMTL ? "translate(A, 1, 0)" : "shear(A, 0.4, 0)";
      const bool bien = op == OPMRT ? need(2) : op == OPMSC ? need(2) || need(3) : need(3);
      if (!bien || a[0].type != Value::LIST || a[0].items.size() != 2)
        return evalError("la transformación lleva primero un punto o un &trayecto y luego sus valores: ", forma);
      Path p{point(a[0].items[0].numero(), a[0].items[1].numero())};
      const double u = a[1].numero();
      transform_points(op, u, need(3) ? a[2].numero() : u, p);
      return Value::punto(p[0].x, p[0].y);
    }
    // length(A): la longitud de un punto visto como vector; length(B-A) es la distancia.
    // sqrt y no hypot: sqrt es exacta en toda plataforma y hypot depende de la libm.
    if (fn == "length" && need(1)) {
      if (!a[0].esPunto)
        return evalError("length: mide un punto (x, y), y llegó ",
                         a[0].type == Value::LIST ? "una lista; para contar sus elementos, len(xs)"
                         : a[0].type == Value::STRING ? "el texto \"" + a[0].str + "\"" : "un número");
      const double x = a[0].items[0].num, y = a[0].items[1].num;
      return finito(std::sqrt(x*x + y*y), "length: el resultado se sale del rango de los números");
    }
    if (fn == "len"   && need(1) && a[0].esPunto)
      return evalError("len: cuenta los elementos de una lista, y llegó un punto; para su longitud, length(A)");
    if (fn == "len"   && need(1) && a[0].type != Value::LIST)
      return evalError("len: cuenta los elementos de una lista, y llegó ",
                       a[0].type == Value::STRING ? "el texto \"" + a[0].str + "\"" : "un número");
    if (fn == "len"   && need(1)) return Value((double)a[0].items.size());
    // str(x): número→cadena en formato mínimo (reusa valueToStr). str(x, dec):
    // con dec decimales fijos. Útil para etiquetas concatenadas con '+'; complementa
    // el `decimals` de numbers (§13.2) cuando se arma texto suelto.
    if (fn == "str" && need(1)) return Value(valueToStr(a[0]));
    if (fn == "str" && need(2)) {
      int dec = (int)a[1].numero();
      char buf[64];
      std::snprintf(buf, sizeof buf, "%.*f", dec < 0 ? 0 : dec, a[0].numero());
      return Value(std::string(buf));
    }
    // gray(g): color gris como entero RGB. g∈[0,1], 0=negro, 1=blanco (§4).
    // Sirve donde iría un color (fill=/color=): esos aceptan número (RGB directo)
    // o cadena (nombre/hex). Fuera de rango se satura.
    if (fn == "gray" && need(1)) {
      double g = a[0].numero() < 0 ? 0 : (a[0].numero() > 1 ? 1 : a[0].numero());
      int c = (int)(g * 255 + 1e-9);   // trunca (como el motor); eps absorbe el error fp (0.2→51, no 50)
      return Value((double)((c << 16) | (c << 8) | c));
    }
    if (!esFuncionDelLenguaje(fn))
      return evalError(("no existe la función `" + fn + "`; se define antes de usarla: ").c_str(),
                       fn + "(x) = …");
    return evalError("llamada inválida a función ", fn);
  }
};

#endif
