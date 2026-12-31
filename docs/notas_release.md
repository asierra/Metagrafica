# Notas de release

> **Qué es este archivo.** Las novedades de la versión que se está por etiquetar.
> Lo lee `.github/workflows/release.yml` y publica **todo lo que va después del marcador
> `<!-- publicar -->`**, arriba del cuerpo genérico de la página de descarga; lo de aquí
> arriba es para quien lo edita y no sale publicado.
>
> Va versionado a propósito: así queda atado al tag que lo publica —no puede describir una
> versión distinta de la que viaja con él— y escribirlo es un acto revisable, no una edición
> a mano en GitHub que nadie vuelve a ver. **Se reescribe entero en cada release**, después
> de subir `include/version.h`. Si el archivo no existe, la página sale solo con el texto
> genérico.

<!-- publicar -->

## Novedades de 3.2.0-beta

El formato por defecto pasa a ser **PDF**, con la Times incrustada; llega la llave
extensible (`brace`), y los errores dicen dónde están y, muchas veces, cómo arreglarlos.

### ⚠️ Cambios incompatibles

- **`mg figura.mg` produce ahora `figura.pdf`, no `figura.eps`.** Si un `Makefile` o un
  `\includegraphics{figura.eps}` dependía del nombre anterior, pide el formato de forma
  explícita: `mg figura.mg figura.eps`.
- **Un índice sin llaves toma un solo carácter o símbolo**, como en LaTeX. Antes tomaba todo lo
  pegado: `$x^2+1$` subía también el «+1». A cambio, `$x^10$`, `$x_ij$` y `$10^-6$` necesitan
  llaves (`$x^{10}$`); el compilador avisa donde las falten.
- **Una extensión de salida desconocida es un error.** Antes `mg figura.mg out.sgv` escribía
  un EPS con ese nombre, sin avisar.
- **Varias cosas que se aceptaban en silencio son ahora errores**, porque la figura salía mal
  o incompleta:
  - una primitiva o un `text` sin coordenadas, o con el bloque vacío;
  - `polygon(fill="none")`, que salía relleno de negro (para un contorno cerrado,
    `polyline(closed=true)`);
  - una `struct` con nombre de comando, que nunca se podía invocar;
  - reasignar `pi`, `true` o `false`;
  - una `world_window` invertida o de ancho o alto cero;
  - un valor que no está en su lista: `yscale="lgo"` sacaba un eje lineal. Vale para `align`,
    `valign`, `dash`, `hatch`, `ticks`, `xscale`, `yscale` y los de los rótulos y las tablas. El
    mensaje dice cuáles valen;
  - un argumento que esa primitiva no usa: `dot(r=2)` dibujaba con radio 1 (es `size=`), y
    `bezier(marker_end="arrow")` salía sin flecha. También los valores sin nombre que sobran
    (`grid(1, 1)`) y los repetidos (`dot(3, size=2)`), y los ajustes de un marcador que no se
    pidió (`marker_size=` sin `marker=`);
  - en un `plot`, un segundo `xaxis`, `yaxis` o `legend`, que reemplazaba al primero, y un dato en
    cero o negativo sobre un eje logarítmico, que dejaba `nan` en la salida;
  - `color "none"`, que avisaba y dibujaba el trazo, y un `font` mal escrito: `"sanserif bolt"`
    salía sin negrita;
  - un texto o una lista donde va un número: valían 0, así que `circle("3")` salía de radio 0 y
    `"red" == "blue"` era **verdadero**. `==` y `!=` comparan ahora textos;
  - una cuenta sin resultado: dividir entre cero o elevar un negativo a un exponente fraccionario
    dejaba `nan` en la salida. Aborta aunque el valor se reemplace después;
  - `grid`, `axis`, `fit` y `sine` con un número de puntos distinto de dos: `grid` y `axis` no
    dibujaban nada, y los puntos de más se perdían.
- **⚠️ Los trayectos se nombran sin la palabra `path`**: `v = { }`, `v += { x y }`, `c = circle(2) { 0 0 }`. `path v = …`
  todavía compila, con un aviso, y dejará de aceptarse. Un mismo nombre no puede ser variable y trayecto, y sin
  `path` delante, `v += …` exige que `v` exista.
- **⚠️ `p += { … }` añade los puntos tal cual, sean uno o varios.** Antes, con dos o más, el
  primero se descartaba y los demás eran desplazamientos desde el final de `p`. **No da error:** un
  `+= { 0 0  dx dy }` escrito con la regla anterior dibuja ahora otra cosa. Las curvas (`sine`,
  `smooth`, `&otra`) se siguen soldando; para soldar un bloque, dale nombre y usa `+= &tramo`.
