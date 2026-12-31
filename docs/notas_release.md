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

`mg figura.mg` produce ahora un **PDF**, con la Times incrustada. El lenguaje gana funciones propias,
cuentas con puntos, recorte (`clip`) y transformaciones de trayectos. Y los errores dicen dónde están y, muchas
veces, cómo arreglarlos.

**Si vienes de la 3.1.0:** de los 31 ejemplos de esa versión, 29 compilan sin tocarlos. Pero algunas figuras
cambian sin dar error; esas van primero.

### ⚠️ Lo que cambia el dibujo sin dar error

- **Sin `world_window`, se dibuja en centímetros.** Antes la ventana iba de 0 a 1, y esas figuras salen ahora
  diminutas. Con `world_window 0 1 0 1` quedan como estaban.
- **Con `world_window` y sin `display_size`**, el lienzo toma la proporción de la ventana, con 10 cm en el lado
  mayor. Antes era siempre de 10 × 10 cm.
- **`p += { … }` añade los puntos tal cual.** Antes, con dos o más, el primero se descartaba y los demás eran
  desplazamientos desde el final de `p`. Las curvas (`sine`, `smooth`, `&otra`) se siguen soldando; para soldar un
  bloque, dale nombre y usa `+= &tramo`.
- **En un `{ }` el espacio separa los valores, también junto a un `-`.** `{ a-1 b-1 }` son dos valores; antes
  eran cuatro. `{ a -1 }` siguen siendo dos, y `{ a - 1 }` es un error que pide aclararlo. Vale igual en `translate x-1 0`.
- **Un índice sin llaves toma un solo carácter o símbolo**, como en LaTeX. `$x^2+1$` ya no sube el «+1», pero
  `$x^10$` y `$x_ij$` necesitan llaves, `$x^{10}$`. El compilador avisa donde parece que faltan.
- **Un trayecto se evalúa donde se escribe**, como una variable; antes, al dibujarlo. Cambia algo si reasignas una
  variable entre los dos momentos.
- **Los trayectos que declara una `struct` son suyos.** Antes reemplazaban sin aviso a otro del mismo nombre.
- **`smooth` dobla de otro modo.** Pasa por los mismos nodos, pero ya no hace una S en los extremos, y
  `smooth(closed=true)` cierra suave en vez de dejar una esquina.
- **Dentro de un `plot`, `smooth`, `sample`, `point_at` y `angle_at` miden en la página** y no en las unidades de los datos.
- **Los exponentes bajan a la altura de TeX.** El ancho del texto no cambia.
- **Las esquinas agudas salen en punta también en SVG**, como en EPS y PDF.
- **`-`, `'` y `` ` ``** son guion, apóstrofo recto y acento grave también en EPS. Para un signo menos en tu texto,
  escribe `−` (U+2212); los números de los ejes ya lo llevan.

### ⚠️ Lo que ahora hay que escribir de otro modo

- **`mg figura.mg` da `figura.pdf`, no `figura.eps`.** Para el formato anterior: `mg figura.mg figura.eps`.
- **Los trayectos van sin la palabra `path`**: `v = { }`, `v += { x y }`. `path v = …` compila todavía, con un aviso, y
  dejará de aceptarse. Un nombre no puede ser variable y trayecto a la vez, y `v += …` exige que `v` exista.
- **Una extensión de salida desconocida es un error.** `mg figura.mg out.sgv` escribía un EPS con ese nombre.

### ⚠️ Lo que se aceptaba en silencio y ahora es error

En todos estos casos la figura salía mal o incompleta:

- **Bloques vacíos:** una primitiva o un `text` sin coordenadas.
- **Puntos de más o de menos** en `grid`, `axis`, `fit` y `sine`, que llevan dos.
- **Argumentos que no se usan, sobran o se repiten:** `dot(r=2)` dibujaba con radio 1 (es `size=`). También
  `marker_size=` sin `marker=`.
- **Valores fuera de su lista:** `yscale="lgo"` daba un eje lineal, y `"sanserif bolt"` salía sin negrita. El mensaje dice cuáles valen.
- **Un texto o una lista donde va un número:** `circle("3")` tenía radio 0. `==` y `!=` comparan ahora textos.
- **Cuentas sin resultado:** dividir entre cero, o elevar un negativo a un exponente fraccionario.
- **Colores que no pueden ser:** `polygon(fill="none")` salía relleno de negro (para un contorno cerrado,
  `polyline(closed=true)`), y `color "none"` dibujaba el trazo.
- **En un `plot`:** un segundo `xaxis`, `yaxis` o `legend`, y un dato en cero o negativo sobre un eje logarítmico.
- **Nombres y ventanas:** una `struct` con nombre de comando, reasignar `pi`, `true` o `false`, y una `world_window`
  invertida o de lado cero.

### Novedades del lenguaje

**Cálculo**

- **Funciones propias**: `V(x) = a*x^2 - 1`, y también con puntos, `medio(A, B) = (A+B)/2`.
- **Los puntos se suman**: `(A+B)/2`, `A + 0.5*(B-A)`, y `length(B-A)` da la distancia.
- **`min(a, b, …)` y `max(a, b, …)`.**

**Trayectos**

- **`rotate`, `scale`, `translate` y `shear`** sobre un trayecto o un punto: `q = rotate(&p, 30)`, `C = rotate((2.7, 0), 40)`.
- **Un trayecto vale dentro de las llaves**: `polyline { 0 0  &p  5 5 }`, `{ &a  reverse(&b) }`.
- **`circle`, `ellipse` y `rectangle` se guardan como trayectos**: `c = circle(2) { 0 0 }`.
- **`smooth(&nodos)`** suaviza un trayecto que ya tienes.

**Dibujo**

- **`clip(&p) { … }`** dibuja solo dentro de una forma.
- **`brace`**: una llave que abarca un tramo, con ganchos que no se deforman al cambiar la escala.
- **`cap` y `join`**: los extremos y las esquinas de una línea. `join="round"` quita el pico de una esquina aguda.
- **`legend(fill="white")`**: un fondo para que la malla no cruce la leyenda.
- **`rule` hereda** el color, el grosor y el trazo del bloque donde está escrito.

**Texto**

- **`text("$A$", side="top-right") { A }`** pone el rótulo a un lado del punto, a los puntos tipográficos que diga `side_gap` (3 si no se dice).
- **Escapes**: `\{`, `\}`, `\$`, `\\` y `\/` dan el carácter tal cual. `m/s` se escribe `m\/s`: sin el escape, `/s` cambia la fuente.
- **`\degree` y `\circ`**, así que `$25^\circ$` también funciona.
- **`/b` e `/i` respetan la familia que puso `font`.** Con `font "sanserif"`, la negrita salía en Times.

### PDF

- **Las cuatro caras de Times van incrustadas**, como Nimbus Roman, que tiene los mismos anchos. Helvetica y Courier
  siguen sin incrustar, y en EPS tampoco lo está ninguna fuente de texto.
- **El texto se copia y se busca completo**: se perdían las letras de las fórmulas.
- **Los archivos van comprimidos**: 29 ejemplos de la 3.1.0 pasan de 2.8 MB a 430 KB, con la fuente incluida.

### Mensajes de error

- **Dicen dónde**: `archivo:línea:columna`, y si el fallo está en una `struct`, una función o un trayecto, desde dónde se usó.
- **Sugieren el arreglo** en los tropiezos frecuentes: comentarios de otro lenguaje (`#`, `//`), un `&trayecto` fuera
  de lugar, un `for` dentro de las coordenadas.
