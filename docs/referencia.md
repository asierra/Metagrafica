# MetaGráfica — referencia del lenguaje

Esta referencia puede leerse **de corrido una vez** o consultarse mientras se construye una nueva figura. Las tablas del final
son el resumen.

---

## 1. Qué es

Describes *qué es la figura* y `mg` la compila:

```bash
mg figura.mg              # → figura.pdf
mg figura.mg salida.svg   # el formato lo elige la extensión: .pdf .svg .eps
```

Un archivo mínimo genera salida sin necesitar preámbulo:

```octave
circle(1) { 0 0 }
polyline { 0 0  2 1 }
```

**Lo que MG no es.** No es un lenguaje de programación de propósito general:
tiene variables, expresiones, `for`, `if` y poco más. No analiza datos — `polybar` recibe
intervalos ya contados, no observaciones; para llegar de una hoja de cálculo a un `.mg` está
`tools/hist2mg.py`. No hace 3D —lo de [§13](#13-escenas-pseudo-3d) es una cámara que proyecta,
sin superficies ocultas ni iluminación—. No compone párrafos.

---

## 2. El lienzo y las unidades

```octave
display_size 12 8              % tamaño FÍSICO del dibujo, en centímetros
world_window -1 11 -2 6        % región visible del plano: xmin xmax ymin ymax
font_size 9                    % cuerpo de letra en puntos tipográficos
```

`display_size` es el tamaño del recuadro que ocupa la figura al embeberla en otro documento
—no el de una página—, en centímetros.

El orden de `world_window` es **xmin xmax ymin ymax**, no el `x0 y0 x1 y1` de SVG o
PostScript, y hace falta xmin < xmax y ymin < ymax: una ventana con ancho o alto cero, o
invertida, es error. Invertirla no reflejaría el eje; giraría la figura entera. (Dentro de un
`struct` es distinto: ahí invertir un eje de su ventana local sí lo refleja, y vale.)

**Si no declaras `world_window`, dibujas en centímetros**, con el origen en la esquina inferior izquierda:

```octave
display_size 8 5
circle(2) { 4 2.5 }            % radio de 2 cm, en el centro del lienzo
```

Declárala cuando te convengan otras unidades, u otro origen: radios terrestres, metros, el cero en el centro. Si
repites en ella las medidas del lienzo, sobra; y si más tarde cambias una y no la otra, el dibujo se encoge
o se corta.

Al revés, **con `world_window` y sin `display_size`** el lienzo toma la proporción de la ventana, con el lado mayor de
10 cm. Es cómodo para un boceto; para publicar, declara el tamaño que vas a necesitar.

**Dos clases de cantidad, y no se mezclan:**

| clase | unidad | qué es | ejemplos |
|---|---|---|---|
| **de mundo** | las de `world_window` | se transforma con el sistema de coordenadas | coordenadas, radio de `circle`, `xstep` de `grid` |
| **física** | puntos tipográficos (pt) | inmune a la ventana y a las transformaciones | `line_width`, `font_size`, radio de `dot`/`marker`, `hatch_gap`, y todo el mobiliario de `plot` (`margin`, `tick_size`, `col_widths`…) |

Por eso `dot` es el marcador correcto dentro de una gráfica deformada: cae donde debe y no
se convierte en elipse.

> ⚠️ **Si no ves nada, o ves la figura a medias, mira `world_window` antes que nada:** es un
> recorte fijo, no se ajusta a tus datos. Es el tropiezo nº 1 ([detalle](#15-errores-comunes)).

**El motor es isométrico:** la escala es la misma en x y en y. Si la proporción de
`world_window` no coincide con la de `display_size`, la figura queda centrada con márgenes
(*letterbox*); para llenar el lienzo, iguala las dos proporciones.

> 🔑 **Y de ahí sale la regla para elegir herramienta.** `world_window` sirve cuando los dos
> ejes **comparten unidad** —un plano, una órbita, un mapa, una figura geométrica—, porque
> ahí la isometría es justo lo que quieres. Si x e y miden cosas distintas, o sus rangos
> difieren por más de dos o tres veces, la misma escala en ambos aplasta la figura contra un
> borde: `world_window 0 1 0 6` en un lienzo de 12 × 8 cm deja el eje x entero en 1.3 cm.
> Para eso está `plot` ([§11](#11-gráficas)), que mapea datos a una caja y estira cada eje
> por separado. **No es un atajo para hacer gráficas: es el sistema de coordenadas correcto
> cuando los ejes no son comparables** — y trae ejes, marcas y rótulos de paso.

> 💡 **`plot` es la excepción, y es deliberada.** Un `plot` mapea sus **unidades de datos** a
> su caja, y ahí x e y se estiran por separado: segundos contra voltios no tienen una
> proporción común que respetar. Lo isométrico gobierna el **plano de la figura**
> —centímetros contra unidades de mundo—; el mapeo de datos de un `plot` es otra cosa
> ([§11](#11-gráficas)).

> ⚠️ **Achicar `display_size` no achica el texto** — lo agranda relativamente ([detalle](#15-errores-comunes)).

---

## 3. Trayectos

Un **punto** es una pareja de coordenadas; un **trayecto** (path) es una lista de puntos. Es
la estructura de datos básica del lenguaje: casi todo lo que se dibuja consume un trayecto,
y esa lista puede escribirse literal, construirse con operaciones, o nombrarse y reusarse.

La forma corriente es el **bloque literal** que lleva cada primitiva:

```octave
polyline { 0 0  1 2  3 1 }
```

Pero un trayecto también es un **valor** con nombre propio, que se pone
con `=`, como a una variable, y se pasa a una primitiva anteponiéndole `&`:

```octave
perfil = { 0 0  1 2  3 1  4 0 }
polyline(&perfil)                          % dibujarlo…
polygon(&perfil)                           % …o rellenarlo, es el mismo trayecto
```

**Un trayecto es la misma lista de puntos, la interprete quien la interprete.** Por eso
`&perfil` sirve igual a `polyline` (lo traza), `polygon` (lo rellena) o `polybar` (lee cada
punto como el tope de una barra) — cada primitiva lo lee a su manera.

Un nombre es un trayecto **o** una variable, no las dos cosas: `perfil = 3` después de lo de arriba da error.

> Hasta la versión 3.1 se escribía `path perfil = { … }`. Todavía se acepta, con un aviso.

Con eso basta para dibujar. Un trayecto además se puede **operar** —encadenar, espejar,
suavizar, muestrear— y eso vive aparte, en §10: no hace falta para empezar.

> ⚠️ **`&trayecto` va como PRIMER argumento, siempre**, y el resto nombrado detrás:
> `dot(&p, size=2)` ✅, `dot(2, &p)` ❌ ([detalle](#15-errores-comunes)).

---

## 4. Primitivas

Cada primitiva lleva sus **coordenadas entre `{ }`** y sus **argumentos entre `( )`**. El
bloque es **obligatorio y no puede ir vacío**, y lo mismo vale para `text`: no hay un «punto
actual» del que tomar la posición, así que `circle(2)` o `text("hola")` solos son error. Las
únicas formas sin bloque son las que llevan su posición en los argumentos: `rectangle(w=, h=,
at=)` y la de trayecto, `polyline(&p)` ([§10](#10-álgebra-de-trayectos)).

```octave
polyline { 0 0  1 2  3 1 }                 % polilínea abierta
polyline(closed=true) { 0 0  1 0  1 1 }    % contorno cerrado, sin repetir el vértice
polygon { 0 0  1 0  1 1 }                  % relleno
rectangle { 0 0  4 3 }                     % dos esquinas opuestas
rectangle(w=4, h=3, at=(2, 1.5))           % …o centro + tamaño (at = centro; solo w = cuadrado)
circle(2) { 5 5  9 5 }                     % un círculo por punto; 2 = radio (mundo)
ellipse(3, 1.5) { 5 5 }                    % radios x, y
arc(2, from=0, to=120) { 0 0 }             % grados, positivo = antihorario
arc(4, 2, from=270, to=450) { 0 0 }        % arco ELÍPTICO (rx, ry); también rx=, ry=
dot(2) { 1 1  2 3 }                        % disco de radio FÍSICO 2 pt
marker(3, shape="cross") { 1 1 }           % símbolo de radio físico
bezier { 0 0  1 2  3 2  4 0 }              % p0 c1 c2 p1 [c1 c2 p2 …]  (3k+1 puntos)
smooth { 0 0  1 2  3 1  4 3 }              % NODOS: las tangentes las deriva el compilador
polybar(width=0.5) { 1 3  2 5  3 4 }       % cada punto es el centro superior de una barra
sine(half_cycles=2, amplitude=1) { 0 0  4 0 }
```

> ⚠️ **El `{` va en la MISMA LÍNEA que la primitiva.** Por dentro, tanto los `( )` como los
> `{ }` pueden ocupar cuantas líneas quieras; lo que no puede haber es un salto de línea
> **antes** del `{` ([detalle](#15-errores-comunes)).

`polyline`, `polygon` y `bezier` admiten **subtrayectos disjuntos** separados por `;`:

```octave
polyline { 0 0  1 1 ;  2 0  3 1 }          % dos trazos, mismo estilo
```

En el bloque, una coordenada puede ser un par de escalares (`x y`) **o un punto** —con nombre,
`A = (1, 1)`, o calculado, como el que devuelve `point_at` (§10)—, y se mezclan:

```octave
marker(shape="x") { point_at(&curva, 0.5) }   % un punto directo
polyline { 0 0  (p)  5 5 }                     % escalares y un punto p mezclados
```

Vale igual en todos los bloques de coordenadas: `p = { … }`, `p += { … }`, `smooth { … }`,
`sine`, `text`, `place`, `fit`, `grid` y `axis`. Para números escritos a mano basta `x y`; los puntos
son para los calculados y los que tienen nombre. La excepción es `bezier`, que no admite puntos.

También cabe un **trayecto con nombre**, de uno o más puntos. `&p` pone ahí los suyos, tal cual:

```octave
A = (0, 0)
orilla = { 1 1  2 3  4 4 }
polygon(fill="lightyellow") { A  &orilla  4 0 }   % A, los tres de orilla, y 4 0
```

Un punto se escribe sin `&` y un trayecto con `&`, aunque tenga un solo punto.

```octave
base = { 1 1  3 3  5 1 }
corte = { point_at(&base, 0.25)  point_at(&base, 0.75) }        % une dos puntos calculados
polyline(&corte, dash="dashed")
```

**Formas de `marker`:** `circle`, `square`, `diamond`, `cross`, `x`, `triangle`, `arrow`,
`circle-dot`. También el nombre de un `struct` propio. `dot(r)` es el atajo del disco y no
lleva `shape=`.

⚠️ **Un punto de color se pide con `fill=`, no con `color=`.** Como en todo el lenguaje, `color` es la
línea y `fill` el relleno; en `dot` y `marker`, `color=` solo da el símbolo **abierto**, que sirve para
distinguir dos series:

```octave
dot(3) { 1 1 }                             % disco negro, aunque antes haya un color "red"
dot(3, fill="red") { 2 1 }                 % disco rojo
dot(3, color="red") { 3 1 }                % círculo rojo ABIERTO
```

**Flechas y marcadores SOBRE una línea.** Esto es lo que se busca casi siempre, y **no** se
hace estampando un `marker` aparte en la punta: `polyline`, `arc`, `ellipse` y `circle` los llevan
como atributo y los colocan y **orientan solas**.

```octave
polyline(marker_end="arrow") { 1 2  4 2 }                       % punta al final
polyline(marker_start="arrow", marker_end="arrow") { 1 1  4 1 }  % en los dos extremos
polyline(marker="circle", marker_size=2) { 5 1  6 2  7 1 }       % en TODOS los vértices
polyline(marker_end="arrow", marker_end_shift=0.3) { 5 2  7 2 }  % retrasada sobre la línea
```

| atributo | |
|---|---|
| `marker_start` / `marker_mid` / `marker_end` | dónde: primer vértice, intermedios, último |
| `marker` | la forma **en todos** los vértices (o solo la forma, si hay `marker_at`) |
| `marker_size` | radio **físico**, en pt |
| `marker_color` / `marker_fill` | color; por default el marcador **hereda el de su línea** |
| `marker_orient` | `"auto"` (tangente, default), `"reverse"`, `"fixed"`, o un ángulo |
| `marker_start_orient` / `marker_end_orient` | lo mismo, para un solo extremo |
| `marker_start_shift` / `marker_end_shift` | correr el marcador a lo largo de la línea |

Los ajustes necesitan un marcador que ajustar: `marker_size=` sin ninguno es error, y
`marker_start_orient=` pide `marker_start=`.

`marker_mid` y los `_shift` son solo de `polyline`. Las **curvas** (`bezier`, `smooth`, `sine`) no
llevan marcadores: se ponen en una polilínea fina sobre la misma curva, que además la dibuja.

```octave
curva = smooth { 1 1  2 2  3 1  4 2 }
polyline(sample(&curva, 60, curve=true), marker_end="arrow")
```

La flecha se **orienta a la tangente local** sin que se lo pidas, así que una línea quebrada o
un arco la reciben bien girada — por eso estampar un `marker` suelto en la punta es peor: hay
que repetir la coordenada y calcular el ángulo a mano.

**Dónde se ancla el marcador, que depende de la forma.** Medido:

| forma | se ancla por | rebasa el vértice |
|---|---|---|
| `arrow` | **la punta** | nada: la punta cae *en* el vértice y el cuerpo queda atrás |
| `circle`, `square`, `diamond`, `triangle`, `cross` | **el centro** | `marker_size` pt |

⚠️ **Con una forma simétrica, medio marcador se sale por delante del vértice.** Si la línea
termina justo contra una caja o contra otro dibujo, el marcador la invade `marker_size` pt. Solo
se nota ampliando; a tamaño completo pasa por buena. Una flecha **no** tiene ese problema.

Para retirarlo hay dos caminos. El directo es acortar la línea, y como `marker_size` es una
cantidad **física** y las coordenadas son de **mundo**, hay que convertir. La escala es la **menor** de las dos razones entre lienzo y ventana, porque
el motor hace caber las dos ([§2](#2-el-lienzo-y-las-unidades)):

```octave
display_size 12 6
world_window 0 10 0 5
escala = min(12/10, 6/5)               % cm por unidad de mundo: la menor, no la de x
retiro = 5/72*2.54 / escala            % marker_size (pt) -> unidades de mundo
rectangle { 6 1  9 4 }
polyline(marker_end="circle", marker_size=5) { 1 2.5  6-retiro 2.5 }
```

**`marker_start_shift` / `marker_end_shift`** es el otro camino, y su unidad no es obvia: **es
una fracción del segmento del extremo**, interpolando desde el vértice contiguo hacia el vértice
del marcador. **El default es 1** —el marcador en su vértice—, `0` lo lleva al vértice contiguo,
`0.5` al punto medio de ese segmento y un valor mayor que 1 lo extrapola más allá. En un trayecto
de tres o más puntos actúa solo sobre el **último** segmento (o el primero, para `marker_start`),
no sobre el recorrido entero.

**Marcadores sobre un arco o una elipse (`marker_at`).** `arc`, `ellipse` y `circle` aceptan
marcadores en posiciones **paramétricas**, no solo en los extremos, cada uno orientado a la
tangente local:

```octave
ellipse(3, 5, marker="arrow", marker_at=[0, 180]) { 0 0 }   % flechas de sentido
arc(2, from=0, to=180, marker="arrow", marker_at=45) { 0 0 } % un solo ángulo, sin lista
```

Los valores van en **grados**, el mismo parámetro que `from`/`to` de la propia primitiva (no
son `t ∈ [0,1]` como en `point_at`/`sample`, que recorren por longitud de arco). Con `marker_at`
presente, `marker=` es solo la **forma**: los extremos hay que pedirlos aparte con
`marker_start`/`marker_end`. ⚠️ En una elipse los ángulos paramétricos **no** quedan
equiespaciados sobre la curva. Un marcador es de tamaño **físico** y de un solo color; para
estampar una struct completa con sus colores, sobre el mismo arco, va `place(..., at=)`.

**Recortar un arco: dibujar solo el tramo que se ve.** `from`/`to` no se normalizan —el
barrido es `to − from`, puede pasar de 360° y empezar donde sea—, así que un `arc` es la
manera de trazar *parte* de una elipse: por ejemplo la mitad de una órbita que no queda
tapada por el planeta. Y los ángulos del corte se calculan **en el propio `.mg`**, porque el
evaluador trae trigonometría ([§7](#7-expresiones-y-control-de-flujo)): no hay que medir
sobre el dibujo ni partir la curva a mano.

```octave
% Órbita de semiejes a, b concéntrica con un globo de radio R. El tramo oculto es el
% que va por detrás Y cae dentro del disco; los cruces salen de |P(t)|² = R².
s  = sqrt((R*R - a*a)/(b*b - a*a))
tc = deg(asin(s))                               % el semiángulo, en grados
arc(a, b, from=180+tc, to=540-tc) { 0 0 }   % se salta el tramo t ∈ (180−tc, 180+tc)
```

Los extremos del trazo caen sobre el limbo **por construcción**, sin ajustar nada, porque el
círculo del globo y la ecuación comparten centro y radio. Nótese que esto no es un problema
de intersección de contornos —el álgebra de trayectos ([§10](#10-álgebra-de-trayectos)) no
ayudaría—: la oclusión es cuestión de profundidad, y en 2-D hay que decidir **cuál** mitad va
detrás. Figura completa en [`examples/orbita_polar.mg`](../examples/orbita_polar.mg).

**`compound`** une varias primitivas en **un solo** trazo relleno:

```octave
compound(fill="orange") { circle(2) { 0 0 }   circle(1) { 0 0 } }
```

### `clip` — dibujar solo dentro de una forma

La forma va entre paréntesis, y lo que se recorta, entre llaves:

```octave
disco = circle(2) { 0 0 }
clip(&disco) {
    for x = -4 to 4 step 0.5 { polyline { x -3  x+2 3 } }
}
bezier(&disco)                               % el contorno, si lo quieres
```

Recorta todo: líneas, rellenos, texto y structs. La forma puede ser cualquier trayecto —uno abierto se cierra
solo—, con nombre o escrito ahí mismo, `clip(rectangle { 0 0  4 3 }) { … }`. **No se dibuja.** El color y las
transformaciones de dentro no salen del bloque, y un `clip` dentro de otro deja lo que está en los dos.

Dentro de un `plot` la forma va en datos. Es como se corta en el marco una curva que se sale de él:

```octave
plot(x=(0,10), y=(0,5), box=(1,1, 9,6), frame=true) {
    v = { }
    for i = 1 to 100 { v += { i/10 10/i } }
    clip(rectangle { 0 0  10 5 }) { polyline(&v) }
}
```

**El área entre dos curvas** sale sin calcular dónde se cruzan: rellena lo que está debajo de una y recorta con lo que está
encima de la otra. Cada una se cierra con dos puntos fuera del dibujo:

```octave
f = { }   g = { }
for i = 0 to 100 {
    x = i/10
    f += { x sin(x) }
    g += { x 0.5*cos(2*x) }
}
clip({ &g  10 9  0 9 }) { polygon(fill="lightyellow") { &f  10 -9  0 -9 } }
```

Pinta solo donde `f` va por encima de `g`. Para el resto, otro `clip` con las dos cambiadas y otro color.

`clip` solo afecta al dibujo: no devuelve un trayecto con la parte que queda. Figura completa en
[`examples/lupa.mg`](../examples/lupa.mg).

### `brace` — la llave que abarca un tramo

Abarca de un punto a otro y saca su cúspide hacia el costado. Cada **par** de puntos es un
vano, como en `rectangle`:

```octave
brace(depth=8) { 3 1   3 5 }                % vertical, cúspide a la izquierda
brace(depth=8, tip=0.25) { 6 1   6 5 }      % cúspide a un cuarto del vano
brace(depth=6) { 9 5   12 5 }               % en cualquier dirección
```

Las dos cantidades son de naturaleza distinta, y ahí está lo que hay que entender:

| | |
|---|---|
| el **vano** (los dos puntos) | coordenadas de **mundo** — es un dato de la figura |
| `depth` | **puntos**, como `marker_size` — es tipografía |
| `tip` | fracción del vano, en (0,1); default 0.5 |

Así una llave que abarca de 24.5 % a 44 % de reflectancia crece y se encoge con la ventana,
y su gancho no. Hereda `color`, `line_width` y `dash` como cualquier primitiva.

> **El costado sale del ORDEN de los dos puntos**, no de una bandera ni del signo de `depth`
> (que debe ser positivo, y si no es un error). La cúspide cae 90° a la izquierda de la
> dirección del vano, así que **intercambiar los dos puntos voltea la llave**.

> ⚠️ **Una llave alta y delgada no es una llave escalada.** Es una llave con el vástago más
> largo y los ganchos **del mismo tamaño**, y por eso `brace` es una primitiva y no una struct
> de biblioteca: una struct se coloca con `fit(stretch=true)`, que le deformaría los ganchos.
> Por la misma razón la llave no se estira bajo un `scale` anisótropo — solo se mueven sus
> extremos.

> Si el vano es demasiado corto para la profundidad pedida, el gancho **se achica solo** (hace
> falta medio vano por encima y por debajo de la cúspide). Una llave muy corta sale poco
> profunda, que es lo que haría un tipógrafo.

> ⚠️ **No lleva rótulo**, a propósito: el texto va en un `text()` aparte. Meterlo dentro
> obligaría a decidir alineación, separación y giro, y eso es composición de página — es tuya.

---

## 5. Estilo: dos registros

Es el punto donde más se tropieza, así que conviene tenerlo claro desde el principio.

**Sentencia de estado** — vale desde donde aparece hasta que otra la cambie:

```octave
color "red"
line_width 0.8
polyline { 0 0  1 1 }      % roja
polyline { 1 1  2 0 }      % también roja
```

Va **sin signo igual**: `color = "red"` no fija el color, crea una variable llamada `color`. Es
válido si luego la usas (`polyline(color=color) { … }`); si nadie la lee, MG avisa.

**Atributo por-primitiva** — vale solo para esa primitiva:

```octave
polyline(color="red", line_width=0.8) { 0 0  1 1 }
polyline { 1 1  2 0 }      % NO es roja
```

| se puede como sentencia | y como atributo de cualquier primitiva |
|---|---|
| `color`, `fill`, `line_width`, `dash`, `cap`, `join`, `hatch`, `hatch_gap`, `gradient`, `gradient_angle`, `outlinefill`, `font`, `font_size`, `align`, `valign` | `color=`, `fill=`, `line_width=`, `dash=`, `cap=`, `join=`, `hatch=`, `hatch_gap=`, `hatch_angle=`, `gradient=`, `gradient_angle=` |

> ⚠️ **`outlinefill`, `font`, `font_size`, `align` y `valign` no son atributos de estilo
> genéricos:** `polyline(align="center")` es error. Pero **`text()` sí los acepta**, porque
> ahí no son estilo prestado sino argumentos propios suyos —
> `text("m", align="center", font="italic", font_size=9) { 5 1 }` es correcto.
> Son dos cosas distintas con la misma pinta: el **atributo de estilo**, que vale en toda
> primitiva, y el **argumento propio** de una primitiva concreta (como `shape=` en `marker`
> o `closed=` en `polyline`). `outlinefill` no vale en ninguna de las dos formas: el
> contorno sobre relleno se pide dando `color=` junto a `fill=`.

**Relleno y contorno.** `fill=` enciende el relleno; `color=` es el trazo. Juntos = relleno
contorneado. `fill="none"` apaga el relleno. No hay `color="none"`: para un relleno sin contorno, da
`fill=` sin `color=`.

> ⚠️ **`fill="none"` no vale en `polygon`, y es error.** Un polígono **rellena por
> definición** —es justamente lo que lo distingue de una polilínea cerrada—, así que
> apagarle el relleno se contradice con la primitiva. La forma de pedir un **contorno
> cerrado sin relleno** es `polyline(closed=true)`, que además no repite el primer
> vértice al final. Hasta el 2026-08-06 `polygon(fill="none")` se aceptaba en silencio y
> salía **relleno de negro** (y sin `color=`, además sin contorno).

**Colores:** los **148 nombres CSS** (`"steelblue"`, `"orange"`…), `"#rrggbb"`, o
`gray(0.4)`. Sin excepciones: `green` y `orange` valen lo que valen en CSS. La forma con `#` lleva
siempre seis dígitos: `"#f00"` no vale.

**Líneas:** `line_width` en pt. `dash` acepta `"solid"`, `"dashed"`, `"dotted"`,
`"longdashed"`, `"shortdashed"`, `"dashdot"`, `"dashdotdot"`.

`cap` es la forma de los extremos: `"butt"` (corte en el nodo, el normal), `"round"` o `"square"` (sobresale medio
grosor). `join` es la de las esquinas: `"miter"` (en punta, la normal), `"round"` o `"bevel"` (cortada). Si una esquina
aguda saca un pico largo, `join="round"` lo quita. Los marcadores y la raya de `\frac` no los heredan.

**Degradados:** `gradient` acepta una **lista de colores** —las paradas, repartidas por igual a
lo largo del eje— y `gradient_angle` el ángulo en grados, 0 = izquierda→derecha:

```octave
rectangle(gradient=["orange", "#D93622", "black"], color="black") { 0 0  10 2 }
rectangle(gradient=[gray(0.8), gray(0.3)], gradient_angle=90) { 0 3  10 5 }
```

> ⚠️ **El ángulo es el de la PÁGINA, no el de la figura.** Un rectángulo girado 30° con
> `gradient_angle=0` sigue degradando de izquierda a derecha en el papel. Es la misma regla que
> `hatch_angle`, y no un descuido: son las dos maneras de rellenar un área con algo que no es un
> color plano, y las dos se orientan respecto de la hoja.

`gradient` y `hatch` son **la misma ranura**, así que un `gradient=` por-primitiva pisa un `hatch`
ambiente y se restaura al salir, como cualquier atributo. Darlos **juntos en la misma primitiva**
es error: ahí no hay orden que interpretar. Con `color=` al lado, el degradado se contornea, igual
que un `fill=`. Ver [`examples/espectro.mg`](../examples/espectro.mg).

**Tramas:** `hatch` acepta un **ángulo libre** en grados o un estilo nombrado
(`"hatch"` 45°, `"hatchback"` 135°, `"crosshatch"` ambas). `hatch_gap` es la separación en
pt; `hatch_angle` es la **orientación base** (desacopla el ángulo del tipo, como `hatch_gap`
desacopla el paso): en `"crosshatch"` gira toda la rejilla, así que `hatch_angle=0` la
**endereza** a 0°+90°. La trama usa el **color de relleno** (`fill=`, no `color=`, que
contornea el borde); no hay `hatch_color`.

---

## 6. Texto y matemáticas

```octave
text("masa del electrón", align="center") { 5 1 }
```

Argumentos: `align` (`"left"`/`"center"`/`"right"`), `valign`
(`"baseline"`/`"top"`/`"middle"`/`"bottom"`), `font_size` (alias `size`), `color`, `font`.
Las familias de `font` son `"roman"`, `"sanserif"` y `"courier"`, solas o con `bold` e `italic`
(`"sanserif italic"`); `"bold"` o `"italic"` a secas son de la romana.

**Junto a un punto**, `side=` dice de qué lado va el rótulo:

```octave
A = (1, 1)   B = (4, 1)
dot(3) { A B }
text("$A$", side="left") { A }
text("$B$", side="top-right") { B }
text("base", side="bottom", side_gap=6) { (A+B)/2 }
```

Los lados son `"top"`, `"bottom"`, `"left"`, `"right"` y las cuatro esquinas, `"top-left"`, `"top-right"`, `"bottom-left"` y
`"bottom-right"`. La separación, `side_gap`, va en **puntos** (3 si no la pones), como la letra, así que no cambia con la
escala de la figura. Sin `side`, el texto empieza en el punto mismo. `side` ya decide `align` y `valign`: juntos dan error.

**Markup dentro de la cadena:**

| | |
|---|---|
| `/b` `/i` | negrita, itálica — de la familia vigente (la de `font`) |
| `/r` `/s` `/c` | romana, sans-serif, monoespaciada |
| `/n` | **rompe el renglón** (y baja lo que haga falta si hay una fracción) |
| `$…$` | modo matemático |
| `\alpha`, `\nabla`, … | símbolo (dentro o fuera de math) |
| `_x`  `^x`  `_{xy}`  `^{xy}` | sub y superíndice — **solo dentro de `$…$`** |
| `'` | prima (dentro de math) |
| `\frac{a}{b}` | fracción (numerador sobre denominador) — dentro de `$…$` |
| `\hat{n}` `\vec{v}` | acento sobre la base: versor y vector — dentro de `$…$` |
| `\,` `\;` `\!` `\quad` | ajuste fino de espacio math (fino, grueso, fino negativo, 1 em) |
| `\{` `\}` `\$` `\\` `\/` … | **escape**: el carácter tal cual, sin función |

> ⚠️ **La forma corta del índice (`^x`, sin llaves) toma UN carácter o UN símbolo**, como en
> LaTeX: `$x^2+1$` sube solo el 2. Para más de uno van llaves: `$x^{10}$`, `$x_{ij}$`,
> `$10^{-6}$`. Si escribes `$x^10$` sube solo el 1, y el compilador avisa; en `$a_nx$`, donde
> eso es lo que quieres, un espacio (`$a_n x$`) quita el aviso y no cambia el dibujo.
>
> Con llaves cabe cualquier cosa, incluidos otro índice (`$e^{x^2}$`) y una fracción
> (`$e^{-\frac{x^2}{2}}$`).

```octave
text("$\Delta T_1$/n(BT 10.3 - 12.3 $\mu/rm$)", align="center") { 5 1 }
```

Las matemáticas se componen con **Latin Modern Math**, que `mg` embebe en la salida: la
figura se ve igual en cualquier máquina, sin fuentes ni TeX instalados.

> ⚠️ **Va `/n` y no `\n`.** La barra invertida consume todo lo alfabético que sigue —así se
> leen `\alpha` y `\nabla`—, así que `"uno\ndos"` buscaría un símbolo llamado `ndos`.

#### El escape: cómo escribir un carácter que es sintaxis

Una barra invertida seguida de un carácter **no alfabético** significa *ese carácter, literal*.
Es la salida para los cinco que el marcado se reserva:

| escribes | sale | por qué hacía falta |
|---|---|---|
| `\{` `\}` | `{` `}` | sin escapar agrupan (`{/bnegrita}`) |
| `\$` | `$` | sin escapar abre y cierra el modo math |
| `\\` | `\` | sin escapar empieza un `\comando` |
| `\/` | `/` | sin escapar puede cambiar la cara tipográfica |

```octave
text("a\{b\}c y el precio \$5") { 1 2 }   % → a{b}c y el precio $5
text("5 m\/s") { 1 1 }                    % → 5 m/s
```

> ⚠️ **La barra `/` se come la letra que sigue si es una de éstas: `b e i g r s c t $ n`.**
> Es la lista de códigos de cara (más `/n`, el salto de renglón), y por eso `text("5 m/s")`
> dibuja **`5 m`**: `/s` se lee «sans-serif» y la `s` desaparece. Toca a casi toda unidad con
> barra —`m/s`, `J/g`, `cal/g`, `1/e`—, mientras que `W/m2` se salva de casualidad, porque `m`
> no está en la lista. Escribe `\/` y no hay ambigüedad.
>
> `mg` **avisa** cuando el cambio de cara queda al final de la cadena, que es donde no puede
> equivocarse. En medio (`v (m/s)`) no avisa: ahí es indistinguible de un cambio de cara
> intencional, así que la defensa es escribir `\/`.

Dentro de `$…$` un `\{` escapado no es un carácter cualquiera: es un **delimitador**, y recibe
el espaciado que le toca por abrir o cerrar, igual que `(` y `[`.

> Todavía **no hay llave extensible** —la que crece con lo que encierra—. `\{` da una llave del
> tamaño de la fuente. Para abarcar varios renglones o un rango del dibujo, hoy se dibuja a
> mano.

En un texto multilínea, `valign` alinea **el bloque entero**, no cada renglón.

### Espaciado matemático y fracciones

Dentro de `$…$` **el espaciado lo pone `mg`, no tú**: los espacios que escribas se ignoran y el
hueco entre símbolos sale de su papel —relación, operador binario, función—, como en TeX. Así
`$F = ma$` y `$F=ma$` se ven idénticos (el `=` recibe su espacio a ambos lados) y `$a + b$` separa
el `+` como binario, mientras que un `-` inicial (`$-x$`) va pegado por ser unario. Para el ajuste
fino que la regla no acierte hay cuatro comandos: `\,` (fino), `\;` (grueso), `\!` (fino negativo)
y `\quad` (un cuadratín).

**Fracciones.** `\frac{numerador}{denominador}` compone la fracción en dos dimensiones —traza la
raya y centra numerador y denominador sobre ella—. Se **anidan** (`\frac{1}{1+\frac{1}{x}}`) y
colocan sus partes según la **altura real** del contenido, de modo que los subíndices del
numerador y los superíndices del denominador libran la raya. Van a tamaño pleno (display) y se
componen inline dentro de una fórmula mayor:

```octave
text("$F = G \frac{m_1 m_2}{r^2}$", size=12) { 1 7 }
```

**Acentos.** `\hat{n}` pone un circunflejo y `\vec{v}` una flecha, centrados sobre su base y a
su ancho — sobre una letra ancha salen anchos, sin tener que pedirlo aparte. La altura se toma
del contenido, así que `\hat{n}` se apoya en la equis y `\hat{A}` sube a la mayúscula.

```octave
text("$\vec{F} = m\vec{a}$   $\hat{n} \cdot \hat{r}$") { 1 5 }
```

> La marca se **dibuja**, no sale de la fuente, y es deliberado: un acento combinante tiene
> avance cero y se coloca con las tablas internas de la fuente, que MG no lee — habría que
> escribir el posicionado igual. Es el mismo criterio por el que la raya de `\frac` es un trazo.
> Por eso hay `\hat` y `\vec` y no toda la familia: `\bar`, `\tilde` y `\dot` entrarán cuando
> una figura los pida.

### Los símbolos que se escriben `\comando`

Son **112**, y esta es la lista completa. Se pueden escribir dentro o fuera de `$…$`.
La lámina [`examples/symbols.mg`](../examples/symbols.mg) los muestra dibujados, uno a uno.

**Letras griegas** (41) — minúsculas, sus variantes, mayúsculas, y la ħ:

```
\alpha \beta \gamma \delta \epsilon \zeta \eta \theta \iota \kappa \lambda \mu
\nu \xi \pi \rho \sigma \tau \upsilon \phi \chi \psi \omega
\varepsilon \vartheta \varpi \varrho \varsigma \varphi
\Gamma \Delta \Theta \Lambda \Xi \Pi \Sigma \Upsilon \Phi \Psi \Omega
\hbar
```

**Operadores y relaciones** (35):

```
\int \prod \sum \partial \nabla \surd \pm \cdot \times \div \oplus \otimes \oslash \circ
\wedge \vee \cap \cup \diamond \bullet \sharp \neg
\leq \geq \neq \approx \cong \equiv \sim \propto \mid \in \ni \colon \angle
```

**Conjuntos, flechas y delimitadores** (23):

```
\subset \supset \subseteq \supseteq \forall \exists \therefore \bot
\leftarrow \rightarrow \leftrightarrow \Leftarrow \Rightarrow \Leftrightarrow
\uparrow \downarrow \Uparrow \Downarrow
\langle \rangle \lceil \rceil \lfloor \rfloor
```

**Otros** (13):

```
\aleph \wp \Re \Im \infty \prime \degree \textdegree
\clubsuit \diamondsuit \heartsuit \spadesuit
```

> **El grado** se escribe `\degree` (o `\textdegree`), sin `^`; `^\circ`, a la manera de LaTeX, también
> vale y queda un poco más alto. `\circ` sin `^` es la composición de funciones: `$f \circ g$`. Y se puede
> teclear directamente: dentro de `$…$`, los caracteres `°` `µ` `±` `·` `×` `÷` `¬` son el símbolo del mismo
> nombre, y `¹` `²` `³` son superíndices.

> ⚠️ Un nombre que no esté en esta lista **no aborta la compilación**: avisa por la salida
> de error (`\alfa no existe, se descarta`) y **descarta el símbolo**, así que la
> figura se genera con un hueco donde iba el glifo. Si te falta un símbolo, el aviso está
> en la terminal aunque el `.svg` se haya escrito.

---

## 7. Expresiones y control de flujo

```octave
n = 60
r = 2 * sqrt(n) / 3
etiqueta = "v = " + str(r, 2)          % concatenación con +
xs = [0, 1.5, 3, 4.5]                  % lista
primero = xs[0]
```

**Funciones:** `sin` `cos` `tan` `asin` `acos` `atan` `atan2(y,x)` `sqrt` `abs` `exp` `ln`
`min(a,b,…)` `max(a,b,…)` `mod(a,b)` `deg(radianes)` `rad(grados)` `len(lista)` `length(punto)` `str(x)` `str(x,decimales)` `gray(g)`.
Constantes: `pi`, `true`, `false`. No se pueden reasignar ni usar como nombre de variable,
de variable de un `for` o de parámetro: `pi = 3.1416` es error (antes se ignoraba y `pi`
seguía valiendo lo de siempre).

Las trigonométricas trabajan en **radianes**, y los ángulos de las primitivas (`arc`, `rotate`,
`view3d`…) en **grados**: `deg` y `rad` son el puente, y conviene usarlas en vez de multiplicar
a mano por `180/pi` — llevan la misma constante que el compilador, así que un ángulo escrito
por ti y uno calculado por él no pueden separarse en el último dígito.

Con `asin`/`acos` se resuelven **en el `.mg`** los ángulos de una construcción geométrica —por
ejemplo dónde recortar un arco ([§4](#4-primitivas))— en vez de medirlos sobre el dibujo.

> ⚠️ **`sqrt`, `asin`, `acos` y `ln` ABORTAN fuera de su dominio**, diciendo qué valor
> recibieron. Es deliberado: fuera de rango no dan un resultado raro, dan `NaN`, y un `NaN` que
> entra en una coordenada se propaga sin ruido hasta el archivo de salida. Si tu construcción
> puede salirse por redondeo, o porque el caso límite es legítimo —un arco que queda entero
> oculto—, acota tú el valor antes: es lo que hace `angulo_solido` con su recorte a [−1, 1], y
> esa saturación **es** la geometría, no un parche. Igual abortan dividir entre cero, `mod(a, 0)`
> y elevar un negativo a un exponente fraccionario, aunque el valor no se llegue a dibujar.

**Operadores:** `+ - * / ^`, comparación `== != < <= > >=`, lógicos `and` `or` `not`.

**Aritmética de puntos.** Los puntos se suman y se restan, y se multiplican o dividen por un número.
`length(A)` es la longitud del vector, y `length(B-A)` la distancia:

```octave
A = (0, 0)
B = (3, 1)
C = (1, 2)
G = (A + B + C)/3                      % el baricentro
polyline { C (A+B)/2 }                 % una mediana
dot(2) { G  A+0.25*(B-A) }             % y un punto a un cuarto de AB
d = length(B - A)
```

Un punto se escribe entre paréntesis, `(x, y)`, o lo devuelve una función: `point_at`, `xyz`, `rotate`…
Una lista de dos números, `[a, b]`, sirve como coordenada pero no entra en estas cuentas. Tampoco valen `A*B`,
porque no dice qué producto quieres (el escalar es `A[0]*B[0] + A[1]*B[1]`), ni `A + 1`. En un `plot` la
cuenta se hace con los datos: con un eje log, `(A+B)/2` no cae a la mitad del segmento que se ve, y
`point_at({ A B }, 0.5)` sí.

**Funciones propias.** Una fórmula que se repite se escribe una vez, como en el cuaderno:

```octave
a = 2
V(x) = a*x^2 - 1                       % recibe un número y da un número
medio(A, B) = (A+B)/2                  % puntos
P(t) = (3*cos(t), 2*sin(t))            % un número entra, un punto sale

curva = { }
for i = 0 to 40 {
    x = -1 + i/20
    curva += { x V(x) }
}
polyline(&curva)
dot(2) { P(0)  medio(P(0), P(1)) }
```

Es **una sola expresión**. Se define antes de usarla y fuera de structs, lazos y bloques. Ve sus parámetros y las
variables del documento, con el valor que tengan **al llamarla**: si después cambia `a`, cambia `V(x)`. No ve los
parámetros de la `struct` donde se usa; hay que pasárselos. No recibe ni da trayectos: una curva se arma con `for`
y `+=`, y lo que se dibuja repetido es una `struct`.

Una fórmula a trozos se escribe con las comparaciones, que valen 1 o 0:

```octave
xm = 1
izq(x) = (x-xm)^2
der(x) = 1 - exp(xm-x)
W(x) = (x < xm)*izq(x) + (x >= xm)*der(x)
```

> ⚠️ Las dos ramas **se calculan siempre**, así que ninguna puede salirse de su dominio: con un `sqrt` o un `ln` que
> solo vale de un lado, usa `if` y dos asignaciones. Y el resultado de una llamada no se indexa: `A = P(1)` y luego `A[0]`.

**Los tipos no se convierten solos.** Un texto o una lista donde va un número es error:
`circle("3")`, `xs + [3]`, `closed="true"` (sin comillas: `closed=true`). `==` y `!=` comparan
también textos, `if tono == "red" { … }`, pero no un texto con un número; el orden (`<`, `>`) es
solo de números. La excepción es `+` con un texto, que convierte el número: `"n = " + 3`.

```octave
for i = 0 to n-1 {
    x = i/n
    polyline { x x*x   x+1/n (x+1/n)^2 }
}

if r > 2 and n < 100 { text("grande") { 0 0 } } else { text("chica") { 0 0 } }
```

`for` acepta `step`: `for t = 0 to 1 step 0.05 { … }`.

> ⚠️ **En un bloque `{ }` el espacio separa los valores**, así que una expresión escrita sin
> espacios es un solo valor: `{ x-1 y+h/2 }` son dos coordenadas. Con espacios dentro, va entre
> paréntesis: `{ (x - 1) (y + h/2) }`. Un `-` pegado solo a lo que le sigue es un signo:
> `{ x -1 }` son dos valores, `x` y `-1`. Y `{ x - 1 }`, con espacio a los dos lados, es **error**,
> porque no dice cuál de las dos cosas quieres. Vale igual en las sentencias sin paréntesis:
> `translate x-1 0` ([detalle](#15-errores-comunes)).

> ⚠️ **Una llamada a función va PEGADA al paréntesis: `f(x)`.** Con un espacio de por medio —`f (x)`—
> el `(` es un término aparte, no una llamada; por eso en `{ x y (x+1) }` la `y` no se traga el
> paréntesis siguiente. Escribe siempre las llamadas sin espacio: `sqrt(n)`, `point_at(&p, 0.5)`.

> ⚠️ **Un literal de lista no se puede indexar.** `[10,20,30][1]` es error de sintaxis; hay
> que pasar por una variable (`xs = [10,20,30]` y luego `xs[1]`).

### Todas las formas de repetir

Hay **un solo lazo general**, `for`. Lo demás son construcciones que repiten algo concreto,
y lo que las distingue no es *qué* repiten sino **dónde van las copias**:

| construcción | repite | dónde van las copias |
|---|---|---|
| `for v = a to b [step s] { }` | lo que escribas en el cuerpo | donde el cuerpo diga — lo calculas tú |
| bloque de coordenadas `{ p1 p2 … }` | una **primitiva** | un ejemplar por punto |
| `place(Struct) { p1 p2 p3 … }` (§8) | una **struct** | un ejemplar por punto (3 o más), orientado a la tangente |
| `place(Struct, count=N) { p1 p2 }` (§8) | una **struct** | N repartidos por igual entre los dos puntos |
| `repeat(Struct, count=…)` (§8) | una **struct** | progresión, cada copia **relativa a la anterior** |
| `numbers`, `ticks` (§11) | una etiqueta / una marca | progresión `at` + `advance`·k |
| `sample(&p, n)` (§10) | — | no repite nada: **produce** n puntos |

💡 **Un bloque de coordenadas ya es un lazo.** `dot(2) { 0 5  1 5  2 5 }` son tres puntos,
`circle(0.4) { c1 c2 }` dos círculos, `text("×") { p1 p2 }` la misma cadena estampada dos
veces, `polybar(width=0.4) { … }` una barra por punto. **Todas** las primitivas funcionan
así, y no hay que hacer nada para que lo hagan. Con **tres o más** puntos, `place` es
exactamente eso mismo para **structs**, que no caben en un bloque de coordenadas — no son
dos ideas, es una con dos nombres, y el nombre aparte existe porque una struct no es una
primitiva.

> ⚠️ **Con DOS puntos `place` es otra cosa: una línea guía con algo encima, y dibuja la
> línea.** Para sembrar copias, da 3 o más puntos, o usa `count=` ([detalle](#15-errores-comunes)).

💡 **Lo que justifica `repeat` es la acumulación.** Es el único que compone la
transformación: con `transform=rotate(30)` la copia *k* va girada 30°·*k* respecto a la
anterior, y de ahí salen abanicos y espirales. Sin acumular, un `for` que invoca la struct
hace lo mismo — y se lee mejor. Si no estás acumulando, usa `for`.

💡 **`sample` no es iteración**: no dibuja ejemplares, devuelve un trayecto de *n* puntos
repartidos por longitud de arco. Produce **datos**, y quien los dibuja es la primitiva a la
que se los pases.

> ⚠️ **`to` es inclusivo; `count` es una cantidad.** `for i = 0 to 4` da **cinco** vueltas
> (0,1,2,3,4) y `repeat(…, count=4)` da **cuatro** copias. Es el off-by-one de la casa; los
> constructos que cuentan (`repeat`, `numbers`, `ticks`) usan `count`, y sólo `for` usa `to`.

---

## 8. Estructuras

Un `struct` agrupa elementos y se coloca, escala, gira y repite como una unidad. Su cuerpo
vive en una **caja unitaria** que se mapea al sitio donde lo invoques.

```octave
struct Cuadro(lado = 1) {
    circle(lado/2) { 0 0 }
    polyline(closed=true) { -1 -1  1 -1  1 1  -1 1 }
}

Cuadro()                                   % en su sitio natural
Cuadro(at=(3,2), scale=0.5, rotate=30)     % colocado
for i = 0 to 11 { Cuadro(rotate=i*7.5, scale=1+i*0.35) }
```

Argumentos de colocación: `at=(x,y)`, `scale=`, `rotate=` (grados).

Un `struct` **no puede llamarse como un comando** (`circle`, `text`, `plot`, `grid`…): el
comando ganaría siempre y el struct no se podría invocar nunca, así que definirlo es error.
La convención de **Capitalizar** los nombres (`Cuadro`, `Circulo`) lo evita de paso, y además
los distingue a la vista de los comandos.

**Parámetros de tipo trayecto** — se marcan con `&` en la declaración:

```octave
struct Nivel(&onda, w = path_width(&onda)) {
    world_window 0 w -2 2
    bezier(&onda)
}
Nivel(&pw3)
```

**Colocar y ajustar:**

```octave
place(Cuadro) { 0 0  3 0  3 3 }            % 3+ puntos: una instancia por punto
place(Cuadro, count=5) { 0 0  4 0 }        % 2 puntos: 5 repartidas por igual
place(Cuadro, gap=0.5) { 0 0  4 0 }        % 2 puntos: línea guía CON hueco, 1 instancia
place(Cuadro, r=5, from=0, to=90) { 5 5 }  % locus ARCO: lo dibuja y pone la struct al final
place(Sat, rx=3, ry=6, at=[30, 210]) { 0 0 }  % locus ELÍPTICO; at= son GRADOS, y con at
                                           % el locus NO se dibuja (ya está trazado aparte)
fit(Cuadro) { 1 1  4 3 }                   % ajustado a ese rectángulo
fit(Cuadro, stretch=true) { 1 1  4 3 }     % deformando (si no, MEET centrado)
repeat(Cuadro, count=6, at=(0,0), advance=(1.2,0), rotate=15)
```

> El orden de las esquinas de `fit` **importa y refleja**: `{ .5 0  0 1 }` espeja en x.

> `&p` vale dentro de las llaves (`place(P) { &datos }`), pero no como argumento: `place(P, &datos)`
> es error, a diferencia de las primitivas de dibujo.

**Recursión** — una struct puede invocarse **a sí misma**, y ahí es donde una definición
corta produce una figura que no se podría dibujar a mano. La condición de paro es un `if`:

```octave
struct arbol(theta, phi, n, s) {
    polyline { 0 0  0 0.5 }                          % el tronco
    if n > 0 {                                       % <- la condición de paro
        { translate 0 0.5  scale s  rotate theta   arbol(theta, phi, n-1, s) }
        { translate 0 0.5  scale s  rotate phi     arbol(theta, phi, n-1, s) }
    }
}
arbol(28, -28, 8, 0.6)        % 511 segmentos de una struct de cuatro líneas
```

Un tronco y, en su punta, dos copias menores de sí mismo. Cada rama va en **su propio
bloque** porque `rotate`/`scale` son estado con ámbito (§9): así la segunda no hereda el
giro de la primera. Cambiar los dos ángulos cambia el árbol entero
([`examples/fractal_tree.mg`](../examples/fractal_tree.mg) dibuja dos con la misma struct).

`max_depth n` fija el tope de expansión; **32** por default. Cuenta **anidamiento, no
invocaciones**: mil copias colocadas una al lado de otra no lo tocan, y vale igual para las
cuatro formas de invocar (directa, `place`, `fit`, `repeat`).

> `max_depth` es la **red**, no el freno. El freno es el `if`. Una recursión sin condición
> de paro no dibuja «hasta donde alcance»: aborta con el error de profundidad, nombrando la
> struct.

---

## 9. Transformaciones

Sentencias que afectan a lo que sigue en el bloque, en orden de escritura:

```octave
{ translate 3 2   rotate 30   scale 2 1   shear 0.4 0
  Cuadro() }
```

Una struct se coloca además con `at=`, `scale=` y `rotate=` (§8), y `repeat` acumula con `transform=` (§7).
Para transformar un trayecto y no el dibujo, están las operaciones de §10: `rotate(&p, 30)`.

> Bajo un `transform`, el texto mueve su **ancla**; los glifos no se deforman (salvo
> `rotate`, que sí los gira).

> ⚠️ **Una reflexión (`scale 1 -1`) refleja el trayecto, pero no la forma de sus marcadores.** La
> flecha sigue bien la curva reflejada, porque es simétrica. Una forma con un **lado**, como el
> diente de un frente frío, queda del lado contrario al del reflejo. Se arregla recorriendo el
> trayecto al revés en la copia reflejada:

```octave
struct Diente() { polygon { -1 0  1 0  0 1.4 } }
frente = { 1 1  4 1 }
marker(sample(&frente, 5), size=6, shape="Diente", marker_orient="auto")
{ scale 1 -1
  marker(reverse(sample(&frente, 5)), size=6, shape="Diente", marker_orient="auto") }
```

> ⚠️ **`scale` con dos factores VARIABLES: paréntesis en el segundo si sigue otra sentencia en
> el mismo renglón.** `scale` es la única transformación de aridad variable (uno o dos
> factores), así que un identificador suelto detrás es ambiguo: puede ser su segundo factor o
> puede ser el comienzo de la sentencia siguiente. La regla es que solo se toma como factor si
> **termina la sentencia**; para forzarlo, paréntesis, que ninguna sentencia empieza por `(`:
> `{ scale sx sy }` ✅ (`sy` termina la sentencia, se toma) y
> `{ scale sx (sy)   shear kk 0 }` ✅ (con otra sentencia detrás, paréntesis).
>
> Sin ellos, `sy` arranca una sentencia nueva y se traga lo que siga; el error habla de lo que
> venía después —«variable no definida: shear»— y señala una línea que está bien escrita. Con
> literales (`scale 2 1`) no hay ambigüedad y no hace falta nada.

Un `rotate`, un `scale` con factores distintos en x e y o un `shear` sobre un `circle`, un
`arc` o una `ellipse` dan la elipse **girada** que corresponde, con sus ángulos intactos: se
transforma la figura entera, no sus radios por separado. Vale en los tres formatos de salida.

> ⚠️ **`rotate` gira el plano, no la figura alrededor de su centro.** Si el centro no está en
> el origen, girar lo desplaza. Para girar en el sitio, lleva el origen al centro primero y
> dibuja ahí: `{ translate 0 cy   rotate 15   ellipse(a, b) { 0 0 } }`. Es el tropiezo que
> descentra dos elipses concéntricas hacia lados opuestos.

---

## 10. Álgebra de trayectos

Un trayecto no solo se escribe: se **opera**. Todo lo de esta sección toma trayectos y
devuelve otro trayecto (o una medida suya), así que se anida y se compone. Nada de esto hace
falta para dibujar —§3 basta—, pero es lo que permite construir una curva a partir de otras
en vez de teclear sus puntos.

**Operaciones** — producen otro trayecto, así que se anidan:

| | |
|---|---|
| `concat(a, b, …)` | encadena, en ese orden — cuantos quieras, y **sin darles la vuelta por su cuenta** (para orientar, `reverse`) |
| `reverse(p)` | invierte el orden de los puntos |
| `flip_x(p)` `flip_y(p)` | espeja |
| `transpose(p)` | intercambia x↔y |
| `rotate(p, 30)` | gira, en grados, alrededor del origen |
| `scale(p, 2)` `scale(p, 2, 1)` | escala, igual en los dos ejes o con un factor por eje |
| `translate(p, 1, 0)` | traslada |
| `shear(p, 0.4, 0)` | inclina |

```octave
media    = { 0 0  1 2  2 2  3 0 }
completa = concat(reverse(flip_x(&media)), &media)        % un perfil simétrico
bezier(&completa)
```

`rotate`, `scale`, `translate` y `shear` hacen lo mismo que las sentencias de §9, pero sobre **un
trayecto** y no sobre lo que se dibuja después. Una curva sigue siendo curva. Con ellas se arma una
figura a partir de una sola pieza:

```octave
lobulo = sine(half_cycles=1, amplitude=1) { 0 0  1 0 }
onda = concat(&lobulo, scale(&lobulo, 1, -0.7), scale(&lobulo, 1, 0.5))
bezier(&onda)
```

Las cuatro aceptan también **un punto**, y entonces dan un punto. Es la forma corta de colocar algo a cierta distancia y
ángulo, sin `cos` ni `sin`:

```octave
B = (3, 0)
C = rotate((2.7, 0), 40)              % a 2.7 del origen, a 40°
D = translate(rotate((1, 0), 60), 3, 0)   % a 1 de B, a 60°
polyline(closed=true) { 0 0  B C }
```

Las operaciones también valen dentro de las llaves. Así se rellena la banda entre dos trayectos:

```octave
borde = { 0 0  1 2  2 1  3 2 }
polygon(fill="lightblue") { &borde  reverse(translate(&borde, 0, 0.5)) }
```

El ejemplo [`path_transform.mg`](../examples/path_transform.mg) muestra las cuatro.

**Generadores** — construyen un trayecto a partir de parámetros, no de puntos escritos:

```octave
onda = sine(half_cycles=2, amplitude=1) { 0 0  4 0 }        % media entre dos extremos
suave = smooth { 0 0  1 2  3 1  4 3 }                        % pasa por esos NODOS
disco = circle(2) { 5 5 }                                    % el contorno de un círculo
huevo = ellipse(2, 1) { 5 5 }
marco = rectangle { 0 0  4 3 }                               % o rectangle(w=4, h=3, at=(2, 1.5))
```

Los contornos de `circle`, `ellipse` y `rectangle` se guardan **sin dibujarse**, uno por trayecto, y vuelven a
su primer punto. El estilo se pone al dibujarlos. El del círculo y el de la elipse son curvas, `bezier(&disco)`;
el del rectángulo son sus vértices, `polygon(&marco)` o `polyline(&marco, closed=true)`. Todo lo que se hace con un
trayecto vale para ellos:

```octave
orbita = ellipse(3, 1.5) { 0 0 }
bezier(rotate(&orbita, 30))
dot(sample(&orbita, 13, curve=true), size=2)    % repartidos por longitud, no por ángulo
```

Si los nodos ya están en un trayecto —calculados en un lazo, por ejemplo—, `smooth` lo toma entre
paréntesis, tanto para guardar la curva como para dibujarla:

```octave
nodos = { 0 0 }
for k = 1 to 6 { nodos += { k sin(k) } }
curva = smooth(&nodos)               % la guarda, para combinarla o rellenarla
smooth(&nodos, color="blue")         % o la dibuja directamente
```

`smooth` conserva tus nodos y mete **dos puntos de control** entre cada par: *n* nodos dan
3(*n*−1)+1 puntos. Por eso lo que devuelve se dibuja con `bezier(&curva)`; volver a pasarlo por
`smooth` trataría los controles como nodos. Si no necesitas los nodos, la curva puede quedarse con el
mismo nombre: `n = smooth(&n)`.

El primer tramo y el último son parábolas, así que tres nodos ya dan un arco limpio. Para un contorno sin esquinas,
`smooth(closed=true) { … }`: la suavidad da la vuelta y no hace falta repetir el primer nodo. Vale
igual al guardarla: `c = smooth(closed=true) { … }` o `c = smooth(&nodos, closed=true)`.

`smooth` decide cuánto dobla según la distancia entre los nodos. Escrito **dentro de un `plot`**, la mide en la página,
así que la curva no cambia con las unidades de los datos; si la calculas antes del `plot`, la mide en datos. Pon nodos
en las crestas y donde la curva dobla: en un tramo casi recto no ayudan.

> ⚠️ **Dentro de `{ }`, `&p` tiene que ser un trayecto de puntos, no una curva.** Lo que devuelven
> `sine`, `smooth`, `circle` y `ellipse` trae puntos de control, y puestos como vértices darían otra figura: MG da error.
> Pon en su lugar una muestra, `sample(&curva, 60, curve=true)`. `bezier { &curva }` sí vale.

> ⚠️ **Para RELLENAR una curva generada va `bezier(&p, fill=)`, no `polygon(&p, fill=)`.**
> `sine`, `smooth`, `circle` y `ellipse` devuelven puntos de **control** de Bézier, y `polygon` los lee como
> vértices: el relleno sale con esquinas rectas —una cometa en vez del lóbulo—. MG lo **avisa**
> (`polygon une con rectas los puntos de control…`) y dibuja lo que pediste. `bezier` los interpreta
> como lo que son, y el relleno cierra solo por la cuerda que une los extremos. Es lo que hace
> `onda_electromagnetica` para pintar cada media onda. Con `polyline(&p)` pasa lo mismo, y
> también avisa: la curva se dibuja con `bezier(&p)`.

**Acumular en un lazo** — para una curva cuyo número de piezas depende de una variable, algo
que `concat` no cubre, porque sus piezas hay que escribirlas una por una:

```octave
w = { 0 0 }
for k = 0 to n {
    w += sine(half_cycles=1, phase=90, amplitude=amp) { k 0  k+1 0 }
}
```

Una curva se **suelda**: se traslada para que su inicio caiga donde acabó la anterior. Por eso da
igual en qué `x` se escriba cada `sine`.

**Una curva calculada, punto por punto.** Es el caso más común del lenguaje —la curva sale
de una fórmula, no de coordenadas medidas— y tiene su propia forma, porque un
**bloque de puntos se añade tal cual**, en las coordenadas de la figura:

```octave
A = 1   tau = 4   T = 1.5   n = 200

onda = { 0 A }                            % semilla: el primer punto
for i = 1 to n {
    t = i * 10 / n
    onda += { t A*exp(-t/tau)*cos(2*pi*t/T) }
}
polyline(&onda)
```

Cada vuelta calcula su punto y lo añade; al final el trayecto se dibuja **una vez**, con la
primitiva que quieras (`polyline` para quebrada, `bezier` o `smooth` para curva). Es lo que
hace [`examples/tiro_parabolico.mg`](../examples/tiro_parabolico.mg).

El trayecto tiene que **existir antes**: `onda += …` sin un `onda = { }` previo da error, y así un nombre mal
escrito no crea otro trayecto. `+=` es solo para trayectos; un número se suma con `n = n + 1`.

> 🔑 **Qué hace `+=` lo decide el tipo de pieza:**
> - Un **bloque de puntos** `{ … }` se añade **tal cual**, sean uno o veinte: `+= { 3 4  5 6 }` pasa
>   por (3, 4) y por (5, 6).
> - Una **curva** —`sine`, `smooth`, `&otra`, cualquier operación del álgebra— se **suelda**: se
>   traslada hasta el final de lo acumulado y el punto de unión no se repite.
>
> Y así eliges con `&otra`: `p += &otra` la suelda, y `p += { &otra }` la deja donde está.
>
> `concat` suelda siempre, también los bloques. Para soldar un bloque con `+=`, dale nombre:
> `tramo = { 0 0  1 1 }` y luego `p += &tramo`.

> ⚠️ **Un `for` NO puede ir dentro de un bloque de coordenadas.** `polyline { for i = … }`
> es error de sintaxis: el bloque `{ }` lleva coordenadas, no es un cuerpo de
> sentencias. Para generar puntos con un lazo, se acumulan en un trayecto como arriba.

> 🔑 **Un trayecto se evalúa donde se escribe**, como una variable: cambiar después `A` o `n` no lo
> mueve. Y lo que declara el cuerpo de una `struct` es suyo: puede usar los trayectos del documento,
> pero no los cambia, y los que cree no se ven fuera.

**Reducciones trayecto→número** — leen una medida de un trayecto: `path_width(&p)`,
`path_x_min_at_y(&p, y [, expand])`, `path_x_max_at_y(&p, y [, expand])`. Operan sobre el
polígono de control, así que son exactas en trayectos monótonos y aproximadas en una bézier
genuinamente curva.

Con ellas se hallan los **puntos de retorno**, donde un potencial vale la energía, sin despejar la ecuación:

```octave
V = { }
for i = 0 to 60 { x = -3+i/10   V += { x x^2/2 } }
E = 2
x1 = path_x_min_at_y(&V, E)                  % el cruce de más a la izquierda: -2
x2 = path_x_max_at_y(&V, E)                  % el de más a la derecha: 2
polyline(&V)
polyline(dash="dashed") { x1 E  x2 E }
```

Si la curva no llega a esa altura, dan error.

**Muestreo** — leen geometría de un trayecto en un parámetro `t ∈ [0,1]`, recorrido por
**longitud de arco** (así `t = 0.5` es el medio *geométrico*, no la mitad de los segmentos):

<!-- mg-noexec: firmas, no código: los corchetes marcan el argumento opcional -->
```octave
sample(&p, n [, curve=b])       % n puntos equiespaciados por arco → un TRAYECTO
point_at(&p, t [, curve=b])     % el punto en t → (x, y)
angle_at(&p, t [, curve=b])     % ángulo (grados) de la tangente en t → número
```

El argumento **`curve`** (nombrado o posicional) fija cómo se interpreta el trayecto: `false`
(default) trata los puntos como **vértices** (interpolación lineal — exacto para una
polilínea; sobre una bézier toca el *polígono de control*, no la curva), `true` los trata
como **controles bézier**
(evalúa la curva — toca la *curva* real). Usos típicos:

```octave
polyline(sample(&curva, 60, curve=true))          % densificar una bézier gruesa
dot(sample(&curva, 8, curve=true), size=2)        % 8 marcadores repartidos por arco
Marca(at=point_at(&curva, 0.5, curve=true))       % colocar una struct en el medio
marker(shape="arrow",
       marker_orient=angle_at(&curva, 0.5, curve=true)) { point_at(&curva, 0.5, curve=true) }
```

El último renglón muestra las dos formas de usar el punto: en `at=` de una **struct**, o
**directo en el bloque `{ }`** de una primitiva (§4: el bloque acepta un punto donde iría un
par de escalares). Un marcador se orienta con `marker_orient=` (grados), no con `rotate=`.

Dentro de un `plot`, las tres recorren la curva por su longitud **en la página**: `t = 0.5` es la mitad de lo que se ve,
aunque x e y tengan unidades muy distintas. El ángulo de `angle_at` se usa tal cual en `rotate` y en `marker_orient`.
Lo que calcules antes del `plot` se mide en datos.

---

## 11. Gráficas

`plot` mapea **unidades de datos** a una caja física y dibuja su contenido dentro:

```octave
plot(x=(0,10), y=(0,100), box=(0,0, 9,4.5), frame=true) {
    polyline { 0 0  1 1  2 4  3 9  4 16  5 25 }
    marker(size=4, shape="cross") { 0.9 10  2.5 15 }

    xaxis(step=2, label="x")
    yaxis(step=25, label="$y = x^2$", grid=true, grid_dash="dashed")

    rule(x=3, color="red", dash="dashed", label="umbral", label_at="legend")

    legend(at="top-left", font_size=8)

    table(at="top-right", col_widths=(20,30), decimals=3, label_col=true) {
        row("Media", 4.21)
        row("SD",    0.87)
    }
}
```

**`plot`**: `x=(de,a)`, `y=(de,a)`, `box=(x0,y0,x1,y1)` (mundo; default = la ventana),
`xscale`/`yscale` (`"linear"`, `"log"`), `grid=`, `grid_dash=`, `frame=`.

**Ejes** (`xaxis`/`yaxis` dentro de `plot`, o `axis` suelto con su bloque de dos puntos):

| | |
|---|---|
| malla | `step`, `start`, `ticks` (`"out"`/`"in"`/`"both"`/`"none"`/`"grid"`), `tick_size`, `minor` |
| rótulos de marca | `tick_labels` (true/false), `decimals`, `strip_zero`, `tick_label_gap`, `tick_label_size`, `tick_label_font`, `tick_label_align`, `tick_label_valign` |
| nombre del eje | `label`, `label_at` (`"center"`/`"start"`/`"end"`), `label_gap`, `label_size`, `label_font` |
| rango de datos | `from`, `to` (dentro de un `plot` los hereda de `x=`/`y=`; en un `axis` suelto los pones tú) |
| geometría y estilo | `base=`, `extend=`, `scale="log"`, `field=`, `color`, `line_width`, `dash`, `grid`, `grid_dash` |

> **`extend=` alarga solo la LÍNEA del eje**, sin mover marcas ni rótulos, y va en unidades
> de la **caja** (las mismas del bloque `{p1 p2}` del eje), **no de datos**. Escalar = los dos
> extremos; lista `(lo hi)` = antes de `p1` / después de `p2`. Reproduce el sobrante estilo
> libro.
>
> ⚠️ **En negativo ACORTA**, y eso es lo que se usa cuando la caja baja más que los datos: si
> extendiste `y=` por debajo del cero solo para alojar rótulos, una vertical por debajo del eje
> horizontal anunciaría una escala que ahí no significa nada. `extend=(-recorte, 0)` la corta,
> con `recorte` calculado del mismo mapeo lineal que usa el `plot`. Lo hace
> `examples/reflectancia_vegetacion.mg`.

> **La nomenclatura, que es la que usa todo el mundo:** `label` es el **nombre del eje** (el
> `xlabel` de matplotlib) y `tick_labels` son **los números de las marcas**. `title` queda
> reservado para el encabezado del plot.

**`rule`** — el valor notable (un umbral, un nivel), distinto de la malla regular:
`x=` o `y=` (uno de los dos), `to=`, `label=`, `label_at` (`"axis"`/`"legend"`), `color`,
`dash`, `line_width`. **Sin `to=` la línea cruza la caja entera**, que es lo que suele
quererse; `to=` la corta en ese valor de datos.

> ⚠️ **Un `rule` hereda el estilo del bloque donde está escrito; los ejes y la leyenda no.**
> Un `color`, `line_width` o `dash` puesto en el cuerpo del `plot` alcanza a los `rule` que
> vengan **después** de él (§5: una sentencia de estado vale desde donde aparece), y los
> argumentos propios del `rule` ganan sobre lo heredado. `xaxis`, `yaxis`, `legend` y `table`
> **no**: heredan el estilo vigente **antes** del `plot` y se ajustan con sus propios
> argumentos. No es un descuido: un `rule` es **contenido** —una línea dibujada, de la misma
> naturaleza que la curva—, mientras que ejes y leyenda son el **cromo** del plot, con sus
> defaults propios. Y solo se heredan esos tres: `fill`, `font_size`, `hatch` o `gradient`
> del cuerpo no alcanzan a ningún hijo del plot.

> ⚠️ **«No lineal» no quiere decir «log».** La escala log es para datos *multiplicativos* y
> no existe en valores ≤ 0; si tus puntos solo están mal repartidos, lo que quieres son
> líneas guía, no una escala ([detalle](#15-errores-comunes)).

**Con un eje logarítmico, `plot` mapea posiciones, no formas.** Un eje lineal envuelve el
contenido en una matriz y lo transforma entero; el log no puede —no es una transformación
afín—, así que remapea **coordenada por coordenada**. La consecuencia es una regla, no un
caso raro: lo que no sea una coordenada se queda como lo escribiste, en unidades de la
página. Eso ya valía para `line_width`, la tipografía y el radio de `dot`; vale igual para el
**radio** de `circle`/`arc`/`ellipse` y el `width` de `polybar`.

```octave
plot(x=(1,1000), y=(0,10), xscale="log") {
    circle(0.5) { 10 5 }     % círculo de radio 0.5 EN LA PÁGINA, centrado en el dato (10,5)
    dot(3)      { 10 5 }     % lo correcto para marcar un dato: físico, 3 pt
}
```

> ⚠️ **El mismo `circle(0.5)` mide cosas distintas según el eje.** Con eje lineal la matriz lo
> transforma con todo lo demás (y en un marco anisótropo sale elipse); con eje log conserva su
> tamaño de página. No es un descuido: bajo un logaritmo una circunferencia de datos no es ni
> círculo ni elipse —es un huevo asimétrico—, así que no hay forma «correcta» que dibujar.
> Para marcar datos usa `dot`, que es físico y por eso se comporta igual en las dos rutas.

**`legend`** — `at=` combina `"top"`/`"center"`/`"bottom"` con `"-left"`/`"-right"`; más
`margin`, `sample_width`, `sample_height`, `gap`, `row_gap`, `font_size` (todos en pt). `fill="white"` le pone un
fondo que tapa la malla y las curvas; se ajusta solo al rótulo más largo. Con bloque, cada entrada declara su muestra; **sin bloque**, las entradas las ponen los `rule`
con `label_at="legend"`:

```octave
legend(at="top-right") {
    entry("Teoría")      { polyline { 0 0.5  1 0.5 } }
    entry("Experimento") { marker(3, shape="cross") { 0.5 0.5 } }
}
```

**`table`** — `col_widths=(…)` en pt (obligatorio; su tamaño fija el nº de columnas),
`row_height`, `decimals`, `align`, `border`, `fill`, `label_col`, `label_font`, `font_size`,
`margin`.
`at=` acepta una **esquina nombrada** (dentro de un plot) o un **punto `(x,y)`** (fuera).

### Generadores sueltos

`numbers`, `ticks`, `axis` y `grid` funcionan también **fuera** de un `plot`, en
coordenadas del mundo. Los tres primeros no llevan mapeo: colocas tú el primero y dices
cuánto avanza cada paso, con el par `at=` (dónde empieza) y `advance=` (cuánto se mueve por
paso). Es el molde compacto del que `axis` es la versión que se arma sola.

```octave
numbers(from=0, by=0.1, count=10, decimals=1, at=(0.5, 0.2), advance=(1, 0))
ticks(10, mark=(0, 0.15), at=(0.5, 0.35), advance=(1, 0))
grid(xstep=1, ystep=0.5) { 0 0  10 5 }
axis(from=0, to=100, step=25, label="v") { 0 0  10 0 }
```

| | |
|---|---|
| **`numbers`** | `from` (primer **valor**), `by` (cuánto crece), `count`, `decimals`, `prefix`, `suffix` (cadenas que envuelven al número), `at`, `advance` |
| **`ticks`** | `count` (también posicional: `ticks(10, …)`), `mark=(dx,dy)` (el segmento que se traza en cada marca, y su dirección), `at`, `advance` |
| **`grid`** | `xstep`, `ystep` sobre el rectángulo del bloque `{ esq-inf-izq  esq-sup-der }`, inclusivo en ambos extremos |
| **`axis`** | todo lo de la tabla de arriba; el bloque son **dos puntos** (los extremos del eje) y el rango de datos va en `from=`/`to=` |

Las etiquetas de `numbers` heredan el estado de texto vigente (`font`, `font_size`, `align`,
`color`), igual que un `text()`.

> ⚠️ **Bajo escala log**, colocar structs dentro del contenido es error (su matriz no compone
> con un mapeo no afín), igual que `grid()`/`ticks()`/`axis()` pelados: usa `grid=` y
> `xaxis`/`yaxis`.

---

## 12. Bibliotecas

Una **biblioteca es un `.mg` de structs** que se trae con `include`:

```octave
include "pseudo3d.mg"      % relativo al archivo que lo incluye
prisma(2, 1, 1.5)               % ancho, alto, profundidad
```

`geometria.mg` trae las **marcas** de un libro de geometría, que se piden con los puntos:

```octave
include "../lib/geometria.mg"
A = (0, 0)   B = (4, 0)   C = (0, 3)
polyline(closed=true) { A B C }
AnguloRecto(B, A, C)             % cuadrito en A, entre AB y AC
Angulo(A, B, C, r=0.8)           % arco en B; n=2, doble; mayor=true, el de fuera
Iguales(A, C, n=2)               % dos rayitas a la mitad de AC
Paralelas(A, B)                  % una punta a la mitad de AB
```

Sus tamaños (`tam=`, `r=`) van en unidades de la figura y están pensados para centímetros. Las cuatro, en
[`examples/marcas_geometria.mg`](../examples/marcas_geometria.mg).

El `include` debe preceder al uso, y **falla el compilado** si el archivo no resuelve. En
`lib/` vienen `pseudo3d.mg` (piezas puestas en la escena de la cámara de
[§13](#13-escenas-pseudo-3d): `prisma` y `lamina`, de caras planas, y `cono` y `cilindro`, cuya
**silueta se calcula**), dos **iconos** —`satellite.mg` (`struct Satellite`) y `sun.mg`
(`struct Sun`, el Sol: disco de radio 1 y un anillo de rayos, `rays=` cuántos)— y tres **mapas
del mundo** en proyección ortográfica, generados de datos reales (Natural Earth) con
`tools/geo2mg.py`: `polar_map.mg` (`PolarMap`, vista desde el polo norte),
`fulldisk_map.mg` (`FullDiskMap`, ecuatorial) y `mapa_p30_n55.mg` (`Mapa`, lat 30, lon −55).

Los tres son structs normales, normalizados a **radio 1**, así que se colocan como cualquier
otra —`scale` es el radio del globo en unidades de mundo— y aceptan `grid=false` para quitar
la retícula, más `ocean=`/`land=`/`grid_color=`/`grid_width=`:

```octave
include "../lib/mapa_p30_n55.mg"
Mapa(scale=5, at=(0, 0.5), grid=false)      % globo de radio 5 centrado en (0, 0.5)
```

Las piezas de `pseudo3d.mg` se colocan en **coordenadas de la escena**, con `pos=`, y viven bajo
la `view3d` vigente. En `cono` y `cilindro`, `axis` es el vector que va de `pos` al otro extremo:
lleva dirección y longitud juntas, así que no hay parámetro de altura. `prisma` acepta además `ex`/`ey`/`ez`,
las direcciones de sus tres aristas, para ponerlo **inclinado**: se dan como vectores —el mismo
estilo con que `plane3d` toma `u` y `v`— y no como un ángulo, porque un ángulo obliga a elegir
alrededor de qué, y eso depende de la figura.

```octave
include "../lib/pseudo3d.mg"
view3d(azimuth=-25, elevation=22)
prisma(1.2, 0.8, 1.0, pos=[0, 0, 0])
g = rad(14)                                  % la misma caja, inclinada
prisma(1.2, 0.8, 1.0, pos=[0, 1.4, 0], ex=[cos(g), sin(g), 0], ey=[-sin(g), cos(g), 0])
cono(0.9, axis=[0, 3.2, 0], pos=[3.5, 0, 0])
cilindro(0.85, axis=[2.4, 1.3, -0.6], pos=[6.5, 0.6, 0])
```

> Van en **alambre**: se trazan los bordes, no se rellena el cuerpo. Y la silueta de un cono
> pide que el ápice caiga **fuera** de su base proyectada; si no, se está mirando el cono por
> dentro y solo se dibuja la base.

**Dónde busca el `include`:** primero **junto a tu archivo** (ruta relativa), y luego en la
**biblioteca instalada** (`make install` copia `lib/*.mg` a `$PREFIX/share/metagrafica/lib`).
Lo local **pisa** lo instalado. Por eso `include "satellite.mg"` a secas usa la lib del
sistema, y en el repo se escribe la ruta relativa (`include "../lib/satellite.mg"`).

---

## 13. Escenas pseudo-3D

MG dibuja en el plano. Lo que esta sección añade es una **cámara**: la declaras una vez y
después describes la figura con coordenadas del espacio, en vez de calcular a mano dónde cae
cada cosa en el papel.

Lo que se gana no es sintaxis, es que **la cámara pasa a ser un parámetro**: cambias la
elevación y la malla, los rayos y las piezas se mueven juntos, porque todos salen del mismo
número. Es lo contrario de colocar cada pieza hasta que se vea bien.

> ⚠️ Esto es **simulación** de 3-D en 2-D: no hay z-buffer, ni superficies ocultas, ni
> iluminación, ni perspectiva. El orden de pintado es el **orden de escritura** —dibuja primero
> lo lejano—, y qué cara de un cuerpo queda detrás lo decides tú. Para 3-D de verdad, Blender;
> MG no lo va a sustituir.

### Qué usar para qué

Una figura de éstas casi nunca es *una* cosa: suele ser tres o cuatro clases de pieza en la
misma escena. Conviene mirarla por partes y preguntarse, de cada una, a cuál de estas
pertenece:

| lo que quieres dibujar | con qué | ejemplo trabajado |
|---|---|---|
| un círculo, un arco o una curva que **vive en un plano** del espacio | `plane3d`, y dentro dibujas en 2-D | `angulo_solido` |
| una **curva rellena**, una onda, marcadores sobre ella | `plane3d` + las primitivas de siempre | `onda_electromagnetica` |
| un **rayo**, una cota, un rótulo colgado de un punto: algo que no pertenece a ninguna pieza | `xyz()` | los tres |
| la **silueta** de un cono o un cilindro | se calcula en el `.mg`; la receta está en el encabezado de `irradiancia` | `irradiancia` |
| una **caja**, una placa, un **cono** o un **cilindro** | `prisma` `lamina` `cono` `cilindro` de `lib/pseudo3d.mg` ([§12](#12-bibliotecas)) | — |
| un **arco de ángulo**, una flecha, un contorno a mano alzada | nada especial: se dibuja en el papel | `irradiancia` |

**Por dónde empezar.** Si la figura es sobre todo círculos o curvas puestos en planos, lee
`angulo_solido`: es el caso puro y no usa nada más. Si además hay que rellenar o poner
marcadores, `onda_electromagnetica`. Y si aparece un cuerpo redondo, `irradiancia`, que es la
única que calcula una silueta.

> ⚠️ **Dos avisos sobre la última fila.** El arco que marca un ángulo es anotación del **papel**,
> no de la escena, porque el ángulo entre dos direcciones proyectadas **no** es la proyección del
> ángulo del espacio. Si quieres que mida de verdad, dibújalo en el plano que contiene a las dos
> direcciones —es lo que hace `irradiancia` con su φ— y entonces el barrido del arco *es* el
> ángulo.

### Los ejes

**x a la derecha, y arriba, z hacia el observador.** El plano del papel es **xy**; el suelo, si
la figura tiene suelo, es **xz**, y una altura es `y`.

La convención se eligió para que `view3d(azimuth=0, elevation=0)` sea la **identidad**: sin
cámara —o con la cámara al frente— el lenguaje se comporta exactamente como en el resto de esta
referencia, y una figura plana no paga nada por que esto exista.

### `view3d` — la cámara

Sentencia de estado con alcance, como `translate` o `rotate` ([§9](#9-transformaciones)): vale
desde donde aparece hasta el fin del bloque. Hay dos proyecciones y **una sola sentencia**, con
`type=`: una figura declara *una* cámara.

```octave
view3d(azimuth=35, elevation=25)                     % axonométrica — la de default
view3d(type="oblique", angle=45, foreshorten=0.5)    % oblicua (caballera/gabinete)
```

**Axonométrica ortográfica** (`type="axonometric"`, o nada) — acimut θ, que gira la escena sobre
la vertical, y elevación φ, que levanta la cámara sobre el horizonte:

    X = x·cos θ + z·sin θ
    Y = y·cos φ + (x·sin θ − z·cos θ)·sin φ

Los casos que conviene tener a mano para orientarse: θ=φ=0 es la identidad; θ=0, φ=90° da la
**planta** (se ve desde arriba); θ=90°, φ=0 da la vista desde +x.

**Oblicua** (`type="oblique"`) — la cara frontal, la de `z=0`, **conserva su forma real
siempre**, sea cual sea `angle`; solo la profundidad recede, en la dirección `angle` y acortada
por `foreshorten` (1 = caballera, 0.5 = gabinete):

    X = x − z·f·cos(angle)
    Y = y − z·f·sin(angle)

Es la proyección de las figuras de libro donde una cara tiene que poder medirse. Defaults:
`azimuth=0 elevation=0`; `angle=45 foreshorten=0.5`. Los ángulos van en **grados**.

### `plane3d` — dibujar sobre un plano de la escena

Sentencia con alcance, como las transformaciones: dentro del bloque, las coordenadas son
**locales al plano** y el dibujo corriente se proyecta solo.

```octave
plane3d(at=[0,0,0], u=[1,0,0], v=[0,1,0])   % los defaults: el plano del papel
```

`at` es el origen local, y `u` y `v` son los dos vectores del plano, que **llevan la escala**:
el local `(0,0)` cae en `at`, el `(1,0)` en `at+u` y el `(0,1)` en `at+v`.

```octave
view3d(azimuth=35, elevation=25)

% una pantalla vertical, y un anillo dibujado SOBRE ella
{ plane3d(at=[8,0,0], u=[0,0,1], v=[0,1,0])
  rectangle { 0 0  1.4 4.2 }
  circle(0.6) { 0.7 2.1 } }

% los meridianos de una esfera: siete elipses en dos renglones
for k = 0 to 6 {
    lam = k * pi / 7
    { plane3d(u=[cos(lam), 0, sin(lam)], v=[0, 1, 0])
      circle(2) { 0 0 } }
}
```

📌 **Ese `circle` sale como la elipse exacta de su proyección**, no como una aproximación ni
como una elipse que hubo que medir: el motor representa una elipse por su centro y sus
semidiámetros conjugados, que es precisamente la forma cerrada de proyectar un círculo del
espacio. Vale igual en EPS, SVG y PDF.

📌 **Dentro de un `plane3d` funciona el dibujo 2-D de siempre** —`sine`, `smooth`, `bezier`, un
`polygon` relleno, `place` de una struct—, porque lo único que cambió es la matriz vigente. Una
onda sobre un plano del espacio es un `sine` corriente; no hay que muestrear nada a mano. Y el
`from`/`to` de un `arc` sigue siendo el ángulo **del plano**, no el de la página.

### `xyz(x, y, z)` — un punto suelto del espacio

Para lo que no pertenece a ningún plano: los rayos, las líneas de construcción, el rótulo que
cuelga de un punto. Devuelve el punto **ya proyectado**, así que se escribe donde va una
coordenada.

```octave
view3d(azimuth=35, elevation=25)
h = 6   d = 1.2

polyline { xyz(0, h, 0)   xyz(3*d, 0, 5*d) }     % un rayo, de la óptica al suelo
text("CIV") { xyz(3*d, 0, 5*d) }
```

> ⚠️ **`xyz()` va FUERA de todo `plane3d`.** El punto que devuelve ya está en coordenadas del
> documento; dentro de un `plane3d` se transformaría **dos veces** y caería en cualquier parte.
> Dentro de un plano se dibuja en coordenadas locales, que es justo lo que hace innecesario a
> `xyz()` ahí.

### Piezas sólidas

`lib/pseudo3d.mg` ([§12](#12-bibliotecas)) trae dos, construidas sobre lo anterior: `prisma(w,
h, d, pos=[x,y,z])`, una caja sombreada de claro a oscuro que dibuja las caras visibles desde la cámara vigente, y
`lamina(h, d, pos=…)`, la placa de una sola cara con trama. Ambas se colocan en coordenadas de
la **escena** con `pos=` — `at=` sigue siendo la palabra de colocación de una struct
([§8](#8-estructuras)), y sirve para correr la pieza en la página *después* de proyectarla.

⚠️ **Entre dos piezas manda el orden de escritura:** la más lejana se escribe primero. Cuál es la
más lejana depende de la cámara, y no hay z-buffer que lo decida.

---

## 14. Cómo falla el compilador

<!-- mg-mensaje: Error de evaluación en | variable no definida: | , llamada desde | ln: argumento no positivo -->

MG **aborta** en vez de producir una figura a medias: un error de evaluación, un `include`
que no resuelve, un conteo impar de coordenadas, un argumento que la primitiva no usa
(`dot(r=2)`: el radio de `dot` es `size=`) o un valor que no está en su lista
(`align="centre"`, `yscale="lgo"`) terminan la compilación con código 1. Los
**avisos** no fatales sí siguen, y salen por `stderr`: un color desconocido (cae a negro), un
carácter sin glifo (se descarta) o una figura cuyo dibujo entero quedó fuera del lienzo
([§15](#15-errores-comunes)) — ahí no hay nada que corregir por el compilador, pero sí algo
que mirar.

Los errores dicen dónde, como `archivo:línea:columna`: el archivo principal con el nombre que
le diste en la línea de órdenes (`fig.mg:4:8`), y uno incluido con su ruta (`lib/mia.mg:2:9`).
Es la forma que un editor sabe seguir hasta la línea. En los errores de **evaluación** —una variable sin
definir, una raíz de un negativo— la posición es la del **inicio de la sentencia** que se
estaba ejecutando, no la del término culpable. Si ocurre dentro de una `struct` o de un
trayecto, se añade desde dónde se llamó o se usó:

```
Error de evaluación en lib/mia.mg:3:3: variable no definida: radio
  en la struct Marca, llamada desde fig.mg:5:1
```

Eso es deliberado: **un documento inconsistente no debe producir salida**. En una figura
derivada de fórmulas, un error de física suele aparecer como error de compilación — dar mal
la profundidad de un pozo de Morse hace que su punto de retorno deje de existir, y lo que
salta es `ln: argumento no positivo`.

**Compilar por partes.** `exit`, en una línea al **nivel superior** del archivo, detiene ahí
la lectura: lo que sigue se ignora, incluidos sus errores de sintaxis. Sirve para levantar
una figura por etapas sin comentar el resto ni mantener copias. Cada vez que corta, el
compilador avisa en qué línea y de qué archivo, para que un `exit`
olvidado no deje una figura incompleta sin que lo notes.

```octave
polyline { 0 0  1 1 }
exit                       % de aquí para abajo, como si no estuviera

polygon { 2 2   3 2        % a medio escribir: sin cerrar la llave, y sobra una coord
```

> `exit` es de tiempo de **lectura**, no de dibujo: dentro de un `if` no sería condicional
> (la condición se evalúa después), así que anidarlo es error. Y no sirve para parar una
> recursión — para eso, el `if` de §8.

> ⚠️ **`exit` calla los errores de sintaxis de más abajo, pero no los léxicos** (un `@`
> suelto, una letra acentuada fuera de una cadena) ([detalle](#15-errores-comunes)).

---

## 15. Errores comunes

<!-- mg-mensaje: la figura sale EN BLANCO | la figura sale VACÍA | solo puede ocupar el 11.1% del ancho del lienzo | variable no definida | este '{' abre un bloque de ámbito -->

Los tropiezos que se repiten, con el síntoma primero — porque cuando ocurren no se sabe
todavía cuál es la causa. Los tres primeros son, con diferencia, los más frecuentes.

**No se ve nada, o se ve a medias, o «solo salen 3 puntos».** Casi siempre los datos caen
**fuera de `world_window`**, que es un recorte fijo y no se ajusta a lo que dibujas. Si tu
curva vive en `y` de 9 a 15 y la ventana va de 0 a 8, el compilador dibujó bien: fuera de
cuadro. **No hay ningún error**, y por eso el síntoma parece un bug del motor (una figura
vacía, un EPS casi en blanco). Antes de sospechar del motor, comprueba que el rango de tus
datos quepa en la ventana. Le pasa hasta a quien conoce el lenguaje.

> Cuando **todo** cae fuera, MG sí avisa (`la figura sale EN BLANCO`) y te dice en cm dónde
> quedó el dibujo y dónde el lienzo. Si se sale solo en parte, se calla: salirse por un borde
> es a menudo deliberado.
>
> También avisa si **nada** dibujó (`la figura sale VACÍA`), y nombra las `struct` y los trayectos que
> definiste sin usar: definir una `struct` no la dibuja, hay que invocarla.

Y el caso hermano, que no es un recorte sino una **proporción**: los datos caben en la
ventana y aun así la figura sale como una tira ilegible. El motor es isométrico ([§2](#2-el-lienzo-y-las-unidades)),
así que una `world_window 0 1 0 6` en un `display_size 12 8` usa la misma escala en los dos
ejes —la que hace caber el eje largo— y el eje x entero acaba midiendo 1.3 cm de los 12. MG
avisa cuando la ventana deja más del 80 % del lienzo en blanco en algún sentido (`la ventana
del mundo solo puede ocupar el 11.1% del ancho del lienzo`), y suele ser la señal de que
escribiste la ventana en las unidades de tus datos. Es un aviso y no un error: la figura se
escribe igual, porque dibujar así es lo que pediste. **La ventana del mundo es
para figuras cuyos dos ejes comparten unidad** (un plano, una órbita, un mapa). En cuanto x
e y midan cosas distintas, o sus rangos difieran por más de dos o tres veces, lo que quieres
es un [`plot`](#11-gráficas), que mapea datos a una caja y estira cada eje por su cuenta.

**Un `{ }` se queja de un `-` con espacio, o de un número impar de coordenadas.** Dentro de un
bloque el **espacio** separa los valores, y eso decide qué es un `-`:

| escribes | es |
|---|---|
| `{ x-1 y }` | dos valores: la resta `x-1`, y `y` |
| `{ x -1 }` | dos valores: `x` y `-1` |
| `{ (x - 1) y }` | dos valores: entre paréntesis el espacio no separa |
| `{ x - 1 y }` | **error**: no se sabe si es resta o signo |

El `+` va igual, salvo que no existe como signo: `{ x +1 }` también es error. `*`, `/` y `^` no son
ambiguos y admiten espacios. Un número impar de coordenadas suele ser un valor olvidado o un signo
donde querías una resta. Y una **llamada a función va pegada** (`f(x)`): con un espacio, `f (x)`,
el `(` es un término aparte, no una llamada.

**`dot(2, &p)` no compila y el error habla de una expresión inesperada.** El trayecto va
**siempre como primer argumento** y el resto nombrado detrás: `dot(&p, size=2)`,
`marker(&p, shape="x")`, `polybar(&p, width=0.5)`. O dentro del bloque: `dot(2) { &p }`.

**El texto se ve enorme al reducir la figura.** El texto es una cantidad **física** (pt) y
los paneles son cantidad de **mundo**, así que achicar `display_size` no achica el texto: lo
agranda en relación con el dibujo, y los rótulos se encabalgan. Para una figura más pequeña,
baja `font_size`; el lienzo no es la palanca.

**`polyline(…, outlinefill)` da error, y `polyline(align="center")` también.** Ninguno de
`outlinefill`, `font`, `font_size`, `align` y `valign` es un atributo de estilo genérico: como
atributo entre paréntesis solo valen donde son argumentos **propios** de la primitiva, o sea
en `text()` —`text("m", align="center", font_size=9) { 5 1 }` es correcto—. Fuera de ahí van
como **sentencia de estado**. `outlinefill` no vale como atributo en ninguna primitiva: el
contorno sobre un relleno se pide dando `color=` junto a `fill=`, que ya implica contornear.

**Una curva acumulada con `+=` sale desplazada.** `+=` **suelda** las curvas: `sine`, `smooth` y
`&otra` se trasladan para continuar donde acabó lo anterior. Un bloque de puntos `{ … }` no se
traslada: se añade en las coordenadas que escribiste. Si calculas los puntos tú, usa el bloque.

**Dentro de un lazo, el trayecto se queda solo con la última pieza.** `x = …` lo empieza de
nuevo en cada vuelta: la semilla va **antes** del `for`, y dentro, `x += …`.

**«variable no definida» en un trayecto que usa una `struct`.** El trayecto se evalúa donde se escribe, y
ahí los parámetros de la `struct` no existen. Decláralo dentro de ella, o pásalo como argumento
(`struct S(&p)`).

**`place` me dibujó una línea que yo no pedí.** Con **dos** puntos `place` no es «una copia
por punto» sino una **línea guía con algo encima** —la flecha con etiqueta de toda la vida— y
dibuja la línea: `shift` mueve el ejemplar, `both_sides=true` pone dos, `gap=` parte la línea
para dejar hueco a un letrero, y la forma sobre **arco** (`r=`, `from=`, `to=`) también la
dibuja. Para sembrar copias sin línea: da **3 o más** puntos, o usa `count=` sobre los dos.

**La malla logarítmica no pasa por mis puntos.** «No lineal» no quiere decir «log». La escala
log es para datos **multiplicativos** —cada paso multiplica— y no existe en valores ≤ 0. Si
tus puntos simplemente no están regularmente espaciados (una parábola, una `1/r`, algo que
cruza el cero), ninguna malla log va a pasar por ellos. Lo que quieres no es una escala de
eje sino **líneas guía en los puntos**, dibujadas en el mismo lazo que genera los datos.
Malla regular y «líneas donde están los puntos» son cosas distintas — la misma distinción que
hay entre `grid=` y `rule`. Ver `examples/tiro_parabolico.mg`.

**«Este `{` abre un bloque de ámbito y su contenido son sentencias, pero empieza con un
número».** El bloque de coordenadas tiene que empezar en la **misma línea** en la que acabó la
cabeza de la primitiva —el `)` de los argumentos, o el nombre si no lleva—:

<!-- mg-expect-error -->
```octave
rectangle(fill="red") { 0 0  4 3 }         % ✅
rectangle(fill="red")
    { 0 0  4 3 }                           % ❌ error: el { va en la línea de arriba
```

Por dentro no hay restricción: los argumentos, una lista y el propio bloque de coordenadas
pueden partirse en varias líneas y llevar comentarios, con tal de que el `{` haya abierto ya.

```octave
rectangle(gradient=["magenta",      % una lista partida…
                    "red"]) { 0 0  4 3 }   % ✅ …pero el { sigue arriba
polyline { 0 0
           4 4 }                           % ✅ el bloque abierto sigue en la línea de abajo
```

**Por qué el compilador lo cuenta así:** un `{ }` suelto **es un constructo válido** —el bloque
de ámbito de [§9](#9-transformaciones), el de `{ translate 3 2  Cuadro() }`—. Así que no ve una
primitiva rota: ve una primitiva sin coordenadas y, a continuación, un bloque de ámbito lleno de
números donde esperaba sentencias. El error nombra esa causa y te da **la línea que hay que
juntar**. Dentro del cuerpo de un `for` o un `if` el mismo `{ 0 0 }` da la otra mitad del
diagnóstico: ahí no hay nada que juntar, y lo que se quiere es acumular los puntos en un trayecto
con `+=` ([§10](#10-álgebra-de-trayectos)).

**Puse `exit` y sigue fallando más abajo.** `exit` calla los errores de **sintaxis**
posteriores —llaves sin cerrar, una primitiva mal escrita, coordenadas impares—, que es el
caso normal del código a medio escribir. No calla los **léxicos**: un carácter que el lenguaje
no reconoce (`@`, o una letra acentuada fuera de una cadena) aborta igual, porque el archivo
se convierte en tokens **entero** antes de leerse. Una nota en prosa debajo del `exit` va en
un comentario `%`.

> 💡 **Los comentarios `%` sí admiten acentos** —y eñes, y cualquier cosa: el lexer se salta
> el comentario entero sin mirarlo. La regla de los acentos vale para el **código**, no para
> lo que escribes sobre él.

**Un lazo hace una vuelta de más o de menos.** `to` es **inclusivo** y `count` es una
**cantidad**: `for i = 0 to 4` da cinco vueltas y `repeat(…, count=4)` da cuatro copias.

---

## 16. Referencia rápida

**Primitivas** · `polyline` `polygon` `rectangle` `circle` `ellipse` `arc` `dot` `marker`
`bezier` `smooth` `polybar` `sine` `compound` `clip` `text`

**Sentencias de estado** · `color` `fill` `line_width` `dash` `cap` `join` `hatch` `hatch_gap`
`outlinefill` `font` `font_size` `align` `valign`

**Configuración** · `display_size` `world_window` `max_depth` `exit`

**Transformaciones** · `translate` `rotate` `scale` `shear`

**Escena pseudo-3D** · `view3d(azimuth=, elevation=)` / `view3d(type="oblique", angle=,
foreshorten=)` · `plane3d(at=, u=, v=)` · función `xyz(x, y, z)`

**Control** · `for … to … [step …] { }` · `if … { } else { }` · `struct` (recursivo) · `include`

**Colocación** · `place` `fit` `repeat` · invocación `Nombre(at=, scale=, rotate=)`

**Trayectos** · `x = …` · `x += …` · `&nombre` · `concat` `reverse` `flip_x`
`flip_y` `transpose` `rotate` `scale` `translate` `shear` · generadores `sine` `smooth` · reducciones `path_width`
`path_x_min_at_y` `path_x_max_at_y` · muestreo `sample` `point_at` `angle_at` (argumento `curve=`)

**Gráficas** · `plot` `xaxis` `yaxis` `axis` `rule` `legend`/`entry` `table`/`row` `grid`
`numbers` `ticks`

**Funciones** · `sin` `cos` `tan` `asin` `acos` `atan` `atan2` `sqrt` `abs` `min` `max` `exp` `ln` `mod`
`deg` `rad` `len` `length` `str` `gray` `xyz` · propias, `f(x) = …`
· constantes `pi` `true` `false`