- **`p = …` se evalúa donde se escribe**, como una variable; antes, al dibujar. Cambia el dibujo
  si reasignas una variable entre el trayecto y su uso, y un trayecto del documento ya no puede usar los
  parámetros de una `struct` (da error). A cambio, `n = smooth(&n)` funciona.
- **Los trayectos que declara una `struct` son suyos**, como sus variables. Antes, uno con el mismo
  nombre que otro del documento lo reemplazaba sin aviso.
- **`smooth` dobla de otro modo en los extremos y al cerrarse.** Salía recta hacia el segundo nodo y hacía una
  S; ahora el primer tramo y el último son parábolas, y entre nodos ya no aparecen casi nunca eses que los datos no piden.
  Dentro de un `plot` mide en la página y no en las unidades de los datos. `smooth(closed=true)` cerraba con una recta y dejaba una esquina; ahora es suave en todo
  el contorno. La curva pasa por los mismos nodos, pero una figura que use `smooth` cambia un poco al recompilarla.
- **Dentro de un `plot`, `sample`, `point_at` y `angle_at` recorren la curva por su longitud en la página**, no en las unidades
  de los datos. Los puntos salen en otros sitios de la misma curva.
- **En un `{ }` el espacio separa los valores, también junto a un `-`.** `{ a-1 b }` son ahora dos
  valores, `a-1` y `b`; antes eran tres, `a`, `-1` y `b`. `{ a -1 }` sigue siendo dos, y `{ a - 1 }`
  es un error que pide aclararlo. Los paréntesis valen como siempre. Lo mismo en sentencias como
  `translate x-1 0`.
- **`-`, `'` y `` ` `` son guion, apóstrofo recto y acento grave** también en EPS, que los
  dibujaba como signo menos y comillas curvas. Para un signo menos en tu texto, escribe `−` (U+2212); los números que rotulan los ejes ya lo llevan.

### Novedades del lenguaje

- **`brace`** — una llave que abarca un tramo. El vano va en coordenadas de la figura y la
  profundidad en puntos, así que los ganchos no se deforman al cambiar la escala.
- **El texto de un PDF se copia y se busca completo**: se perdían las letras de las fórmulas.
- **Un trayecto con nombre vale dentro de las llaves**: `polyline { 0 0  &p  5 5 }`, y también
  `place(S) { &p }`. Pone sus puntos tal cual, sin soldarlos. También una operación: `{ &a  reverse(&b) }`.
- **`rotate`, `scale`, `translate` y `shear` sobre un trayecto o un punto**: `q = rotate(&p, 30)`, `C = rotate((2.7, 0), 40)`.
- ⚠️ **Sin `world_window`, se dibuja en centímetros.** Antes la ventana iba de 0 a 1. Una figura que declare
  `display_size` y no `world_window` saldrá diminuta: añádele `world_window 0 1 0 1` y queda como estaba.
- **Con `world_window` y sin `display_size`**, el lienzo toma la proporción de la ventana (lado mayor, 10 cm) y no deja
  márgenes. Antes era siempre de 10 × 10 cm.
- **Los exponentes bajan a la altura de TeX.** Estaban demasiado altos: casi tocaban la raya de una fracción. Al
  recompilar una figura con exponentes, estos se mueven; el ancho del texto no cambia.
- **`cap` y `join`**: la forma de los extremos y de las esquinas de una línea. `join="round"` quita el pico de una esquina aguda.
- **Las esquinas agudas salen en punta también en SVG**, como en EPS y PDF; antes las cortaba.
- **`text("$A$", side="top-right") { A }`** pone el rótulo a un lado del punto, a 3 puntos o a los que diga `side_gap`.
- **`clip(&p) { … }`** dibuja solo dentro de una forma. Corta en el marco una curva que se sale de él.
- **`circle`, `ellipse` y `rectangle` se guardan como trayectos**: `c = circle(2) { 0 0 }`. También `smooth(closed=true)`.
- **Funciones propias**: `V(x) = a*x^2 - 1`, y también con puntos, `medio(A, B) = (A+B)/2`. Una sola expresión, definida
  fuera de structs y lazos. `turning_points` y `franck_condon` escriben así su potencial una sola vez.
- **Los puntos se suman**: `(A+B)/2`, `A + 0.5*(B-A)`, y `length(B-A)` da la distancia.
- **`legend(fill="white")`**: un fondo para que la malla no cruce la leyenda.
- **`min(a, b, …)` y `max(a, b, …)`.**
- **Escapes en el texto**: `\{`, `\}`, `\$`, `\\` y `\/` dan el carácter tal cual. Hacían
  falta para unidades como `m/s`, que se escribe `m\/s`: sin el escape, `/s` cambia la fuente.
- **`smooth(&nodos)`** suaviza un trayecto que ya tienes y deja guardar la curva o combinarla
  con `reverse`, `flip_x` o `concat`. Antes solo podía dibujarla.
- **`/b` e `/i` respetan la familia que puso `font`.** Con `font "sanserif"`, la negrita salía
  en Times. El texto con marcado, centrado o a la derecha, también se mide ya con su fuente.
- **`rule` hereda** el color, el grosor y el trazo del bloque donde está escrito.

### PDF

- **Las cuatro caras de Times van incrustadas**, como Nimbus Roman, que tiene los mismos
  anchos. Helvetica y Courier siguen sin incrustar, y en el EPS ninguna de las fuentes de
  texto lo está todavía.
- **Los archivos van comprimidos**: el corpus de ejemplos bajó de 3.2 MB a menos de 400 KB.

### Mensajes de error

- **Dicen dónde**: `archivo:línea:columna`, también en los errores de evaluación y dentro de un
  `include`. Si el fallo está en una `struct` o en un trayecto, añaden desde dónde se usó.
- **Sugieren el arreglo** en los tropiezos frecuentes: comentarios de otro lenguaje (`#`, `//`),
  un `&trayecto` fuera de lugar, los índices sobre una lista literal.