- **Avisos nuevos**, que no detienen la compilación: una figura que no dibuja nada, una `world_window` que deja casi
  todo el lienzo en blanco, un `polyline` que recibe una curva de `sine` o `smooth` (se dibuja con `bezier`) y un
  `color = "red"` que crea una variable en vez de fijar el color (va sin el signo igual).
- **`mg -h`** da por fin instrucciones de uso.

### Correcciones

- **`\omega` dibujaba «!»** en los tres formatos. Si publicaste una figura con ω, recompílala.
- **Dentro de `$…$`, `°`, `µ`, `±`, `·`, `²`, `%`, `#`, `&` y `\$` salían como otra letra**, sin aviso.
- **Una fórmula o un cambio de tamaño podían cambiar la fuente** del resto del documento, en EPS y en PDF.
- **Varias negritas e itálicas salían en EPS en otra fuente**, y con los acentos cambiados.
- **Las fórmulas de un SVG salían en sans-serif y encimadas en Inkscape** y otros visores que no cargan fuentes incrustadas.
- **Índices dentro de índices y fracciones:** `$x_{n^2}$`, una fracción dentro de un índice y una fracción en un texto
  de varios renglones quedan en su sitio.
- **`c = "red"` seguido de `color c`** dibujaba en negro; igual con `align`, `dash` y `font`. Por eso no hacía nada el
  `grid_color=` de los mapas.
- **`Ł`, `ł` e `ı` desaparecían del PDF** en sans-serif y monoespaciada. Ahí siguen sin poder dibujarse, pero ahora avisa.
- **`prisma`, de `lib/pseudo3d.mg`, salía como una caja abierta** con acimut positivo.
- **El compilador se cerraba sin mensaje** al invertir un trayecto sobre sí mismo o al no poder escribir el SVG.

### Ejemplos y herramientas

- **Nueve figuras nuevas.** `ceniza_volcanica` está publicada en el *Journal of Applied Volcanology*
  ([doi:10.1186/s13617-026-00176-5](https://doi.org/10.1186/s13617-026-00176-5)). Las otras: `skewt_golfo`,
  `reflectancia_vegetacion`, `mosaico_penrose`, `rutherford`, `lupa`, `camaras`, `path_transform` y `marcas_geometria`.
- **`lib/geometria.mg`**: ángulo recto, ángulos, segmentos iguales y paralelas, pedidos con sus puntos.
- **Los mapas de `lib/`** tienen la mitad de vértices, sin cambio visible a tamaño de figura.
- **`skills/figuras-mg/`** reúne el contexto para que un agente de IA escriba figuras en MetaGráfica.
- **La galería** muestra el código con resaltado de sintaxis.
