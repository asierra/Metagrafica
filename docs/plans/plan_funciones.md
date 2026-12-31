# plan_funciones.md — Funciones de una línea

Estado: **HECHO** (2026-12-31). Decidido con Alejandro: reciben y
devuelven números y puntos; trayectos no.

## Qué lo pide

| figura | fórmula | veces escrita |
|---|---|---|
| `turning_points` | el potencial V(x), distinto a cada lado del mínimo | 6 y media, en 13 líneas |
| `franck_condon` | potencial de Morse | 6 (4 si la curva se arma con `path +=`) |
| `franck_condon` | energía del nivel E(v) | 4 |
| `doob_parabolas` (ejercicio) | dos parábolas | 2 cada una |

Son dos figuras del corpus. Las que repiten la misma cuenta para x, y, z (`irradiancia`, `angulo_solido`,
`seccion_eficaz`) piden aritmética de puntos, que ya existe (2026-12-31).

## La forma

```text
Vizq(x) = Vl - (Vl-Vm)*exp(-(abs(x-xm)/wl)^pl)
Vder(x) = Vr - (Vr-Vm)*exp(-(abs(x-xm)/wr)^qr)
V(x)    = (x < xm)*Vizq(x) + (x >= xm)*Vder(x)
```

Una expresión y nada más: sin cuerpo, sin lazos, sin variables propias. Se escribe como en el cuaderno y no
trae palabra nueva. Lo que pida pasos intermedios se queda en un `for` o en una `struct`.

## Choques con la gramática de hoy

| punto | hoy | con funciones |
|---|---|---|
| `f(x) = …` como sentencia | error de sintaxis en el `=` | definición. No le quita sentido a nada válido |
| `f(2)` como sentencia | invoca la struct `f` | igual. Si `f` es función, el error debe decirlo |
| `f(2)` en una expresión | «llamada inválida a función f» | llama a la función |
| `f (x) = …`, con espacio | error | error, que diga que va pegado |
| `{ x f(x) }` | `f(` pegado ya se lee como llamada | sin cambio: dos valores |
| `{ y (x+1) }` | dos valores | sin cambio |
| variable y función homónimas | `sin = 4` convive con `sin(1)` | conviven: la llamada lleva `(` pegado |
| struct y función homónimas | — | **error**: `f(2)` sería dos cosas según el lugar |
| nombre de función del lenguaje o de comando | `struct sin(a)` se permite | **error** para una función: `sin(x) = …` cambiaría figuras a escondidas |

**Cómo se reconoce:** un nombre, un `(` pegado, nombres separados por comas, `)` y `=`. Una invocación de struct
nunca lleva `=` después del `)`, así que basta mirar adelante. Hay que hacerlo **antes** de despachar comandos, o
`circle(r) = …` da un error que no viene al caso.

## Reglas propuestas

1. **Ve las variables del documento, no las de quien la llama**, como el cuerpo de una `struct`
   (`Scope::root()`). Si viera las del llamador, el resultado dependería de cómo se llamen allá.
2. **Lee las variables al llamarla**, no al definirla: si cambia `Vl`, cambia `V(x)`. Es lo contrario que
   `path`, que se evalúa donde se escribe, y hay que decirlo en la referencia.
3. **Se define antes de usarse, fuera de structs, lazos y bloques.** Repetir la definición es error.
4. **Los argumentos se cuentan**: uno de más o de menos es error, como en las structs.
5. **Recibe y devuelve puntos**: `medio(A, B) = (A+B)/2`, `P(t) = (r*cos(t), r*sin(t))` y luego `{ P(0) P(1) }`.
   Un punto ya es un valor; excluirlo sería una excepción que habría que explicar.
6. **No recibe ni devuelve trayectos.** Transformar uno (`espejo(&p) = …`) ahorra poco y ninguna figura lo repite;
   construirlo pide `for`, variables propias y `return`, que es otra clase de función. Un trayecto se pasa con `&`,
   así que se podría admitir después sin romper archivos. El caso que lo pediría es el mosaico del *hat*.
7. **Una función puede llamar a otra**; la recursión se corta con el límite de `max_depth`.
8. **El resultado no se indexa**: `P(1)[0]` es error, y dice que se guarde antes. Es la regla de las listas literales.

El reparto: un número o un punto se calcula con una función; una curva se arma con `for` y `+=`; lo que se dibuja
repetido es una `struct`.

## Lo que queda abierto

- **Fórmulas a trozos.** `(x < a)*f(x) + (x >= a)*g(x)` calcula **las dos** ramas: si una tiene `sqrt` o `ln` fuera
  de su dominio, aborta aunque valga cero ahí. En `turning_points` no pasa, por el `abs`. La salida sería una
  expresión condicional, que es más gramática: esperar a que una figura la pida.
- **Parámetros con valor por defecto**, como en las structs. Sin caso que los pida.
- **Bibliotecas**: con `include`, una función de `lib/` podría chocar con una del documento. Con la regla 3 da
  error, no una figura distinta. Hoy las structs repetidas se aceptan sin aviso.
- **Dibujar una función directamente** (`polyline` de `f` en un intervalo). Es otra propuesta; con `path +=` basta.

## Qué decide si se hace

1. Si gente nueva escribe `f(x) = x^2` por su cuenta (el taller lo diría, pero no hay que esperarlo).
   Hoy da error de sintaxis.
2. ✅ Prototipo (2026-12-31): `turning_points` y `franck_condon` reescritas tienen que dar la **misma salida, byte a
   byte**, o la diferencia se tiene que explicar. Ver abajo.

Es una adición: no cambia ningún `.mg` que hoy compile, así que no estorba para congelar la gramática.

## Resultado del prototipo (2026-12-31)

| figura | líneas | caracteres | salida |
|---|---|---|---|
| `franck_condon` | 125 → 125 | 2828 → 2706 | idéntica en los tres formatos |
| `turning_points` | 148 → 138 | 2901 → 2477 | SVG idéntico; EPS y PDF pierden parejas vacías de guardar y restaurar estado |

La diferencia de `turning_points` son los `if` que elegían la rama y ya no están: cada uno dejaba su pareja. Sin
ellas, EPS y PDF son iguales. Las dos están ya así en `examples/`.

**En las figuras de TUGboat no ayuda** (líneas y caracteres sin espacios ni comentarios):

| figura | hoy | con funciones |
|---|---|---|
| triángulo, con `medio(P, Q)` | 13, 213 | 14, 240 |
| `doob_parabolas` | 13, 253 | 15, 271 |
| `doob_exponencial` | 17, 331 | 18, 337 |

Una función gana cuando la fórmula es larga o se repite mucho. Lo que mejoró el triángulo fue sumar puntos, `(A+B)/2`.

**Una función nueva del lenguaje rompe el archivo que ya use ese nombre**, y con aviso: la definición es error. Al
añadir una hay que ponerla en `esFuncionDelLenguaje`.