- **Avisos nuevos**, que no detienen la compilación: una figura que no dibuja nada, con la `struct`
  o el trayecto que se definió y no se usó, una `world_window` que deja casi todo el
  lienzo en blanco, un `polygon` o `polyline` que recibe una curva de `sine` o `smooth` (la
  curva se dibuja con `bezier`), un `color = "red"` que crea una variable en vez de fijar el
  color (la sentencia va sin el signo igual) y un `exit` que corta la figura.
- **`mg -h`** da por fin instrucciones de uso; se añaden `--help` y `--version`.

### Correcciones

- **`\omega` dibujaba «!»** en los tres formatos. Si publicaste una figura con ω, recompílala.
- **Las fórmulas de un SVG salían en sans-serif, con caracteres encimados, en Inkscape y otros visores**
  que no cargan fuentes incrustadas. Ahora caen a Latin Modern Math o a Times. En un navegador no cambia nada.
- **`prisma`, de `lib/pseudo3d.mg`, salía como una caja abierta** con acimut positivo. Ahora dibuja las
  caras que se ven desde la cámara, sea cual sea.
- **`Ł`, `ł` e `ı` desaparecían del PDF** en sans-serif y monoespaciada, sin decirlo. Siguen sin poder
  dibujarse ahí, pero ahora avisa; en Times, y en SVG y EPS, salen.
- **Una fracción en un texto de varios renglones se encimaba** con el renglón vecino. Ahora `/n` baja lo
  que haga falta.
- **Dentro de `$…$`, `°`, `µ`, `±`, `·`, `²`, `%`, `#`, `&` y `\$` salían como otra letra**, sin aviso. Ahora son lo que
  se teclea. Se añaden `\degree` y `\circ`, así que `$25^\circ$` también funciona.
- Una sentencia de estado perdía el valor si era una cadena guardada en una variable:
  `c = "red"` seguido de `color c` dibujaba en negro. Pasaba igual con `align`, `dash` y `font`. Por eso tampoco
  hacía nada el `grid_color=` de los mapas.
- Una fórmula `$…$` o un cambio de tamaño podían cambiar la fuente del resto del documento, en
  EPS y en PDF.
- Varias caras negritas e itálicas salían en EPS en otra fuente y con los acentos cambiados.
- **Un índice dentro de otro salía mal colocado** (en `$x_{n^2}$` el 2 caía a la línea base), y una fracción,
  `\hat` o `\vec` dentro de un índice salían a tamaño completo y sin subir ni bajar.
- Los índices matemáticos sin llaves perdían en silencio los escapes y las funciones como `\sin`.
- El compilador se cerraba sin mensaje con `n = reverse(&n)`, que ahora funciona, y cuando no
  podía escribir el SVG, que ahora es un error normal.

### Ejemplos y herramientas

- Siete figuras nuevas: `ceniza_volcanica`, publicada en el *Journal of Applied Volcanology*
  ([doi:10.1186/s13617-026-00176-5](https://doi.org/10.1186/s13617-026-00176-5)); `skewt_golfo`,
  un termodiagrama de un sondeo real; `reflectancia_vegetacion`; `mosaico_penrose`, un mosaico
  hecho por recursión; `lupa`, que amplía parte de una gráfica; `marcas_geometria`, y `rutherford`, cuatro trayectorias
  calculadas con su fórmula.
- `lib/geometria.mg`: ángulo recto, ángulos, segmentos iguales y paralelas, pedidos con sus puntos.
- Los mapas de `lib/` tienen la mitad de vértices, sin cambio visible a tamaño de figura.
- `skills/figuras-mg/` reúne el contexto para que un agente de IA escriba figuras en MetaGráfica.
- La galería muestra el código con resaltado de sintaxis.
