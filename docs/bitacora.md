# Bitácora de ingeniería — MetaGráfica V3

> **Qué es esto.** El registro, por sesión, de **qué se cambió y POR QUÉ**. Vivía dentro de
> `CLAUDE.md` —donde eran 1079 de sus 1225 líneas— y salió de ahí el 2026-07-22: es material
> para cualquiera que vaya a tocar el compilador, y un archivo con nombre de herramienta es
> el único que un colaborador humano no va a abrir nunca.
>
> **Para qué sirve, en concreto:** para no re-litigar. Antes de cambiar una decisión del
> motor, busca aquí si ya se discutió; muchas entradas traen la medición que la sostiene, y
> varias registran el camino que se probó primero y **no** funcionó.
>
> **Dónde va cada cosa** (el reparto se fijó el 2026-07-22):
>
> | documento | contesta |
> |---|---|
> | `README` | qué es y por qué importa |
> | `docs/referencia.md` | cómo se escribe X |
> | `CONTRIBUTING.md` | cómo trabajo en esto — **la regla** |
> | **este archivo** | por qué es la regla, y cuándo se decidió |
> | `especificacion_mg.md` | por qué el lenguaje es así, y a dónde va |
> | `PENDIENTES.md` | qué falta |
>
> Orden **cronológico**, lo más nuevo al final. Las entradas no se reescriben cuando algo
> cambia después: son el registro de lo que se sabía ese día. Si una entrada y el código se
> contradicen, gana el código — y conviene añadir una entrada nueva, no editar la vieja.

---

Cerrado en la sesión del 2026-07-09 (ver commits recientes): `polyline(closed=true)`
(§4.1); `hatch` y `outlinefill` como **sentencias de estado** (§4.11; la trama usa el
color de relleno, el contorno es explícito); concatenación de cadenas con `+` y `str(x
[,decimals])` (§5.2); `_`/`^` (sub/superíndice) **solo en modo matemático `$…$`** (§14);
y varios arreglos EPS (font_size scoping, fuga de estado por-primitiva, cshow/ellipse,
rect doble-stroke).

Cerrado más tarde el 2026-07-09 (segunda tanda, commits `dd84925`..`8aa7fa5`):
- **Build** (`dd84925`): libharu se liga como biblioteca estática (`obj/haru/libharu.a`,
  regla `ar`) en vez de listar ~45 `.o` en el enlace; un cambio menor al motor recompila
  solo su `.o` y re-liga sin re-archivar haru.
- **Patrones de relleno §4.11 (Fases 1–3 de `plan_patterns.md`)**: `hatch` pasó de índice
  entero a `FillPattern` en `dspstate` (nuevo `GraphicsItem` `HatchAttr`; `Display::setHatch`),
  con `hatch` **sobrecargado** (número = ángulo LIBRE de una familia; cadena = estilo
  `"hatch"`/`"hatchback"`/`"crosshatch"`) y `hatch_gap` libre. EPS dejó los 4 procs PS fijos
  por un barrido genérico por ángulo (igual método que PDF); SVG teja el crosshatch con las
  dos diagonales de un tile `gap·√2`. Se corrigió el ángulo SVG reflejado por el flip global
  `scale(1,-1)` (`rotate(90-a)`, no `a-90`). Verificado EPS/SVG/PDF idénticos para ángulos
  libres y nombrados.
- **Texto (tres arreglos, §4.8/§7.5/§14.3)**: (1) EPS sincroniza el caché de fuente
  `dev_face/dev_size` con `gsave/grestore` (antes un `grestore` revertía la fuente del
  dispositivo pero el caché quedaba obsoleto → el guard omitía el `setfont` y el texto salía
  con la fuente vieja; etiquetas encimadas en fill_styles). (2) `text()` ahora **honra sus
  atributos por-primitiva** (antes se parseaban y se ignoraban): `font_size` (alias `size`),
  `color`, `align`, `valign` como estado acotado con push/pop; (3) `font=` (cara) como cara
  inicial de `parse_text`, horneada en el `Text`. Verificado en los tres backends.

**Fase 4 de patrones CERRADA** (`plan_patterns.md`): la spec §4.11 y `fill_styles.mg`
están al modelo nuevo, y la limpieza de código muerto está hecha —`patternFor`/`AT_FPATRN`
/`max_fillpattern` borrados del compilador V3 (`Display.h`, `EPSDisplay`, `PDFDisplay`,
`primitives.cpp`); solo sobreviven en `src/mgpp.l` y `src/Parser.cpp` (front-end V1,
fuera del build) como referencia legible del traductor `mg1to2.py`. También arreglado el
wart de `fopen`: `EPSDisplay::start` ahora reporta y `exit(1)` si la ruta no es escribible
(antes segfault). Bug de contorno de `polygon` con `outlinefill` resuelto: `Polyline::draw`
cierra la costura (`closepath`) para todo `GI_POLYGON`, no solo con `closed=true` (el
`closepath fill` del relleno va dentro de gsave/grestore en EPS/PDF y no persiste).

### Cerrado en la sesión del 2026-07-11 (commits `51368c3`..`fig2-1`)

- **Marcadores §B**: struct del usuario como marcador (`marker_end="Arrowr"`) por la ruta `Dot`
  (`Display::marker` toma `const MarkerShape&`; `markerShapeFromStruct` extrae la geometría).
- **Texto matemático (fuentes) en EPS/PDF**: (1) ASCII dentro de `$…$` salía EN BLANCO en EPS
  (la migración LM Math `0b040c3` solo cubrió PDF/SVG) → ASCII math ahora va a Times-Italic;
  (2) run MIXTO griego+ASCII (`$\Delta V = W_B - W_A$`): la Δ salía como ¢ (EPS/PDF) y el
  subíndice embarrado (SVG). Fix raíz en `text_parser.cpp`: la cara por defecto del math pasa a
  `FN_TIMES_ITALIC`; el griego entra por `\comando` como `FN_TEX_CMMI` en run AISLADO → no se
  fusiona. EPS/PDF además parten cualquier run cmmi en segmentos griego/ASCII.
- **§19 rotación de texto**: `rotate 90 text(...)` ahora gira los GLIFOS en los 3 backends
  (`text()` saca el ángulo de `mt`; SVG `<g rotate>`, EPS `gsave/rotate`, PDF `SetTextMatrix`).
- **Parser — aridad acotada en sentencias de estado**: `line_width 0.5  P()` en un renglón ya
  NO se traga `P()` (antes leía args "hasta newline"). Varias sentencias por línea, como
  translate/rotate. hatch=1-2 args, outlinefill=0-1, resto=1.
- **Ports fieles**: `fig4-10` (rediseño 3 paneles, etiquetas en coords de panel) y **`fig6-10`**
  (puntos de ocupación con `for`+`dot()`; huecos de letrero con `place(gap=)` = LNST gap V1;
  encuadre = ensanchar `world_window` al aspecto del display, reemplaza el `SCST` anisótropo V1).
  `fig2-1` cerrada. **Lección durable:** figura "apretada en un eje" = aspecto de `world_window`
  ≠ aspecto de `display_size` (el meet isométrico letterboxea).
- **Harness golden REACTIVADO** (ver "Build and test"): `bash test/run.sh check` → ok=32.

### Cerrado en la sesión del 2026-07-12 (pseudo-3D, ver `plan_pseudo3d.md`)

Soporte de ilustración pseudo-3D por **proyección oblicua**, **sin tocar el motor**
(hallazgo clave: `shear` YA existía en V3 como sentencia §11.1 y en `transform=`; el
draft del plan asumía falsamente que faltaba). Todo por composición de primitivas 2D:

- **`lib/pseudo3d.mg`** (biblioteca nueva): structs `plano(w,h,k,…)` y
  `prisma(w,h,d,a,f,…)` por **vértices COMPUTADOS** de los params (la oblicua se hornea
  en el polígono; nada de shear ambiental ni gimnasia de ventana → cada pieza se coloca
  con `at=`/`scale=`/`rotate=`). Trig en **radianes** (`cos(a*pi/180)`); `gray(g)` de
  default. Sin z-buffer: orden de pintado = orden de escritura.
- **`examples/simulate3d/`** (carpeta nueva, fuera de la red golden): `fig10-2v3.mg`
  (planos cizallados grises = `FGRAY -80`; `shear 0.4 0` en bloque acotado; base angosta
  vía `world_window 0 2.5 0 1`) y `fig2-7b-v3.mg` (panel b: láminas `hatch` inline,
  cristal `prisma`, pantalla `plano`, anillo `ellipse` directa — calibrado al original).
  `fig2-7v3.mg` = panel a (Bragg 2D, ya existía, NO usa pseudo-3D). Los `.png` son los
  oráculos de calibración (los `.eps/.pdf` grandes de V1 quedan fuera de git por
  `.gitignore`). Compilan EPS/SVG/PDF.
- **Footgun del lenguaje V3 documentado**: identificador desnudo seguido de `(` se parsea
  como llamada a función (`dx (h+dy)`→`dx(h+dy)`); en coords, parentizar: `(dx) (h+dy)`.

Pendientes pseudo-3D (opcionales, ver `plan_pseudo3d.md`): `hatch` como parámetro de
`plano` (hoy las láminas van inline); refactorizar `fig10-2v3` para usar `plano`; puntos
3D arbitrarios como generador §13 (Fase 3, si algún ejemplo lo pide); `box_axis` (Fase 4,
diferida). Isométrica verdadera (3 ejes) es caso posterior a la oblicua.

### Cerrado en la sesión del 2026-07-14 (dos bugs de EPS + `fig6-4` con axis, ver `plan_plot.md`)

Al portar `fig6-4` (Geiger-Nuttall: x lineal, **y logarítmico**) salieron dos bugs del
motor **solo-EPS** (SVG/PDF renderizaban bien), ambos corregidos (commit `7194975`, red
golden intacta `ok=32`):

- **`/undefined in ellipse`**: `fit(stretch=true)` sobre una struct con `circle(...)` da
  elipses al dibujar (`EPSDisplay::arc` compara normas de columna del CTM), pero el proc
  `/ellipse` solo se definía según la bandera de parse-time `flags.using_ellipse`, que no
  cubre ese caso (sí `SCST x≠y`/`shear`/`ellipse()` explícito). **Fix de raíz:**
  `EPSDisplay::arc` define `/ellipse` en su **primer uso** (miembro `ellipse_defined`);
  desacople draw-time/parse-time resuelto sin ampliar la heurística de parse (que habría
  metido el proc en casi todo documento con `fit(stretch)`, ubicuo en V3).
- **Rótulos de `axis` en blanco**: `axis`/`numbers`/`grid` emiten etiquetas con `FN_NOFACE`
  ("hereda ambiente") y `Text::draw` **omite `setFontFace`** para `FN_NOFACE` (`text.cpp:416`);
  si el documento nunca fijó `font`, EPS hace `show` sin fuente actual → invisible. **Fix:**
  guard en `EPSDisplay::text()` — si nunca se emitió fuente (`dev_size<0`), fija la cara
  vigente o Times-Roman. Cero churn (un `text()` normal hornea `FN_DEFAULT`, no lo toca).

- **`examples/fig6-4v3-clean.mg`** (commiteado; versión limpia con `axis`): ejes con `axis()`
  en vez de polilínea-en-L + `ticks()` a mano; puntos = `dot()` **físicos** (redondos, no
  `circle` que el stretch deforma → es la causa del bug #1). El eje y log se rotula a mano
  (`10^n` en `text()` math) porque `axis` aún no hace `scale="log"`. Los archivos crudos
  `examples/fig6-4.mg` (original V1), `fig6-4v3.mg` (traducción literal) y `fig6.4.png`
  (oráculo) quedaron **sin commitear** (working tree).

### Cerrado en la sesión del 2026-07-14 (`axis` maduro + red de pruebas; ver `plan_plot.md`)

**Fases 1 y 1.5 de `plan_plot.md` HECHAS**, todo en `AxisStmt::exec` (`parserv3.cpp`), más
los ajustes de fidelidad que salieron de calibrar `fig6-4` contra el original del libro:
- `scale="log"` (from/to en **valores**, no exponentes; marcas iterando el **exponente
  entero**, sin deriva flotante; rótulos `10^n` por markup math, n=0→`"1"`; `minor=true`),
  `strip_zero=true`; errores claros con from/to≤0 o step no entero.
- **Auto-alineación de etiquetas** por lado (center/top horizontal, right/middle vertical);
  override `label_align=`/`label_valign=`. `extend=` (alarga solo la línea, en unidades del
  eje). `label_gap` 8→**4 pt** (ahora mide al **borde** de la etiqueta, no al baseline) y
  `title_gap` nuevo (desacopla el título, antes `label_gap*3`). **Título centrado** a lo
  largo del eje (en el vertical, sobre la base rotada).
- **Bug de PDF arreglado:** `PDFDisplay::text()` hacía `if (!current_font) return;` sin
  fallback → el texto con cara ambiente (`FN_NOFACE`: rótulos de axis/numbers/grid) salía
  **en blanco** si el documento nunca fijaba `font`. Era el análogo del guard `dev_size<0`
  de EPS, nunca reflejado en PDF.

**Red de pruebas ampliada** (ver "Build and test"): PDF entró al golden (libharu resultó
byte-determinista) + compuerta `gs` (`psfail`); `fig6-4v3-clean` promovido al corpus.
**Ambas compuertas se verificaron reintroduciendo a propósito los bugs que deben cazar.**

### Cerrado en la sesión del 2026-07-15 (`plot` Fase 4: lineal+log+grid, ver `plan_plot.md`)

**Fase 4 HECHA: `plot { }`** (constructo tipo `compound` en `parserv3.cpp`, `PlotStmt`/
`parsePlot`). Bloque de contenido en **unidades de datos** + rangos `x=`/`y=` + caja física
`box=` (default = ventana vigente). `plot` **transforma las coordenadas de su contenido**:
- **Ruta lineal** → matriz envolvente datos→box (`FitStmt::fitMatrix` con stretch); hasta
  structs invocadas funcionan.
- **Ruta log** (`xscale`/`yscale="log"`, log **no es afín**) → el contenido se ejecuta a una
  lista temporal y se remapean **solo los puntos** de cada item (`getType()`+`getPath()`/
  `setPath()`; anclas de `text()` vía `getGraphicsStateType()`+`getPosition()`/`setPosition()`,
  solo `GS_PLUMEPOSITION`). Radios/anchos/font son miembros aparte o `Attribute`s → el mapper no
  los alcanza (invariante físico gratis).
- **Ejes** `xaxis`/`yaxis` interceptados por el parser, heredan `from/to/scale` de `plot` y se
  dibujan en coords exteriores (NO pasan por el mapper).

Huella en el motor: **dos accesores const** en `GraphicsState` (`getPosition()`/
`getGraphicsStateType()`), **cero elementos gráficos nuevos** — todo es trabajo de parser.

- **Estilo por-eje** (`AxisStmt`, aplica también al `axis` suelto): `line_width=`/`color=`
  (calcado de `GridStmt`) + `label_font=`/`label_size=` (hermanos de `title_font`/`title_size`),
  acotados con push/pop. **Resuelve** que los ejes de `plot` se dibujan FUERA del envoltorio de
  contenido → un `line_width`/`font` suelto en el bloque NO les llegaba.
- **`grid=`** (un solo arg: `true`=gris default / un color / `false`=sin): capa de **fondo**
  (z-order correcto, se pinta antes del contenido), reusa `axis(ticks="grid")` con los `step`
  de `xaxis`/`yaxis` → malla auto-alineada; log gratis. El `base` de la retícula del eje pasó a
  la **línea del eje** (no al origen de ventana).
- **Tres errores claros** (Paso 5): structs colocadas en un plot **log** (bandera de contexto
  `g_plotLogContext` con save/restore, consultada por invoke/repeat/fit-de-struct/place);
  `grid()`/`ticks()`/`axis()` **pelado** en contenido log (`GI_TICKS` lleva un VECTOR); rango
  log ≤0. `fit`-de-**path** sí compone (hornea matriz afín) → no se bloquea.
- **fig2-3** (lineal) y **fig6-4** (log) portadas a `plot { }`. fig6-4: datos en **valores
  reales** (conversión píxel→dato con script de un solo uso, inversión en `plan_plot.md`), cero
  coord digitalizada, cero `text()` de potencias de diez. Layout del libro (eje x bajo la 1ª
  década): `box` de fondo en y=0, rango y extendido a `1e-20`, `yaxis(start=1e-15)`. El título
  del eje y quedó `text()` manual (horizontal, estilo libro) porque `yaxis(title=)` lo rotaría.

**Bug cazado EN REVISIÓN (Lecciones 1 y 3 del plan):** la ruta log volcaba el contenido SIN
envoltorio `GS_PUSHSTATE`/`GS_POPSTATE` (la lineal lo tiene vía la matriz) → el `fill "black"`
de los puntos se **fugaba** a los ejes → sus líneas/marcas salían **rellenas sin trazo =
invisibles en PDF/SVG** (EPS lo toleraba). **Ni el golden por bytes** (bendecía la salida rota)
**ni la compuerta `gs`** (solo mira el EPS) lo cazaban → motivó la **Capa 3** (paridad entre
backends, ya HECHA — ver "Build and test"; su detector de "línea rellena" caza justo esto).
Fix: acotar el contenido log con push/pop, como la lineal. `make` limpio, `gs` OK, golden `ok=51`.

### Cerrado en la sesión del 2026-07-15 (`base=` de ejes + `fig4-4` a 3 paneles)

- **`base=` en `xaxis`/`yaxis` dentro de `plot`** (§13.7): el eje cruza en el valor dado, en
  unidades de datos del eje **perpendicular**, en vez de quedar clavado al borde de `box`
  (`by0`/`bx0` literales). Reusa el `mapAxis` de `PlotStmt` → log gratis; `grid=` NO se mueve
  (barre la caja completa). ~20 líneas, cero churn en el corpus.
- **`examples/fig4-4.mg`** (Fig. 4.4 de Cambridge 2025 p. 78; entonces llamada fig4-5 — potenciales y estructura del espectro), en el
  corpus golden (17→18 ejemplos, `ok=54`). Primer ejemplo con **varios `plot` en un documento**
  (rejilla de 3 paneles) y con **ejes interiores** (eje `V` centrado en a); eje `x` sobre `V=0`
  en c) — sin `base=` no era portable). Las 3 curvas del V1 estaban **digitalizadas** a 69
  puntos sobre la caja unitaria de una struct, y resultaron **analíticas exactas** (ajustan a
  ~1e-6): `V=x²`, `V=1/r`, `V=1/(2r²)−1/r` (efectivo, centrífugo+Coulomb). Se calculan de la
  fórmula → cero coord digitalizada, y los retornos/rótulos se **derivan de E**. La caja
  unitaria de V1 había corrido el origen de b) y c) a un `r≠0` arbitrario; el port lo devuelve.
  Bug del original destapado: el V1 traía `DOT 5 011 .3` (punto decimal perdido) → la marca de
  `x'₁` se iba a x=454 y **falta en el libro**.
- Ejes esquemáticos (sin marcas ni números) = `xaxis(ticks="none", labels=false)`.
- Los 6 rótulos de eje (`V(x)`, `x`) quedan `text()` manual en coords de ventana: `title=` los
  **centra** y el libro los pone al **extremo** → pendiente `title_at=` (Fase 3 de `plan_plot.md`),
  que también absorbería el título manual de fig6-4.
- **Lección 7** (`plan_plot.md`): en bloques de coordenadas `+`/`-` y `(` interactúan — o
  parentizas todas las coords o ninguna.
- **Bug de `grid=`: no propagaba `start`** (`emitGrid`, `parserv3.cpp`). La retícula ES la
  marca barrida por el campo, pero nacía en `from` en vez de en el `start=` del eje → con un
  `start=` fuera de la malla `from + k·step` quedaba en **contrafase con su propio eje**
  (`step=2 start=1` → marcas en 1,3,5… y líneas en 0,2,4…). En fig2-3 y fig6-4 alineaba **de
  casualidad** (su `start=` cae a un número entero de pasos de `from`), por eso nunca se vio.
  Fix: propagar `start`. Único churn: fig2-3 pierde una vertical redundante en el borde de la
  caja que el eje y ya tapaba (verificado en el diff del EPS: 4 líneas, x=36.85pt = 1.3cm =
  bx0) → cero cambio visual, golden re-bendecido.
- **`evalError` ahora es FATAL** (`ast.h`, `std::exit(1)`): antes imprimía y seguía, así que
  un documento roto llegaba a la salida (`-nan` en el EPS) con **código 0** — archivo
  inválido + "todo bien". Abortar es seguro: `buildFromSource` (parse+exec) corre entero
  antes de que `main` abra el archivo, así que no queda salida a medias. `warn` sigue siendo
  el no-fatal (color desconocido → negro). Cero churn (`ok=54`).
- **Conteo impar de coordenadas = error de compilación** (`checkCoordPairs`, `parserv3.cpp`):
  antes la coord sobrante se descartaba en silencio **sin evaluarla** (lazos `i+1 < size()`),
  que es lo que esconde el footgun de arriba —`polyline { 1/u (u*u-u) }` colapsa a UNA coord
  y la primitiva desaparece muda—. Se valida en parse-time (línea/columna, antes de evaluar)
  en los 4 bloques que esperan pares: primitivas (**cada subtrayecto de `;` por separado**),
  `text`, literal de path §9 y locus de `place`. Cero churn (`ok=54`).

### Cerrado en la sesión del 2026-07-16 (`polybar`: parser + Fig. 5 del primer artículo)

**Cableado del parser HECHO** (`plan_polybar.md` Fase 1, `src/parserv3.cpp`).
El motor YA tenía la clase `Polybar` y su `draw()` (expande cada punto a un `rect()`), y el
mapeador log de `plot` ya contemplaba `GI_POLYBAR` — pero **el parser nunca lo despachaba**
(`polybar` no estaba en `isPrim()`, nada llamaba a `setWidth`/`setHorizontal`). Dos cambios:
`isPrim()` + construcción en `PrimStmt::exec` (`width` posicional o nombrado y **obligatorio**;
`dir="horizontal"`). Cero cambios en los tres backends. Golden intacto (`ok=54`).

**Las barras contiguas de un polybar no se tapan**: `rect()` hace fill dentro de `gsave` y
stroke afuera **por barra**, así que la barra k+1 cubre el borde de la k con su relleno y acto
seguido lo retraza. Requiere `outlinefill`; sin él un `fill` sólido las fusiona en una silueta.

**`examples/fig_polybar.mg` HECHO** = Fig. 5 de `docs/first_article.pdf` (p. 13; espectros de
CO₂ a 261 y 522 cm, área rayada = 0.374 µm). **Tres pasadas**, **3 decimales**, en el corpus
golden (18→19 ejemplos, `ok=57`). Primero que ejercita `polybar` y `fill`-SIN-`outlinefill`.
**Cero cambios al motor.** Verificado: checksum releído del `.mg` = 0.3695 (−1.2%, el número
predicho) y pasadas 1/3 idénticas; trama a 8.25 px (EPS/PDF) / 8.33 (SVG) vs **8.07 del
original** → `hatch_gap=1.4` fiel; bandas en los mismos valores en los 3 backends (la pasada
blanca borra igual). Método, medidas del escaneo y datos completos en `plan_polybar.md`.
Lo esencial que dejó:
- **Aquí SÍ se vale digitalizar** (a diferencia de fig4-4): es de **1988**, V0 imprimía directo
  a láser (no había EPS) y el PDF es un **escaneo** (JPEG 300 dpi + capa OCR, cero vectores).
  No hay fórmula que recuperar: es un modelo de banda de Smith (1969), no un `1−exp(−τ)`.
  **Verificador de la leyenda**: `Σ(a_522−a_261)·0.5 == 0.374 µm`; lo reconstruido da **0.3695
  (−1.2%)**. Si ese número se mueve, algo se rompió.
- **Bug de V0 fósil**: las etiquetas del eje y del escaneo están ~13.5 px **arriba** de su valor
  (centrado vertical de texto corrido). El cero se toma de la **línea del eje**, no de ellas.
  La meseta 14.0–16.0 está saturada en **1.000 exacto** (el tope del eje y cae en el mismo píxel).
- **La figura son tres pasadas**, no una barra blanca encima de una rayada (eso habría borrado
  los costados verticales, que sí están): trama sin contorno → blanco opaco sin contorno →
  contorno solo. Salen con lo que ya hay: `hatch=` enciende el relleno y sin `color=` no hay
  `outlinefill` (rellena sin trazar); un `polybar` pelado traza sin rellenar.
- **La tinta bajo λ=12..20 del escaneo NO son marcas de eje**: son cantos de barra (en λ=22,
  sin barra, no hay tinta) → el eje x va `ticks="none"`; el y sí lleva marcas adentro.
- **`$\lambda(\mu/rm)$`**: el `/r` termina el comando `\mu` (cualquier no-alfabético lo cierra)
  **y** pone la `m` en romano como el original; `\mu m` dejaría el espacio visible.
- Digitalizar del **escaneo a 300 dpi**, no de `examples/polybar.png` (captura de pantalla del
  mismo escaneo, **con el cursor del ratón encima**).
- **Medir, no mirar**: la trama del SVG *parece* más densa en una comparación a baja resolución
  (antialiasing del rasterizador); a 300 dpi los tres backends coinciden.

Pendientes conocidos de polybar (ninguno lo pide un ejemplo todavía): `width` es miembro aparte
(no va en el path) → el mapeador log de `plot` no lo alcanza y en un eje x **log** el ancho de
barra queda mal; y no hay `base=` (las barras siempre crecen desde 0). Ambos en §4.12 y
`plan_polybar.md`.

### Cerrado en la sesión del 2026-07-16 (nomenclatura §13 + renombre; `plot` EN PAUSA)

Al comparar con matplotlib/asymptote salió que **los nombres de MG estaban cruzados**:
`axis(title=)` era el *nombre del eje* (el `xlabel`/`ylabel` de todo el mundo) y `axis(labels=)`
los *tick labels* — los dos nombres que cualquiera alcanza primero significaban otra cosa, y
`title` ocupaba el del encabezado del plot, que MG no tiene. Cuatro commits (`d4c5c52`..`52be31a`):

- **§13.0 "Anatomía de una gráfica"** (normativa): un nombre por parte, reservados aunque la
  parte no exista. `plot(title=)` = encabezado; `axis(label=)` = nombre del eje; `tick_labels`
  = los números. **Sin `units=`**: van en la cadena del label (separarlas obliga a una política
  tipográfica no universal — SI `λ / µm` vs libros `λ(µm)`). `tick_labels` cubre 3 modos con un
  arg (true/false/lista), como `grid=`; por el 3º (no numéricos) **no** se llama `numbers=`.
- **Renombre HECHO** (`9d52325`). **Va en DOS FASES o colisiona** (`title_font→label_font` choca
  con el `label_font` que ya existía): primero `label_*→tick_label_*`, luego `title_*→label_*`.
  Los nombres viejos **fallan en compilación** (`checkRenamedAxisArgs`). 💡 **Técnica a repetir:**
  `label_font`/`label_size`/`label_gap` son válidos ANTES y DESPUÉS con distinto significado → no
  pueden fallar y el parser no los ve; la guardia fue que **el renombre es PURO** y exigir los 57
  goldens **byte-idénticos**. fig2-3 traía la trampa pura (`label_font` y `title_font` contiguos).
- **`label_at=`** (`1f19fe9`): `"center"` (matplotlib, fig2-3) / `"start"`/`"end"` (libro). El
  default de `label_gap` depende de `label_at` y no es magia: **lo que estorba depende de dónde
  lo pongas** (centrado libra la fila de rótulos; al extremo va más allá de ella). Absorbió los
  3 rótulos `x` de fig4-4.
- 🐞 **Bug del motor destapado por ese port:** `/i` y `/b` se tragaban **en silencio** sobre cara
  heredada. Las caras componen por OR de bits pero el centinela es `FN_NOFACE = -1`, que ya tiene
  **todos** los bits → `-1 | FN_ITALIC = -1`. Solo llegan con FN_NOFACE los rótulos de
  axis/numbers/grid; se escondía porque fig6-4 usa `/i` dentro de `$…$` (math *asigna* itálica) y
  funciona. Fix en `change_font_face`. **Lección: un centinela `-1` y un modelo de bits no conviven.**
- ⚠️ **Trampa documentada (§13.7), demostrada con medición:** `yaxis(base=0, label="V")` manda el
  nombre del eje **encima de los datos** (el label cuelga de la LÍNEA, y la línea se fue al centro).
  Ligado a la pregunta abierta de §13.5: matplotlib ancla el label a la **caja** (`set_ylabel` es
  método del Axes, no del spine). Coinciden salvo con `base=`. **No se cambió porque el anclaje a
  la caja no rescata su propio caso** (los `V(x)` de fig4-4 quieren altura común, que ningún
  anclaje da). Lo decide la primera figura donde estorbe.

**`plot` EN PAUSA (2026-07-16), con ejemplos completos y funcionales:** fig2-3 (lineal), fig6-4
(log), fig4-4 (3 paneles + `base=` + `label_at`), fig_polybar (`polybar` + 3 pasadas). Aparcado en
la spec, **sin implementar**: `rule` (§13.8, valores notables — hijo del `plot`, decidido), `table`
(§13.10); y los huecos que destapó `figure_02.pdf`: **texto multilínea** (§14.1), **retícula por
eje** (§13.6) y **`alpha`** (§4.11 — EPS no lo tiene nativo; es decisión de arquitectura, no un
atributo). Esperan figuras a propósito. `legend` (§13.9) se cerró (forma explícita) el
2026-07-17, ver abajo.

### Cerrado en la sesión del 2026-07-17 (`legend`, forma explícita; §13.9)

**Fig. 1** de `docs/first_article.pdf` (p. 8) desbloqueó `legend` (§13.9), como preveía
`plan_fig1.md`: 1 curva + 2 series de marcadores, digitalizada y portada a
`examples/fig1.mg` con la leyenda **a mano** primero (línea + 2 markers, sin caja) y
luego sustituida por el `legend { entry(...) { ... } }` real. Solo la fuente **explícita**
(§13.9 punto 2) quedó implementada; la automática vía `rule` (punto 1) sigue esperando a que
`rule` exista.

- **`legend` es hijo de `plot`**, como `xaxis`/`yaxis`: coords EXTERIORES (la caja física),
  nunca mapeada por datos, dibujada AL FINAL (encima de contenido y ejes). Cero elementos
  gráficos nuevos — reusa `FitStmt::fitMatrix` (MEET, `stretch=false`) para ajustar la muestra
  de cada `entry` (un bloque arbitrario en caja unitaria 0..1) sin deformarla a elipse, y
  `AT_TALIGN`/`AT_TVALIGN`/`AT_THEIGHT` (los mismos que usa el nombre de eje de `axis`) para el
  texto.
- **`at="top-right"/"top-left"/"bottom-right"/"bottom-left"`** ancla una esquina de la caja del
  plot con `margin=` (pt) de inset. **Insight de diseño:** el lado (`"left"`/`"right"`) fija el
  borde de la COLUMNA DE MUESTRAS, no el del texto — el compilador no puede medir el ancho de
  una cadena en parse-time (los tres backends lo resuelven en DRAW-TIME, cada uno con su propio
  mecanismo: `stringwidth` en EPS, `HPDF_Page_TextWidth` en PDF, `text-anchor` en SVG). Con
  `"...-right"` la muestra TERMINA en el margen y el texto CRECE a la izquierda desde ahí con
  `align="right"` nativo del backend — compone sin medir texto en ningún caso.
- Estilo físico (pt), como `tick_size`/`label_gap`: `margin`/`sample_width`/`sample_height`/
  `gap`/`row_gap`/`font_size`. Sin marco/fondo todavía (ninguna figura lo pide); `border=`/
  `fill=` esperan a la que lo pida, mismo criterio que el resto del lenguaje.
- Verificado en los tres backends (EPS+gs, SVG, PDF) — idénticos.

**`circle-dot` (⊙) añadido a §4.6**, resolviendo el pendiente #5 de `plan_fig1.md`: la serie de
Houghton en la Fig. 1 es ⊙, no ○ (`fig1.mg` usaba `"circle"` como aproximación). Es la
EXCEPCIÓN a "forma y relleno son ejes independientes" (§4.6): una forma compuesta con relleno
mixto por construcción. No pasa por `MarkerShape`/subpaths (polígonos rectos en caja unitaria;
un anillo necesita arco real y una sola forma no puede tener dos subtrayectos con relleno
distinto) — se resuelve en `Dot::draw` (`src/primitives.cpp`) como DOS `g.dot()` reales
superpuestos (anillo `setFilled(false)` + punto central al 30% del radio `setFilled(true)`),
igual que `circle` ya se resolvía como arco real y no polígono. Proporción de la digitalización
de Fig. 1 (anillo ~23px, punto ~6px de diámetro). Cero cambios de backend — reusa `Display::dot`/
`setFilled` en los tres. `make` limpio (sin warnings nuevos).

**`fig1.mg` entró al corpus golden** (`test/run.sh`, 19→20 ejemplos, `ok=63`): es el único que
ejercita `legend` y `circle-dot`. Ajuste de nombre en el `EXAMPLES=` del harness; sin cambios al
motor. Los ajustes finos de posición de los `label` de los ejes se dejaron como están —
Alejandro los revisó y decidió no perseguirlos ("es complicarse demasiado").

### Cerrado en la sesión del 2026-07-18 (álgebra §9 madura + fig16-9 Franck-Condon)

**Motor/parser** (todo verificado con golden; único churn: fig4-1, raster idéntico px a px):
- **`concat` variádico y SIN auto-reversión** (semántica de la spec §9; la heurística de
  extremos más cercanos elegía mal con piezas cortas — una recta de media unidad + un medio
  ciclo de coseno se soldaban por el extremo equivocado, 0.25 vs 1.25 de distancia).
  **`reverse()`** nuevo (inline en `splines.h`) es la forma explícita de orientar.
  `curvas3.mg` migró a `concat(reverse(flip_x(&H)), &H)`.
- **`sine` como expresión de path §9** (`PathSine`; generación extraída a `sineBezierPath`,
  parseo compartido `parseSineArgs`). Con `phase=90/270` cada llamada es un medio ciclo de
  coseno entre extremos con pendiente cero → funciones de onda con envolvente por tramo se
  arman con `concat` de piezas de distinta `amplitude`, C1 gratis (uniones en extremos).
  *(El `phase` por cuartos de ciclo YA estaba implementado —commit `2e1ba32`— aunque
  `plan_sine.md` y el header de `sines.mg` decían lo contrario; actualizados.)*
- **`smooth { }` §9.2 implementado** (`path_to_bezier` ya existía): extiende extremos por
  REFLEXIÓN (duplicarlos da distancia 0 → NaN en `get_bezier_tangents`, que no tiene las
  guardas del spline).

**`examples/fig16-9.mg`** (Franck-Condon, dos Morse + funciones de onda vibracionales
rellenas) en el corpus golden (16→17 ejemplos, `ok=51`). Único que ejercita sine-como-path,
concat variádico, `reverse` y bezier con `fill`+`outlinefill`. Lecciones del port:
- Las ψ **no son senoides**: tocan la base con pendiente cero y sus extremos caen en las
  uniones. La pieza es el medio ciclo de coseno (`sine(phase=90/270)`), no `sine` pelada.
- **Semántica V1 descubierta midiendo el render** (el EPS "V1" pasó por Illustrator y no es
  legible): `BZ` = controles bezier CRUDOS (el código de `Parser.cpp` manda; ambos modelos
  ajustan igual, rms ~1.2 px); `SCPT`/`SCST` COMPONEN (multiplicativo hasta `IDPT`/`IDST` —
  lo prueba que pw6 cierra en la base); `PWST tx ty sx sy` = trasladar+escalar en unidades
  de ventana; placement de struct lleva el factor `docwmin=1.3` en ambos ejes.
- Colocaciones convertidas a UNA ventana en cm (los 2 `WW` de V1 eran solo mecanismo de
  colocación); niveles verificados a ±1 px contra el oráculo; rects de las curvas por
  mínimos cuadrados (rms 1.3 px). La figura publicada trae la rama izquierda inferior
  **extendida a mano** (edición Illustrator) → se replica con una polyline por la tangente.
- El punto 32 de la curva V1 sobra del agrupamiento 1+3k y se descarta (igual que V1);
  texto rotado: `{ translate x y  rotate 90  text(...) { 0 0 } }` (el ancla se da en el
  marco YA transformado — `rotate` solo + ancla original la manda fuera del lienzo).

Siguiente concreto — el traductor **`mg1to2.py`** (`plan_mg1to2.md`, actualizado 2026-07-11 con
los mapeos correctos: GNPATH+DOT→for/dot, SCST, LNST gap, aspecto de ventana) es el gran
pendiente para migrar el material V1. Otros: `spline`/`smooth` §9 (motor `splines.cpp` listo,
bajo costo); Math P1/P2 de `plan_lmmath.md` (símbolos `map_symbol`→LM Math; latino math→itálica
LM Math en vez de Times-Italic); `marker_start/mid/end` en polygon/bezier; ventanas anidadas §16.

**Hueco de cobertura CERRADO** (follow-up #3 del code-review, 2026-07-16): el remapeo de posición
de `text()` en un `plot` **log** —la razón única de los 2 accesores que ganó el motor en la Fase 4—
ya lo ejercita **fig6-4**: sus dos rótulos de isótopo (`Po²⁹²`, `U²³⁸`) pasaron de coords de ventana
a **coords de datos DENTRO del plot**. Lo propuso Alejandro al notar que esos `text()` "se ponen por
fuera". El port **verificó el mapper de paso**: las anclas nuevas cayeron a **0.002 pt y 0.000 pt**
en `y` (el eje log) de las que el autor había fijado a mano — o sea, el remapeo puntual reproduce la
posición exacta. Los 0.026 pt de `x` son el redondeo de la inversión a 3 decimales. El `λ⁻¹(s)`
sigue fuera, y bien: es el **nombre del eje** (mobiliario de página, horizontal-arriba), no una
anotación de datos.

### Cerrado en la sesión del 2026-07-18 (`exp`/`ln` + `franck_condon.mg` paramétrico)

**`exp`/`ln` (§5.2)** entran por la vía que la spec tenía reservada —"solo cuando el
corpus lo exija"— con la figura que las exige (`c61a67e`). **Un potencial de Morse no es
escribible sin ellas**: por eso la curva de `fig16-9` está digitalizada, no por
preferencia. `ln` de argumento no positivo es `evalError` FATAL.

**`examples/franck_condon.mg`** (corpus golden, 17→18 ejemplos, `ok=54`) — diagrama de
Franck-Condon donde **nada está medido**, contraparte de `fig16-9.mg`, que se queda como
port fiel de la figura publicada. Se dan `a`, `re`, `we`, `xe` de cada estado electrónico
más `Te`, y salen en forma cerrada la curva `D(1-exp(-a(r-re)))²`, los niveles
`we(v+½)-we·xe(v+½)²`, los retornos `re - ln(1∓sqrt(E/D))/a` y `vmax = 1/(2·xe)-½`.
Único que ejercita `exp`/`ln` y la construcción de path inline en una invocación de
struct. Lo durable:

- **`D` NO es parámetro libre**: la relación de Morse `D = we/(4·xe)` lo fija. Darlo por
  separado mete niveles sobre la disociación y el retorno externo deja de existir. Lo
  cazó el `evalError` de `ln` — un error de **física** reportado como error de
  compilación. Es el argumento más fuerte a favor de que `evalError` sea fatal.
- **La onda son v+1 lóbulos ψ que CRUZAN la línea de nivel**, cada uno un medio ciclo
  entre extremos consecutivos (pendiente cero en la unión → empalme liso). ⚠️ **La
  construcción de `franck_condon.mg` cambió el 2026-07-19** de jorobas |ψ|² (una `sine`
  pelada, apoyada sobre la línea) a ψ con signo + envolvente WKB, armada con `path +=` (ver
  la sesión de 2026-07-19 abajo). El resto de esta nota es sobre fig16-9, que **no** cambió.
- **fig16-9 — ψ verdadera por lista explícita:** piezas `sine(half_cycles=1, phase=270/90)`
  con **amplitudes alternas** — las dos exteriores a la mitad (`sube10`/`baja10`), las
  interiores completas (`sube20`/`baja20`) —, **v+2 piezas → v+1 lóbulos**. Arranca y acaba
  en 0 con pendiente cero (empalma liso con las colas) y cruza el eje. El desnivel de
  paridad no aparece porque el autor elige `sube`/`baja` de arranque según la paridad. La
  cuenta v+2 vale para ESTA construcción (extremo-a-extremo); la de un solo `sine(phase=270)`
  necesitaba 2v+2 y salía chueca en v impar — por eso se abandonó (ver 2026-07-19).
- 💡 **La invocación de struct acepta una EXPRESIÓN DE PATH INLINE** —
  `Nivel(concat(&plana, sine(half_cycles=v+2, …), &plana))`— así que un `for` construye la
  onda con su propia `v`. Es la vía para no declarar N paths casi iguales, y **no requiere
  tocar el lenguaje**: 240 líneas → 150, dos lazos de 12. (Las **listas no admiten paths**
  §5.1, y **no hay funciones escalares definibles**, así que una fórmula repetida sí se
  reescribe. Documentado en §5.2.)
- La vertical de Franck-Condon aterriza en v'=6 del excitado (7.777 eV, entre 7.749 y
  7.934) **sin que nadie la coloque ahí**, y las alturas de las ondas salen del
  espaciamiento al siguiente nivel → se achatan solas hacia la disociación (el efecto que
  V1 había puesto a mano).

**Familia de reducciones path→número completada** (`fe7115d`, `f2edb71`, decisión 7 de
`plan_struct_params.md`): `path_x_min_at_y`/`path_x_max_at_y(&p, y [, expand])`. Van
**dos** expresiones porque una expresión de MG devuelve **un** número; `expand` ensancha
por **fracción del tramo**, no cantidad absoluta (permite alojar colas sin conocer de
antemano el ancho, que es lo que se estaría calculando). ⚠️ **Sin uso en el corpus** —
commit aparte a propósito, para que revertirlo sea trivial si en unos meses sigue así.

**La medición que las dejó sin caso** (detalle y tablas en `plan_struct_params.md`):
- El **sesgo del polígono de control** frente a la bezier real es ≤0.72 pt (típico
  0.1–0.5), por debajo del ruido de la digitalización → **no hace falta teselar**,
  resolviendo la advertencia que el plan dejaba abierta.
- Pero **los rects publicados de fig16-9 no son los puntos de retorno**: los exceden
  hasta 17 pt, con la razón de ensanche derivando 2.02→2.85 y el descentrado creciendo
  monótono (−2.8→−7.8 pt). Varios empiezan a la **izquierda de donde arranca la curva
  digitalizada**, o sea sobre la pared extendida a mano, que no es dato. Esa firma —error
  suave y creciente— es la de un dibujo **a ojo**. Derivarlos sería **rediseñar** la
  figura, no refactorizarla; por eso fig16-9 se queda como está y la versión con retornos
  exactos es la paramétrica.
- **Para una curva con fórmula, la forma cerrada gana**: más exacta y más barata que
  intersecar la curva ya dibujada. El lugar de estas funciones es una curva **empírica**.

**Higiene del cambio suelto de Alejandro** (`fe7115d`): `getXBoundsAtY` →
`path_x_bounds_at_y` (snake_case como el resto de `splines.h`), contrato del retorno al
header, y **vuelta a C++14** — el bump a C++17 lo pedían solo un `[[nodiscard]]` y un
binding estructurado, ambos evitables, y el `[[nodiscard]]` estaba en la **definición**,
donde ningún llamador lo ve (verificado compilando uno de prueba).

⚠️ **`git status` no basta para saber si el árbol está limpio.** Un archivo reescrito con
el mismo tamaño y el mtime restaurado se salta la comparación de contenido por el
stat-cache: en esta sesión `examples/fig16-9.mg` traía 12 líneas de más (una curva de
depuración) que `status` no reportaba y `git diff HEAD` sí.

### Cerrado en la sesión del 2026-07-18 (structs parametrizadas por path + `fit` de invocación; `plan_struct_params.md`)

**Hueco 3 primero, en commit aparte** (`00feb03`): `structBox` recibía el ámbito del
LLAMADOR en los tres sitios que lo invocan (`InvokeStmt`, `FitStmt`, `buildStructure`), así
que un `world_window` del cuerpo que usara un parámetro (`world_window 0 w -2 2`) fallaba
con `variable no definida: w`. Los tres pasan ahora el ámbito LOCAL, con los parámetros ya
ligados. Verificado sin mover bytes (`ok=51`): ningún `world_window` del corpus llevaba
identificadores.

**Parámetro de tipo path** (`struct Nivel(&onda, w = path_width(&onda))`, commit `1c28197`):
el sigilo `&` en la lista de parámetros marca el tipo (`StructDef::paramIsPath`, paralelo a
`params`). `Scope` gana `pathBindings`: un mapa con `PathBinding{expr, scope}` — el `scope`
es el ámbito del LLAMADOR, no el de la struct que declara el parámetro, así que un path
pasado como argumento resuelve sus propias referencias (p. ej. un `sine(amplitude=a)` con
`a` local del llamador) donde corresponde, no en el ámbito del cuerpo que lo recibe.
`PathRef::evalPath` consulta `pathBindings` ANTES que `g_paths`: un parámetro path
**ensombrece** un path global homónimo, deliberado. Un solo tipo `Arg{ExprPtr e; PathExprPtr
p;}` (nunca ambos) mantiene la lista de argumentos en el mismo índice que
`params`/`paramIsPath` — con listas paralelas separadas, `Nivel(&pw0, 3)` perdería la
correspondencia posicional. `bindStructParams` (compartida por `InvokeStmt`/`FitStmt`) liga
en DOS pasadas: todos los parámetros path antes que cualquier default, para que
`w = path_width(&onda)` encuentre `onda` ligado sin depender del orden de declaración.

**`fit(Struct(args), stretch=…) { rect }`**: `fit` acepta la misma invocación paramétrica
que la llamada directa (desambiguación por `T_LPAREN` tras el nombre, sin tocar la rama de
`fit(&path)` de §9). `at=`/`rotate=`/`scale=` dentro de esa invocación son **error**, no se
ignoran: competirían con la matriz del propio `fit`.

**`path_width(&p)`** (reducción path→número, extensión en x del bbox; `path_bbox()`
factorizado de la rama `fit(&path)` existente): puente Expr↔PathExpr en `parseAtom` (antes
de armar el `CallExpr` genérico), declarado junto a `parseUnary` y definido junto a
`parsePathExpr` — evita reordenar el archivo, el punto de enganche vive muy por encima de
donde vive `PathExpr`. Nombre **provisional**: primer miembro construido de una familia
reservada (`path_height`, `path_x_bounds` — ver `getXBoundsAtY` en `splines.cpp`, el cambio
suelto de Alejandro que motivó la familia); hereda su advertencia (exacto sobre paths
monótonos en x, como las ondas de fig16-9; sobre una bezier genuinamente curva opera sobre
el polígono de control, no la curva).

**`examples/fig16-9.mg`** (commit `1311eda`): las 7 structs casi idénticas `Nivel0..Nivel6`
colapsan a una — `struct Nivel(&onda, w = path_width(&onda))` —, y los 13 `fit` pasan a
`fit(NivelN(&pwK), stretch=true)` con los mismos rectángulos. Refactor puro, golden
byte-idéntico (`ok=51`) en cada paso, incluida la reescritura del ejemplo.

Errores verificados a mano (sin corpus, cero cobertura del golden): path donde va número,
número donde va path, `&nombre` no definido, argumento path faltante (aridad), y
`at=`/`rotate=`/`scale=` dentro de `fit(Struct(...))` — los cinco con mensaje claro y
`exit 1`. Vida del `Scope*` de `PathBinding`: segura por construcción — apunta siempre a un
ámbito ANCESTRO en la misma cadena de llamadas síncrona (`exec()` anidado, sin nada
diferido ni asíncrono), verificado también con reenvío de dos niveles (`Outer(&onda)` que
hace `fit(Inner(&onda), ...)` en su cuerpo).

Pendiente (decisión 8, nadie lo pide todavía): `place`/`repeat` tienen el mismo hueco 1 (no
aceptan invocación paramétrica) pero se dejan sin construir.

### Cerrado en la sesión del 2026-07-19 (`path +=` acumulación + envolvente WKB en franck_condon)

**`path w += pieza` (§9)** — construir una curva cuyo nº de piezas depende de una variable
(un `for`), que `concat` (variádico pero de aridad fija en el fuente) no cubre. Motivado por
la figura de Franck-Condon de Wikipedia: ψ **con signo** (cruza la línea de nivel) y con
**envolvente WKB** (amplitud por lóbulo). Huella mínima: token `T_PLUSASSIGN` (`+=`, solo en
la rama `path`), y en `parserv3.cpp` `FrozenPath` (path ya evaluado a puntos) + `PathAppendStmt`.
Cero cambios en los tres backends.
- **`+=` evalúa YA** (exec-time), a diferencia de `path w = <expr>` que es **diferido**
  (guarda el árbol, se evalúa al dibujar). Por eso `+=` puede leer variables del lazo: lee el
  path actual, concatena en el ámbito vigente y **congela**. Verificado byte-idéntico a un
  `concat` explícito equivalente.
- 🐞 **Bug latente arreglado de paso:** `PathDeclStmt::exec` hacía `std::move(expr)` → un
  `path w = &plana` **dentro de un `for`** se anulaba en la 2ª vuelta. Nunca disparó porque
  ningún path se declaraba en un lazo. Ahora g_paths guarda un `PathAlias` **no-propietario**
  al árbol que posee el Stmt (el AST sobrevive a exec/draw) → la declaración es re-ejecutable,
  necesario para re-sembrar el acumulador cada vuelta.
- **No hay aliasing draw-time:** las primitivas evalúan su path en exec-time y lo **congelan**
  en el `GraphicsItem` (`PrimStmt::exec`, `parserv3.cpp:1413`), así que reasignar `w` en la
  siguiente vuelta no afecta a las ondas ya emitidas. Esto es lo que hace seguro el patrón.

**`examples/franck_condon.mg` — ondas ψ con envolvente WKB, y UN solo lazo para los dos pozos:**
- La envolvente sale en forma cerrada de lo que el archivo ya tenía: amplitud del lóbulo ∝
  `(E−V(r))^(−¼)` (WKB), evaluada en la posición de cada pico. **La masa y ħ se cancelan** al
  normalizar al rect del `fit`, así que —a diferencia de la profundidad de penetración— **no**
  pide ningún parámetro nuevo. Grande cerca de los retornos, **máxima en el externo** (pared
  tendida): asimetría físicamente correcta, como Wikipedia y `pw6` de fig16-9 (que la aproxima
  a ojo, simétrica).
- **Cada lóbulo es un medio ciclo entre extremos consecutivos** (pico en el JOIN, pendiente
  cero → empalme liso). El `for k` acumula con `+=`; amplitud de la pieza = |swing|/2, phase
  270/90 según dirección. Todas las 14 ondas vuelven a nivel (verificado: primer y = último y).
- **Los dos pozos colapsan a un lazo** con los parámetros en **listas §5.1** indexadas por
  `pozo` (`aa=[a1,a2]`, `TT=[0,Te]`, `lab0=["$v''=0$","$v'=0$"]`…) — así la construcción WKB
  aparece UNA vez, no duplicada. Ejercita listas-con-variable + `+=` juntas. (Verificado que
  un literal de lista acepta variables: `TT=[0, Te]`.)
- Este ejemplo pasó de |ψ|² (jorobas apoyadas) a ψ con signo: es la forma que **explica** por
  qué ciertos traslapes de Franck-Condon se cancelan (el argumento es `|⟨ψ'|ψ''⟩|²`, con signo).
  El caption original (confirmado por Alejandro: la figura fue **eliminada del libro**) no
  menciona funciones de onda → las ondas son ilustración, pero valía hacerlas fieles.
- La vertical de Franck-Condon aterriza en v'≈6 del excitado **como resultado**, no colocada
  (sale del desplazamiento `re1=1.15` vs `re2=1.48`); los números de nivel la hacen legible.

**Penetración asimétrica en la región prohibida (efecto túnel), añadida después:** ψ no se
anula en el retorno, decae hacia afuera, y **más en la pared tendida que en la empinada**.
- ⚠️ **La fórmula "sencilla" tiene trampa:** la longitud de penetración NO es `1/√(V−E)` (que
  **diverge** en el retorno, donde `V−E=0`, porque ahí WKB se rompe y manda Airy). Es la
  **escala de Airy** `d ∝ |V'(retorno)|^(−⅓)` — raíz **cúbica** de la pendiente.
- **El cociente entre paredes sale sin masa ni ħ:** con `|V'(r±)| = 2a√(DE)(1∓s)`, `s=√(E/D)`,
  el factor común se cancela → `d_out/d_in = ((1+s)/(1−s))^⅓`. Solo `s`. ≈1 en v bajo, →2 en
  v=6 (verificado: colas 5.1↔5.9 pt en v=0, 4.2↔8.3 pt en v=6, monótono). La profundidad
  ABSOLUTA sí llevaría m/ħ (por eso se fija una escala visual, media geométrica 0.5); la
  ASIMETRÍA no. Es más fiel que Wikipedia, que la dibuja simétrica y a ojo.
- **Implementación sin motor nuevo:** las colas planas pasaron de `&plana` (ancho fijo 0.5) a
  `sine(half_cycles=1, phase=0, amplitude=0) { 0 0  (t) 0 }` — una pieza **plana de ancho
  paramétrico** (amplitude=0 → línea recta). Con anchos `tL≠tR` y el rect del `fit` extendido
  asimétricamente (`rm−gL … rp+gR`, `g=t·sx`, `sx=(rp−rm)/(v+2)`), la oscilación sigue cayendo
  exacta en `[rm,rp]` y cada cola ocupa su voladizo. El fit afín preserva las proporciones.

**`examples/fig16-9.mg` RETIRADO** en el mismo commit (`5fc995a`): la figura fue **eliminada
del libro**, así que el port fiel dejó de tener original al que ser fiel. Sale de `test/run.sh`
y del corpus (18→**17** ejemplos, `ok=54`→**`ok=51`**); el puntero de `sines.mg` se reapuntó.
Las notas de sesiones anteriores que lo describen en el corpus siguen siendo válidas como
historia; su cobertura **no se perdió** (verificado por grep sobre el corpus): sine-como-path
→ `franck_condon`/`sines`, `concat` → `franck_condon`/`curvas3`, `reverse` → `curvas3`/`fig2-5`,
structs parametrizadas por path (`&`, `path_width`) → `franck_condon`.

`ok=51`. `especificacion_mg.md` §9 documenta `path +=`.

### Cerrado en la sesión del 2026-07-20 (`spline` retirada, `smooth` maduro, Fig. 4.5)

**`spline` y las splines cónicas RETIRADAS (§9.1).** `spline` era la misma curva que
`smooth` con otro nombre —Catmull-Rom *pasa por* sus puntos de control, así que la
distinción que la spec afirmaba no existía en la geometría— pero descartando los extremos
en vez de recuperarlos por reflexión. Las cónicas no se pierden nada: la cuadrática es
subconjunto **exacto** de la cúbica por elevación de grado, los tres backends hablan cúbica
nativa y los círculos exactos ya los da `arc`/`ellipse`. Dato de archivo: **`$S 1` nunca se
implementó** (el `switch` de `Parser.cpp` solo atiende `n==0` y `n>1`), o sea que las cónicas
murieron con el paso a EPS de 1991. El parser V3 **nunca** aceptó `spline`, así que la
retirada fue puramente documental. Del modo `nodes=n` sobrevive la idea de un `sample(&p,n)`
del álgebra §9 (PENDIENTES): muestrear produce **datos**, no tinta.

**Tres defectos del motor en `splines.cpp`**, dormidos porque nada del corpus usaba `smooth`:
- **Parametrización:** `alpha=0.5` se aplicaba a la distancia **al cuadrado** → exponente 1
  sobre la distancia = **cordal**, no centrípeta como decían el comentario y la spec. El
  exponente pasa a `alpha*0.5`. Afecta a `get_bezier_tangents`, la única función viva.
- **`conversion_factor` 10 → 6.** No era ajustable: es el límite uniforme de la fórmula no
  uniforme que vive doce líneas más abajo *en el mismo archivo*. Con 10 la curva salía
  aplanada y no coincidía con la que `splines()` daba sobre los mismos puntos.
- **Guardas de puntos repetidos** en `get_bezier_tangents` (las que `get_spline_coefficients`
  siempre tuvo). Sin ellas un nodo duplicado daba `-nan` en el EPS **con código de salida 0**.
  El caso llega solo: los paths V1 de `SP`/`GNBZPATH` **duplican los extremos a propósito**
  (era su convención), así que la primera traducción literal los trae.

**`smooth` gana la forma de PRIMITIVA (§9.2), como `sine`.** Antes solo era expresión de path,
así que dibujar exigía `bezier(smooth { … })` — que filtraba al documento el detalle de que
`smooth` produce puntos de control. `smooth { nodos }`, `smooth(attrs) { … }` y `smooth(&p)`;
la forma de expresión se queda (la necesitan `concat`/`fit`). Trabajo de parser, **cero motor
y cero backends**; salida byte-idéntica al envoltorio. 💡 La diferencia entre las hermanas es
**de quién calcula las tangentes**: en `bezier` el bloque son puntos de CONTROL y el autor las
pone (puede hacer picos, tiradores asimétricos — es estrictamente más expresiva); en `smooth`
son NODOS y el compilador las deriva, garantizando paso por todos y empalme liso.

**`bezier` valida el conteo 3k+1** (`checkBezierControlCount`, parse-time, por subtrayecto).
Un conteo que no cerrara se **descartaba en silencio** (5 o 6 puntos dibujaban lo mismo que 4)
— el mismo hueco que motivó `checkCoordPairs`. 🐞 **Cazó un bug en trabajo ya bendecido:**
`fig1.mg` tenía 32 puntos de control y su último punto (`12.0 0`) nunca se dibujaba. Se quitó;
el golden no se movió un byte, lo que **prueba** que era dato muerto.

**`examples/turning_points.mg`** — contraparte paramétrica de la Fig. 4.5 de *Quantum
Mechanics* (Cambridge, 2025) p. 80. Corpus 17→18, **`ok=54`**. Único que ejercita `smooth`
(cierra el hueco de cobertura de PENDIENTES), 2º con `exp` tras `franck_condon` y 2º
enteramente paramétrico. Se dan asíntotas, mínimo, los tres retornos, las tres energías y el
nº de nodos del estado ligado; salen V(x), longitudes de onda, amplitudes y colas.
- **V(x) en forma cerrada** `V∞−(V∞−Vm)·exp(−|(x−xm)/w|^s)`, con anchos y exponentes
  **despejados de los retornos**, no ajustados: el lado izquierdo tiene dos condiciones
  (V(x₀)=E_b, V(x₁)=E_c) que fijan sus dos parámetros → la curva pasa por los retornos
  rotulados *por construcción*. Reproduce los 14 nodos que se dibujaban a mano con **0.9 pt**.
- **La constante de fase sale de Bohr-Sommerfeld** de ψ_c (cuadratura con un `for`), así que
  las otras dos ondas **no tienen libertad**: misma partícula ⇒ misma constante. Verificado
  que acopla: `nodos` 3→4 lleva ψ_c 3→4 lóbulos y arrastra ψ_a 23→30, ψ_b 13→16.
- 🔎 **Por eso NO es un port fiel:** medido sobre la figura publicada, sus tres ondas **no
  pueden ser la misma partícula**. La fase por lóbulo varía hasta 3× dentro de una onda (cada
  región se dibujó repitiendo un ciclo a escala elegida a ojo) y ninguna constante reproduce
  las tres densidades a la vez: con ψ_c de 4 antinodos la física exige ψ_a≈24 y ψ_b≈13
  lóbulos, contra 13 y 8 dibujados.
- **Colas por la escala de Airy** `d ∝ |V'(retorno)|^(−⅓)` (V' por diferencia centrada). ⚠️ NO
  es 1/√(V−E), que **diverge** justo en el retorno donde WKB se rompe — misma lección que
  `franck_condon`. Solo `path +=` puede graficar una función cuyo nº de puntos es variable:
  un bloque de coordenadas no lleva `for`; las piezas se acumulan RELATIVAS y concat encadena.
- El port fiel intermedio (`fig4-5.mg`) se **borró**: al derivar todo de la física dejó de
  reproducir la figura, y su información (cómo re-medir el PDF vectorial de Cambridge con
  `mutool draw -F trace`, el sistema de coordenadas, los 14 nodos) está transcrita en el
  encabezado del paramétrico.
- 🔎 **El PDF de Cambridge es oráculo VECTORIAL** (`mutool draw -F trace`), mejor que el EPS
  de 1998: público, permanente, verificable por cualquier lector. Y resultó **el mismo
  dibujo**, no uno redibujado: mismos conteos de segmentos (ψ_a=13, ψ_b=9, ψ_c=5) y mismos
  extremos dentro de **0.002 unidades**. Su sistema de coordenadas se deduce de las rectas
  (x=0→245.89 pt, x=1→308.25; y=5.2→77.99, y=4.9→85.67) → anisotropía **2.4359**, que es
  exactamente el aspecto de la ventana (9.5/3.9).
- **Encuadre:** la figura publicada estira los ejes por separado y V3 es isométrico, así que
  letterboxearía. Se reproduce con `scale` anisótropo sobre una ventana ya ensanchada en x.
  **Es seguro para los rótulos:** bajo un transform V3 mueve el **ancla** del texto, no los
  glifos (verificado: el `scalefont` sale idéntico) — dato para la pregunta abierta de §19.
- ⚠️ **Trampa al construir ondas con `path +=`:** la semilla **no puede llevar variables**.
  `path w = <expr>` es **diferido** (guarda el árbol, se evalúa al dibujar), así que un
  `sine(phase=ph, amplitude=amp)` como semilla lee los valores que el lazo ya pisó. Un literal
  (`path w = { 0 0 }`) es seguro, y `+=` sí evalúa YA. `franck_condon.mg` lo esquiva sin
  decirlo porque siembra con constantes.
- **Semántica V1 recuperada midiendo** (antes de borrar el material): `PWST x0 y0 x1 y1` es
  `fit` a un rectángulo (`StructureRectangle`), y con las coordenadas **invertidas espeja** la
  struct; `MKST` solo selecciona. `SEN1`/`COS1`/`SEN45UP` se reconstruyeron de la geometría del
  render (`seno.mg` nunca estuvo en el árbol): SEN1 = medio arco en 1 segmento bezier,
  COS1 = ciclo completo en 2 → 5·1 + 4·2 = **13**, los que mide el oráculo.

**Diagnósticos del parser — tres arreglos, dos de ellos silencios.** Los mensajes decían qué
se ESPERABA y nunca qué se ENCONTRÓ (el lexer sí lo hacía: «carácter inesperado '@'»).
- `describeTok()` + `parseError` → «se esperaba 'to' en el for, **pero se encontró 'too'**».
- 🐞 Eso no bastaba para el caso que duele —`polylnie { … }`—, porque la palabra ya se
  consumió y el error señalaba al `{`. Raíz: un identificador desconocido cae al *catch-all*
  de sentencia de estado y solo revienta al parsear su supuesto argumento. Como **ninguna
  sentencia de estado toma un bloque**, un `{` ahí prueba que el identificador no era un
  comando → «'polylnie' no es un comando conocido (¿primitiva mal escrita?)», señalando a la
  posición del NOMBRE. Va en la rama de aridad, no antes: `outlinefill { … }` (0 args +
  bloque) sí es legítimo.
- 🐞 **`colour 0.5` compilaba, no hacía nada y no avisaba.** `emitStyleAttr` YA devolvía
  `bool` diciendo si reconoció el nombre y `StateStmt::exec` **descartaba el retorno**. Ahora
  es `evalError`. Verificadas una por una las diez sentencias reales (color, fill, line_width,
  font_size, font, align, valign, dash, hatch, outlinefill).
- Queda flojo `circl(2) { … }`: se parsea como invocación de struct válida y falla en el
  bloque. No se tocó porque invocación+bloque es legítimo en otros contextos.

💡 **Patrón de la sesión (tres hallazgos, una misma lente):** *el compilador descarta algo en
silencio y produce una figura plausible*. Los tres se cazaron preguntando «¿qué se está
tirando sin avisar?» — coordenadas sobrantes de `bezier`, el punto muerto de `fig1`, el
retorno de `emitStyleAttr`. Vale repetir la búsqueda: **valores de retorno ignorados y ramas
que hacen `return` sin mensaje** son el filón.

⚠️ **El golden en disco se queda RANCIO entre sesiones** (no está en git): traía
`fig6-4v3-clean`, nombre retirado el 2026-07-15, y le faltaba `franck_condon`. `check` daba
`fail=6` **antes** de tocar nada. Un `check` con fallos puede ser vejez, no regresión — se
distingue con `git stash` + recompilar. Y para verificar un cambio sin depender de él:
comparar las 54 salidas contra las del binario anterior, ignorando la línea `%%Title` (lleva
la ruta de salida).

### Cerrado en la sesión del 2026-07-21 (`rule` §13.8 + leyenda automática + puente pandas→MG)

**`rule` (§13.8) IMPLEMENTADO**, con la figura que llevaba un año esperándolo: `figure_02` del
artículo de detección de ceniza (GOES-16/ABI), cinco paneles de histogramas con umbrales. Era
el **punto 2 de las condiciones para el 1.0**; queda solo `table` (§13.10, sin diseñar).
Trabajo de **parser puro** (`RuleStmt`, entre `LegendStmt` y `PlotStmt`): cero elementos
gráficos nuevos, cero cambios en los tres backends. La geometría llega ya mapeada desde
`PlotStmt` → **log gratis**, el mismo reuso que le salió a `base=`.
- **Leyenda AUTOMÁTICA desbloqueada** (§13.9 fuente 1): los `rule` con `label_at="legend"` se
  autocoleccionan y su muestra **es su propia línea**, así que no puede divergir de lo que
  señala. `legend(at=…)` **sin bloque** ahora es válido = "aquí va, las entradas las ponen los
  rule". Anclajes `center-left`/`center-right` añadidos (3 de los 5 paneles los usan).
- Diferidos a propósito: `marker=`, el **borrado de colisiones** malla↔notable (el premio que
  §13.8 promete; `figure_02` no lo ejercita porque manda sus nombres a la leyenda) y los dos
  rótulos a la vez.
- ⚠️ **La figura es LOCAL** (`local/`, con entrada propia en `.gitignore`): datos de artículo
  sin publicar. **No** entra al corpus golden. Es excepción por confidencialidad, distinta de
  la política de "lo no trackeado se borra", que es sobre residuo de V1.

**🐞 Bug del motor destapado, de la familia `FN_NOFACE`, y ROMPÍA LA PARIDAD DE BACKENDS.**
"Heredar la cara ambiente" estaba implementado en `Text::draw` como **no tocar el
dispositivo**, lo cual solo equivale a "la ambiente" mientras nadie la haya cambiado — y dentro
de una línea sí la cambian. Dos síntomas, **una raíz**:
- la prosa tras un `$…$` salía **en la fuente del math**;
- la prosa tras un **sub/superíndice** salía al **tamaño del índice** — porque
  `setRelFontSize` *invalida* la cara para forzar el refresco, así que saltarse `setFontFace`
  **también se salta el refresco de TAMAÑO**. Perseguirlos por separado habría sido perder el
  tiempo dos veces.
- **Fix:** `TextLine::draw` guarda la ambiente antes de dibujar (`Display::setInheritedFace`) y
  `Text::draw` resuelve contra ella; sin cara fijada en el documento, cae a la default — el
  criterio que ya usaban los guards de `EPSDisplay::text`/`PDFDisplay::text`.
- ⚠️ **Lo instructivo:** solo el **PDF** heredaba mal (EPS re-emite `setfont` desde `dspstate`).
  `franck_condon.pdf` traía sus rótulos `"distancia internuclear  $r$"` y `"energía  $E$"` en
  **Times-Italic**, y en EPS/SVG en Times-Roman — divergencia vieja que el golden por bytes
  había **bendecido** y que la **Capa 3 no ve**: sus invariantes cuentan operaciones de texto,
  no fuentes. Único golden re-bendecido, verificado a ojo y contra el EPS/SVG. **Se encontró
  portando una figura nueva, no auditando** — el argumento a favor de seguir portando material
  real.

**El puente pandas→MG (`tools/hist2mg.py`), commiteable y genérico.** MG grafica lo que le
escriben (`polybar` recibe bins, no observaciones) y ese corte es deliberado, pero entre un CSV
de 54 205 filas y un `.mg` hay una reducción que alguien tiene que hacer. El script la hace y
solo la hace: pandas → `np.histogram(bins=N)` (idéntico a `sns.histplot`) + estadísticas → un
`.mg` **incluible** (§15). De 54 mil filas salen 30 barras; los datos crudos no entran a MG.
- **Verificador que salió gratis:** las estadísticas de los 5 paneles cuadran **al último
  decimal** con las tablas impresas en el PDF publicado (`-0.876 / 1.759 / -12.080 / 7.111`…).
  Se validó el camino de datos **antes** de dibujar una sola barra.
- Dos restricciones arbitrarias del parser cayeron de paso, ambas genuinas: `polyline(&p)`
  **no admitía atributos** tras la expresión de path (obligaba a envolver en bloque solo para
  dar estilo), y el álgebra §9 **solo se podía dibujar** con polyline/polygon/bezier — cuando
  un path es una secuencia de puntos y `polybar`/`circle`/`rectangle` también consumen puntos.
- 💡 **Reflejo que valió la pena:** al ver que `color="orange"` salía rojo, comparar la tabla
  ENTERA contra CSS en vez de arreglar la entrada. Salieron **dos** divergencias, no una
  (`orange` y `green`), documentadas en el parser como valores históricos de V1 — así que ese
  día se respetaron y la figura usó hex explícito. **Revertido el 2026-07-21** (ver la sesión
  siguiente): que estuviera documentado explicaba el origen, no lo justificaba.

⚠️ **Lección 7 otra vez** (bloques de coordenadas): `{ 12 ytop0-11 }` son **tres** términos, no
dos. Lo cazó `checkCoordPairs` con línea y columna — justo para lo que se construyó.

### Cerrado en la sesión del 2026-07-21 (colores CSS sin excepciones)

**`orange` y `green` pasan a sus valores CSS** (`0xffa500` y `0x008000`). Eran los dos
últimos nombres que conservaban el valor histórico de V1 y **mentían**: `orange` era un
rojo ladrillo y `green` era el verde puro, que en CSS se llama `lime`. Estaba documentado
en el parser — pero *documentar una trampa no la desactiva*: el día anterior el propio
`figure_02` tuvo que rodearla con hex explícito, que es la señal de que el default está mal.
- **El argumento es la 4ª condición para el 1.0** (§22.7): que un usuario nuevo encuentre lo
  que espera. Misma clase que el renombre de §13 —un nombre que significa otra cosa que en
  el resto del mundo— y **mientras la beta dure cuesta un `sed`**.
- **No se pierde nada:** el verde puro sigue disponible como `lime`, su nombre CSS correcto.
  La tabla es ahora CSS **sin excepciones** (verificado con las 148 entradas), que es una
  regla menos que recordar: antes había que saberse cuáles dos no lo eran.
- Churn: 7 ejemplos (goldens re-bendecidos tras revisar los renders). En `fill_styles` —que
  es el **catálogo de colores**— `orange` y `red` eran dos rojos casi idénticos lado a lado,
  en el documento cuyo trabajo es mostrar qué significa cada nombre.

🐞 **Y destapó un bug de FIDELIDAD del traductor.** `mg1to2.py` pasaba los nombres de color
tal cual, así que un `LCOLOR green` de V1 (verde puro) habría salido verde oscuro en V3: un
cambio de color **en silencio**, justo lo que un traductor no puede hacer. Fix:
`V1_COLOR_RENAME` (`green`→`lime`, `orange`→`#cc3232`, el ladrillo que no tiene nombre CSS).
- **Verificado sin re-bendecir:** los 14 goldens del traductor se capturaron con la tabla
  VIEJA y siguen pasando byte a byte — que es la prueba de que el remapeo restituye la
  apariencia V1 exactamente.
- 💡 **El reflejo otra vez:** comparar las **dos tablas enteras** (V1 tiene 11 colores) en vez
  de parchear los dos que ya conocía. Confirmó que son los únicos que cambian de significado
  y que ninguno de V1 desapareció. `src/Parser.cpp` (front-end V1, fuera del build) conserva
  sus valores a propósito: documenta lo que V1 significaba.

**Aparte, dos ajustes de Alejandro:** `dot(2.5)`→`dot(2)` en `fig4-4` (se veían gordos) y las
ondas de `franck_condon` en color. ⚠️ Al revisarlo salió que **`dot(n)` es el RADIO en pt**
(la spec §4.6 lo dice, el código lo hace, ningún commit lo cambió — `9ba0d63` fue solo el
renombre `dot(marker=)`→`marker(shape=)`). O sea `dot(2.5)` son **5 pt de diámetro**. No hay
desfase sistemático en el corpus; estaban puestos generosos. Mismo aviso para
`marker(size=8)` de `markers-demo`: 16 pt de ancho.

### Cerrado en la sesión del 2026-07-21 (`table` §13.10 — el punto 2 completo)

**`table` implementado**, con los cinco recuadros Mean/SD/Min/Max de `figure_02`. Era lo
último que bloqueaba la **condición 2** de las cinco para el 1.0, que queda **completa**
(`rule`, `legend` automática y `table`, los tres trabajo de **parser puro** — cero motor,
cero backends).

Dos decisiones de diseño que valen más que el código:
- **NO es hija exclusiva de `plot`, a diferencia de `rule`.** `rule` no puede existir fuera
  porque su significado *es* un valor en unidades de datos; una tabla no depende del mapeo,
  ni del rango, ni de los ejes — solo necesita **un rectángulo**. Restringirla habría sido
  copiar la forma de `legend` sin su justificación. `at=` queda sobrecargado (como `hatch` o
  `grid=`): esquina nombrada = ancla a la caja del plot; `(x,y)` = coords de mundo. Son dos
  ramas que resuelven el mismo rectángulo; el resto del código es común.
- **Sí lleva marco, que `legend` no pudo tener.** La leyenda se quedó sin él porque el ancho
  de una entrada es incognoscible en parse-time (su muestra es un bloque arbitrario). Una
  tabla **declara** `col_widths=` en pt, así que su caja mide `sum(anchos) × filas·alto` y
  bordes/fondos/centrado son aritmética conocida. 💡 **Lo que parecía la restricción —tener
  que dar los anchos— es justo lo que compra el marco.**
- `row(...)` y no `labels=[…], values=[…]`: dos listas paralelas se desincronizan en cuanto
  la tabla crece (es la razón de que la invocación de structs use un solo `Arg`, §8.x).
- Números: se reusa `decimals=` de `axis`; `str(x,n)` sigue disponible por celda. Sin
  `format=` propio. Y **la tabla no calcula nada** — la pregunta de alcance que §13.10 dejaba
  abierta ya estaba contestada por la frontera de `tools/hist2mg.py`: MG recibe los números.

🐞 **Fuga de cara, tercera variante de la familia `FN_NOFACE`.** `label_font="bold"` se
fugaba a las celdas de valor de la misma fila: `parse_text` hornea la cara en el `Text` y
`Text::draw` la deja puesta en el dispositivo, así que la celda siguiente —con `FN_NOFACE` =
heredar la ambiente— heredaba la negrita. Se acota con `GS_PUSHSTATE`/`GS_POPSTATE` alrededor
de la celda de rótulo (`popDrawState` restaura el `dspstate` entero, cara incluida).

🐞 **Doble redondeo en el puente de datos, cazado comparando con la fuente.** El panel d
mostraba `0.010` en la figura publicada y `0.009` en la nuestra. La media real es
`0.00951836`; `hist2mg.py` la guardaba con **4** decimales (`0.0095`) y la tabla la redondeaba
otra vez a 3 → `0.009`, cuando redondear UNA sola vez da `0.010`. **Un archivo intermedio no
puede redondear a la precisión de presentación**: su default sube a 6 decimales, que es
precisión de TRANSPORTE. Verificados después los **20 números** de los cinco paneles contra
los impresos en el PDF publicado: coinciden todos.

⚠️ **Trampa de edición por lote (me pasó a mí):** insertar las 5 tablas buscando cada vez la
*primera* `legend` las apila todas en el primer panel — y el render solo delata la última. Al
insertar N bloques hay que anclar cada uno a **su** sección (aquí, el `polybar` del panel).
Y un `re.sub` cuyo patrón empieza en `\n` no encuentra bloques ADYACENTES: el primero se
come el salto que el segundo necesita.

### Cerrado en la sesión del 2026-07-21 (texto multilínea §14.1 — `TextBlock`)

**`/n` rompe el renglón**, con `TextBlock` (`GI_TEXTBLOCK`) nuevo en el motor: una lista de
renglones ya construidos —cada uno `Text` o `TextLine`, que ya saben su ancho y su
alineación— más el interlineado. **Cero cambios en los tres backends.** `TextStruct` sigue
**reservado** y comentado: un bloque *apila*, una estructura *compone* (fracciones,
sumatorios, radicales, o insertar LaTeX) — otro problema.

💡 **Por qué en el motor y no en el parser** (Alejandro propuso resolverlo en parse-time, y
la observación de fondo era correcta: multilínea es una lista de `TextLine`, no un
`TextStruct`). El obstáculo es concreto: el desplazamiento entre renglones es
`leading · font_size`, y **el tamaño de fuente solo existe en draw-time** —
`MetaGrafica::getFontSize()` está comentado (`structures.h:213`) y `font_size` viaja como
`AT_THEIGHT` en el flujo de items, que el parser no sombrea. Resolverlo en parse-time
obligaría a *adivinar* el tamaño heredado: **el cuarto bug de la familia `FN_NOFACE`**, y del
peor tipo, porque un interlineado mal calculado se ve **plausible** y no salta como un rótulo
en blanco.

Detalles que costaron mirar el código antes de escribirlo:
- **El corte va DENTRO del bucle de `parse_text`**, no partiendo la cadena antes, para que el
  estado tipográfico siga vivo entre renglones: `"/bTítulo/nsigue"` sale toda en negrita.
- **`TextLine::draw` mueve la pluma** (corrimiento de alineación + avance), así que no se
  pueden encadenar renglones con movimientos relativos en x. Se relee el ancla con
  `getPlumePosition()` en cada uno. ⚠️ Y hay una asimetría que hay que conocer:
  `moveto_nopath` **transforma** (coords de mundo) y **`rmoveto` NO** (unidades de
  dispositivo) — que es justo lo que se necesita para bajar `leading·font_size` en pt.
- **`valign` aplica al BLOQUE**, no a cada renglón (`middle` centra el conjunto). Con un solo
  renglón el desplazamiento es cero → comportamiento anterior intacto.
- Un renglón vacío (`"a/n/nb"`) consume interlínea y no dibuja.

🐞 **Y el arreglo destapó su propia recaída, en la primera figura real.** `TextBlock` volvía a
filtrar la cara ENTRE renglones: cada `TextLine` toma como ambiente lo que dejó el anterior, así
que en `"$\Delta T_1$/n(BT 10.3…)"` —el caso corriente: fórmula arriba, unidades abajo— la
segunda línea salía en la fuente del math. Se acota con `pushDrawState`/`popDrawState` por
renglón. **"Heredar la ambiente" tiene que significar la del bloque, no la del vecino de
arriba.** Verificado que NO rompe la conducta contraria: `/b` sí sigue vigente tras el salto,
porque el parser hornea la cara en cada trozo y solo lo heredado (`FN_NOFACE`) se resuelve
contra el bloque. Churn: `texto.eps`/`.pdf` ganan 4 pares `gsave/grestore` y el ráster sale
**idéntico píxel a píxel** (SVG ni se movió).

**Cobertura:** `texto.mg` gana dos rótulos multilínea (único sitio del corpus que ejercita
`TextBlock`; sin ellos el interlineado y el valign de bloque quedan sin red). Único golden
re-bendecido. Verificado antes de tocar nada que **ningún `.mg` usaba `/n` literal**, que era
el riesgo del cambio de significado.

### Cerrado en la sesión del 2026-07-21 (`figure_02` retomada: rótulos a dos renglones)

Con `/n` disponible, los rótulos de eje pasan a **dos renglones** como el original
(`"$\Delta T_1$/n(BT 10.3 - 12.3 $\mu/rm$)"`), y se resuelve el encimado que quedaba.

💡 **La causa del encimado era de ESCALA, no de acomodo**, y conviene recordarla porque se
repetirá: el texto es **físico** (pt) y los paneles son **cantidad de mundo**, así que a 24 cm
cada panel medía 5.3 cm —la mitad de los ~11 cm del original de 18 pulgadas— mientras la
leyenda seguía midiendo lo mismo, y crecía hasta meterse bajo la tabla (que es opaca y la
cortaba). La solución es agrandar el lienzo (33 cm; el original mide 45), no apretar el
cuerpo de letra. **Para una figura más chica, lo que se baja es `font_size`, no
`display_size`.**

Único acomodo que diverge del original: la leyenda del panel b pasa a abajo-derecha, donde
cruza solo la cola delgada del histograma en vez de las barras altas.

### Cerrado en la sesión del 2026-07-21 (retícula por eje + `frame` de plot)

**`xaxis(grid=…)` / `yaxis(grid=…)`** (+ `grid_dash=`), con el `grid=` de `plot` como atajo
para los dos ejes y el eje **ganando** sobre él (`grid=false` en un eje apaga la del plot).
Cierra la última divergencia de `figure_02` con su original: retícula **solo horizontal y
punteada**, que es lo que usa cualquier gráfica de barras.

⚠️ **NO se hizo `grid="y"`, que era la forma obvia, y la razón vale para el resto del
lenguaje:** `grid=` ya está sobrecargado con color, así que la `"y"` se habría leído como
**nombre de color** — aviso «color desconocido» y malla **negra en los dos ejes**.
Silenciosamente casi-plausible. Además, pedirla por eje es donde conceptualmente vive: la
retícula **es la marca del eje barrida por el campo**, y el código literalmente reusa
`axis(ticks="grid")` con el `step` y el `start` de ese eje. *Antes de sobrecargar un
argumento, revisar con qué ya compite.*

**`plot(frame=true)`** (o un color): el rectángulo del `box=`. Existe para **no repetir el
`box=`** — antes había que poner un `rectangle` por panel con los mismos cuatro números, que
se desincroniza en cuanto un panel se mueve. Va después del contenido y antes de los ejes.

De paso, `dash` entra a los atributos de estilo por-eje de `AxisStmt` (estaba en la lista
`{"color","line_width"}`), que es lo que permite la retícula punteada. Verificado que **nadie
en el corpus pasaba `dash=` ni `grid=` a un eje** —donde se ignoraban en silencio—, así que el
cambio es aditivo puro: `ok=57` sin re-bendecir.

### Cerrado en la sesión del 2026-07-21 (`include` fatal; categorías en variables)

**Un `include` que no resuelve ahora ABORTA** (`parseFile`, `parserv3.cpp`). Antes devolvía
`{}` y seguía, así que si el archivo perdido solo aportaba cosas opcionales —colores, structs
no usadas en todas las ramas— la figura se generaba **a medias con código de salida 0**.
Salió al copiar un `.mg` a otro directorio: el `include` es relativo al archivo, falló, y el
documento siguió hasta reventar más tarde por otra causa. Mismo criterio que hace fatal a
`evalError`: un documento incompleto no debe producir salida.

**`figure_02`: las categorías pasan a variables** (`cat_ash`/`cat_prob`/`cat_both`) y las
etiquetas se arman con concatenación (§5.2). Cambiar el vocabulario de la figura es ahora
**una edición**, y comparar las dos versiones cuesta comentar dos renglones — que es lo que
convierte una propuesta de terminología en *evidencia* para discutirla con el autor
principal, el argumento de `calcular_en_vez_de_medir.md` aplicado a la práctica.

📐 **Y midiendo salió quién manda en el tamaño del lienzo.** Con las etiquetas cortas el panel
a queda cómodo a 28 cm, pero **el que fija el mínimo es el panel e**: su etiqueta es la más
larga (`Band 13 < 273.15 Probable ash`) y su histograma el más ancho, así que a 28 no libra ni
arriba-izquierda ni abajo-izquierda. Se queda en 33. **La restricción es de CONTENIDO, no de
acomodo:** el tamaño de la figura lo decide la etiqueta más larga, porque el texto es físico.

### Cerrado en la sesión del 2026-07-21 (`sample`/`point_at`/`angle_at`, familia de muestreo §9)

**Implementada la pieza-palanca que MetaPost sugería** (`point t of p`): leer geometría de un
path en un parámetro `t`. Tres nombres cortos —`sample(&p,n)` (path-valuado), `point_at(&p,t)`
(devuelve `[x,y]`), `angle_at(&p,t)` (número)— con el **flag `curve=`** que resuelve el modelo
α+β decidido antes: el path-valor es NEUTRO (probado: el mismo `&sine` se dibuja recto con
`polyline` y curvo con `bezier`), así que el flag carga la interpretación —`false`=vértices/
lineal, `true`=controles bézier/cúbica— en vez de que el valor lleve un tipo (γ, descartado).

- **Geometría en `splines.cpp`:** `bezier_point` (Bernstein cúbico, los ~6 renglones), y
  `arc_table` que **poliliniza y acumula longitud de arco** (SUB=24 tramos/segmento bézier),
  compartida por `path_point`/`path_sample`/`path_angle`. La **longitud de arco no es
  opcional** (spike previo): hace que `t=0.5` sea el medio geométrico. De una polilínea es
  trivial (sumar segmentos); de una curva, se teselaba igual que para dibujar.
- **Cableado en `parserv3.cpp`:** `point_at`/`angle_at` son `Expr` (puente Expr↔PathExpr como
  `path_width`); `sample` es operación de PathExpr (como `concat`/`reverse`). `curve=` acepta
  nombrado o posicional. **Cero motor nuevo en backends, cero elementos gráficos.**
- **Verificado visualmente** —lo que cierra el hilo de pegaso—: los puntos `curve=true` caen
  SOBRE la curva; los `curve=false` (default), sobre la ENVOLVENTE (más lejos en los picos,
  donde la curva se aparta de sus controles). Golden `ok=60` (aditivo puro).

⏳ **Diferido / pendiente:** (1) las reducciones `path_x_*_at_y` ganarán el mismo `curve=` en
otra tanda —hoy siguen tocando la envolvente—; (2) **SIN cobertura en el corpus**: función de
lenguaje sin figura que la ejercite = puede romperse en silencio, cerrar con un ejemplo;
(3) `point_at` devuelve `[x,y]`, que va en `at=`/`box=` pero aún no en un bloque `{ }`.
`path_width` **conserva** su prefijo (colisión con el atributo `width=`).

### Cerrado en la sesión del 2026-07-21 (el bloque de coordenadas acepta un punto)

**`marker { point_at(...) }` ahora dibuja** — el bloque `{ }` de una primitiva acepta un
**punto `[x,y]`** donde iría un par de escalares, así que `point_at` (que devuelve un punto)
compone en cualquier primitiva sin envolverla en struct. Cierra el hueco que destapó
`path_sample`: **las primitivas no tienen `at=`** (es de structs), y `marker(at=…)` compilaba
sin dibujar nada — un `at=` ignorado en silencio, de la peor clase.

- **Un solo sitio:** `PrimStmt::evalPath` pasó de `for(i+=2)` a una máquina de estados
  escalar-o-punto — un término que evalúa a `Value::LIST` de 2 aporta el par entero; un
  escalar se empareja con el siguiente. Cubre TODAS las primitivas (comparten `evalPath`):
  `marker`/`dot`/`polyline`/`polygon`/`rectangle`/`circle`/`arc`/`ellipse`/`polybar`. Mezcla
  libre: `polyline { 0 0  (p)  5 5 }`; literales: `dot { [3,4] }`.
- ⚠️ **La paridad se movió a EVAL-TIME.** `checkCoordPairs` la validaba en parse-time contando
  términos, pero un punto vale 2 coordenadas siendo 1 término, y **un punto en variable no se
  distingue de un número hasta evaluar**. Flag `allowsPoints` que difiere el chequeo en las
  primitivas; los bloques que NO aceptan puntos (smooth/place/literal de path) conservan el
  estricto con línea:columna. **Único costo:** el error de coordenada impar en una primitiva
  ya no trae línea:columna (sí nombra la primitiva) — se sigue cazando, y el bug del footgun
  de paréntesis (`{ 1/u (u*u-u) }`) también, solo que en eval-time.
- `bezier` NO acepta puntos (controles escalares; el conteo 3k+1 sigue en parse-time).
- `path_sample.mg` gana un `marker` suelto orientado con `rotate=angle_at(...)` **además** de
  la flecha-struct, para mostrar los dos caminos. Golden `ok=63`.

### Cerrado en la sesión del 2026-07-22 (recursión + 5ª compuerta + barrido de silencios)

**`max_depth` (§18) implementado** — la recursión de structs (§8.1) funcionaba pero sin
tope agotaba la pila: `struct r(n) { … r(n+1) }` daba **SIGSEGV (139)**, el único modo de
falla que no pasaba por `evalError`. Default 32. 💡 **La decisión fue DÓNDE poner la
guarda:** hay **cinco** sitios que expanden un cuerpo de struct (`InvokeStmt`, `RepeatStmt`,
`FitStmt`, `buildStructure`, volcado de plot-log) y con la guarda solo en `InvokeStmt` tres
de las cuatro vías de invocación seguían muriendo → helper único `execStructBody`. Cuenta
**anidamiento, no invocaciones** (verificado: 40 colocaciones planas no gastan profundidad).
`max_depth n` es **control de documento** (`isConfig`), no sentencia de estado: no es estado
gráfico. Dato de archivo: `MAXDEEP` sobrevivía en el léxico de V1 (`src/mgpp.l:43`) pero
`parseDef` no tenía caso para ella — se ignoraba, igual que el `$S 1` de las cónicas.

**`examples/fractal_tree.mg`** (corpus 21→22, `ok=63`→**`ok=66`**) — Fig. 4 del artículo de
V0 (*Ciencias* 21, 1991; `docs/11195-10937-0-PB.pdf`), reconstruida del listado impreso en
su Apéndice 1. **Único ejemplo con recursión** (barrido: cero en todo el árbol antes de él).
🔎 **Lo que decidió construirlo:** ese listado **no tiene condición de paro** —V0 no tenía
condicionales— así que el límite de profundidad era **infraestructura de carga**, no una red.
El mapeo V0→V3 es casi 1:1 y revela que **V0 ya tenía structs parametrizadas en 1991**
(`VAR THETA PHI`). ⚠️ Al encuadrar: si `world_window` deja de tener el aspecto de
`display_size`, el meet **encoge el dibujo entero** (2.72 de ancho → 88.2%) — se lee como
«salió chica», no como «se deformó», que es lo que lo hace difícil de diagnosticar.

**5ª COMPUERTA: pruebas negativas (`errfail`, `test/errors/`).** Las otras cuatro miran
salida EXITOSA, así que los **152 caminos de error** del compilador (51 `evalError`, 94
`parseError`, 7 `exit`) no tenían **ninguna** prueba — y su regresión natural es volver al
**silencio**, que no mueve un byte de ningún golden. Cada fixture declara lo que espera en
su propio encabezado (`% EXPECT:` + `% EXPECT_AT:` opcional), va en git y no hay lista que
tocar. Tres aserciones: **`exit == 1` exacto** (no «≠ 0»: un segfault también «falla» — es
la que caza el modo de falla de `max_depth`), el fragmento aparece, y **no se creó archivo
de salida** (la política de que un documento roto no produce salida). Se compara **fragmento
y no mensaje completo a propósito**: los mensajes son prosa que se reescribe, y un golden
por bytes castigaría las mejoras de redacción. Verificada como las otras: con el silencio de
`emitStyleAttr` reintroducido, el golden da `ok=66 fail=0` y las cuatro viejas quedan
**ciegas**.

**Barrido de silencios — cinco cerrados**, todos con cero churn:
- **Aridad de structs** (la destapó la compuerta al sembrarla): `S(1)` sobre `S(a,b)` dejaba
  **`b = 0`** y dibujaba a (1,0) en vez de (1,3) — figura **plausible**, la peor variante.
  Cuatro casos en `bindStructParams`: falta argumento, sobran posicionales, **nombrado
  desconocido** (typo) y duplicado posición+nombre.
- **`scale sx sy`** descartaba el 2º factor si era variable. No se parcheó, se **decidió**:
  un identificador seguido de **fin de sentencia** no puede *ser* una sentencia (las de
  estado piden argumento, una invocación pide `(`), luego es el 2º factor. Excepción con
  nombre: `outlinefill`, la única sentencia de cero argumentos. ⚠️ `scale s (q)` **no** es la
  salida: choca con el footgun de que `ident (` se parsea como llamada.
- **Atributos de primitiva y de `text()`**: `marker(rotate=90)`, `polyline(colour="red")`,
  `text("h", tamano=20)` compilaban mudos. Listas **separadas** (los ejes no se solapan).
  💡 **El corpus cazó mi lista incompleta al primer intento** (`marker_start_orient=` de
  `fig2-5`, que existe y está en la spec pero se pasa a un helper): **una lista blanca sacada
  de los accesos DIRECTOS está incompleta por construcción.**
- **`exit` (§18)** implementado, en `parseProgram` —que ES el nivel de archivo, y lo usan
  tanto el documento como cada `include`—. Anidado es error (parse-time: dentro de un `if`
  no sería condicional). Corta errores de **sintaxis** posteriores pero no **léxicos**: el
  lexer tokeniza el archivo entero antes.

⏳ **Queda abierto de la misma familia:** los **generadores** (`axis`/`numbers`/`grid`, y
previsiblemente `plot`/`legend`/`table`/`rule`/`place`/`repeat`/`fit`) siguen tragando
nombres desconocidos. Es el mismo bucle de una línea, pero **el riesgo es la LISTA, no el
código** (ver la lección de arriba), así que conviene hacerlo **al escribir la referencia**
(condición 5), que es el ejercicio de enumerar qué acepta cada constructo.

**Retirados:** `ideas.txt` (borrador fundacional; 14 de 18 puntos superados, 2 resueltos por
decisión) y el `TODO` de 2024 (4 de 5 cerrados). Lo que debía sobrevivir está transcrito en
`PENDIENTES.md`. El **editor web** queda **condicionado a la condición 4**, ni descartado ni
abierto sin fecha (`plan_interactivo.md`): su valor no se puede evaluar sin usuarios. 🔎 Y el
dato para cuando reaparezca: **la barrera medida no es instalar** — ocho tropiezos
documentados (cuatro del autor, cuatro del agente) y ninguno fue «no pude compilar».

### Cerrado en la sesión del 2026-07-23 (`hatch_angle`: desacoplar orientación de tipo)

**`hatch_angle` — orientación de trama como perilla propia.** Surgió armando
`lib/satellite.mg` (un icono de satélite para clase, fuera del corpus): la rejilla recta de
los paneles solares obligaba a superponer **dos** tramas simples (`hatch=0` + `hatch=90`)
porque `crosshatch` estaba cableado a 45°/135°. 💡 **La forma correcta la propuso Alejandro
y era mejor que la mía:** yo había anotado `crosshatch=<ángulo>` (otra sobrecarga); él pidió
separar tipo de ángulo. Resultado: `hatch` = **qué** trama, `hatch_angle` = **a qué** ángulo,
`hatch_gap` = **a qué** paso — tres perillas ortogonales. `hatch_angle=0` endereza el
`crosshatch` a 0°+90°; el default (45°) queda igual.

**El reparto de trabajo entre backends fue lo instructivo.** EPS y PDF ya iteraban sobre el
ángulo de cada `HatchLine` (`th = 90 - h.angle`), así que soportaban cualquier orientación
**gratis** — cero cambios. El único rezagado era SVG: su emisor de familia **simple** ya
giraba con `patternTransform="rotate(90-θ)"`, pero el de familia **doble** (crosshatch) estaba
cableado a dos diagonales `√2` a 45°, ignorando los ángulos. 🔑 **La generalización salió más
simple que el caso especial:** como un `crosshatch` es por construcción `{θ, θ+90}`, una
**rejilla cuadrada girada θ** ES exactamente eso — tile `gap×gap` con una horizontal y una
vertical, orientado con `patternTransform="rotate(θ)"`. Eso cubre CUALQUIER ángulo, así que el
"nivel 3" que se había estimado difícil (rejilla oblicua arbitraria) cayó junto con el fácil.
El único caso genuinamente duro —una malla **no** ortogonal— no es producible hoy.

**Cero churn, verificado contra el binario pre-cambio.** La rama por defecto (45/135) conserva
su `fprintf` histórico tras una guardia explícita, así que `fill_styles` (único que usa
crosshatch) sale byte-idéntico en los tres backends. Trampa de método anotada: el EPS incrusta
el **nombre del archivo de salida** en `%%Title`, así que `cmp` de dos archivos con nombres
distintos «difiere» sin que cambie nada — con nombre fijo, old==new idéntico.

**`hatch_angle` entró a `isKnownPrimAttr`** (la 5ª compuerta lo valida contra typos).
Spec §4.11 y `docs/referencia.md` actualizadas; de paso se documentó la ergonomía que destapó
la sesión: el color de la trama sale de `fill=` (la trama ES el relleno), no de `color=` (que
contornea). ⚠️ **Cobertura de harness pendiente:** la rama SVG girada no tiene golden (el
satélite vive en `lib/`); el corpus solo ejercita el 45° legacy. Anotado en `PENDIENTES.md`.

### Cerrado en la sesión del 2026-07-23 (`rectangle(w,h,at)` — centro + tamaño)

**Forma alterna de `rectangle` (§4.4).** Además de las dos esquinas del bloque, ahora acepta
`rectangle(w=, h=, at=)`: `at` es el **centro** (como el de `circle`/`dot`), `w`/`h` el tamaño,
dar solo `w` hace un cuadrado, y omitir `at` lo pone en el origen. Lo pidió Alejandro colocando
el icono del satélite: calcular las dos esquinas para *ubicar* una caja es incómodo. Sintetiza
las esquinas en `PrimStmt` (`parserv3.cpp`), así que hereda todo lo demás (transformable,
tramado, reflejo). **Cero motor nuevo en backends**, cero churn (`ok=66`: ningún ejemplo lo
usa aún). `at` es el centro y no una esquina por consistencia con las primitivas centradas.

Dos guardas, con fixture cada una (`err_ok=36`→**38**): dar bloque **y** `w/h/at` es error
(ambiguo), y `at` sin tamaño también (era el no-op mudo que la política del proyecto persigue).
El nombre es `w`/`h` y no `width`/`height` porque `width` ya es el ancho de barra de `polybar`.
🔎 Detalle: los tres nombres entran a la lista COMÚN `isKnownPrimAttr`, así que `circle(w=2)`
los acepta y los ignora —la misma holgura que `circle(from=90)` hoy—; afinar por-primitiva es
la vuelta posterior de siempre.

### Cerrado en la sesión del 2026-07-23 (`lib/` instalable + búsqueda `include` local→lib)

**La biblioteca deja de ser una carpeta suelta.** Motivado por el icono del satélite: para
que `include "satellite.mg"` sirva desde cualquier figura sin ruta relativa, `lib/` pasa a ser
la biblioteca estándar **instalable**. `make install` copia `lib/*.mg` a
`$PREFIX/share/metagrafica/lib`, y esa ruta se **hornea en el binario** vía `-DMG_LIBDIR`
(CPPFLAGS). `parseInclude` busca en orden: ruta **absoluta** tal cual → **local** (junto al
archivo principal, `g_baseDir`) → **lib instalada**. **Lo local pisa lo instalado** (tantear
una variante sin reinstalar). Sin la macro (build sin `MG_LIBDIR`) solo mira lo local, así que
el árbol de desarrollo sigue usando rutas relativas (`../lib/satellite.mg`).

🔎 **Trampa de método anotada:** `make LIBDIR=/tmp/…` NO recompila —make no rastrea cambios de
variable, y `parserv3.cpp` se compila en la regla de ENLACE—; hay que `touch src/parserv3.cpp`
para forzar el relink con el nuevo `MG_LIBDIR`. Verificado así el fallback (cae a la lib) y el
override (una copia local gana). El mensaje de `include` perdido ahora **lista dónde buscó**
(mejor diagnóstico); se actualizó su fixture (`include_perdido`, la 5ª compuerta lo cazó al
cambiar el texto). Cero churn en el golden (`ok=66`); la resolución de includes no toca la
salida. Cierra la 3ª de las tres necesidades que destapó `gravitacion_orbita`.

### Cerrado en la sesión del 2026-07-23 (medición precisa de `Text` — `plan_text_space` Parte A)

**`text_width` mide ahora lo que se dibuja.** Un run `FN_TEX_CMMI` se DIBUJA partido —griego
(∈ `cmmiUnicode`) en LM Math, no-griego (`E`, dígitos, `=`, espacio) en Times-Italic— pero se
MEDÍA todo con `cmmi_metrics_map`. La medida no cuadraba con el render y el centrado/`fit`/
`\frac` se iban a la deriva. Ahora `text_width` parte por `cmmiUnicode` y mide cada byte con el
mapa de su fuente real (`text.cpp` alcanza `cmmiUnicode()` con `#include "text_parser.h"`).

🔎 **Requisito de Alejandro** («los `Text` deben dar sus medidas precisas»): es **la fundación
de `\frac`**, que dimensiona la fracción con `TextLine::width()`. El spike (mismo día) corrigió
mi diagnóstico —el respaldo es Times-Italic (`=`=675), no Times-Roman (564), así que sobrestimé
el error ~2×— y reveló que **EPS/PDF centran con operadores de fuente**, no con `text_width`, así
que la imprecisión **solo mordía al SVG**; el beneficiario real de medir bien es `\frac`.

**Churn: solo `sines.svg`** (una corrección; la math queda bien posicionada). El cambio de
`fmmap[ch]` por `find()`+fallback —endurecimiento contra el 0 mudo de un glifo ausente— se midió
aparte y **no agregó churn**. **No** se movió la partición al parser (el supuesto que daba miedo):
se arregló `text_width` para que CUADRE con lo que los backends ya hacen, dejando la partición
donde está. Falta la Parte B (espaciado automático) y bendecir `sines.svg` (`capture`+`images`).

### Cerrado en la sesión del 2026-07-23 (espaciado math automático estilo TeX — `plan_text_space` Parte B)

**El modo math ya no imprime los espacios del fuente: los pone la tabla de clases.** Motivado
por `gravitacion_orbita` (`$F = G m_1 m_2$` con espacios de más). Ahora, dentro de `$…$`, los
espacios del fuente se **consumen** (puro TeX) y el espaciado sale de clasificar cada átomo
—Ord/Op/Bin/Rel/Open/Close/Punct— e insertar entre pares el glue de TeX (thin=3/18,
med=4/18, thick=5/18 em). El espacio viaja como `pre_space` (em) en `TextState`;
`TextLine::width()` lo suma y `TextLine::draw()` lo aplica con un `rmoveto`.

🔎 **Tres decisiones de diseño, cerradas con Alejandro antes de escribir** (la política de
"discutir el lenguaje antes de implementar"): **(1)** puro TeX —consumir todos los espacios—,
con la consecuencia asumida de que las variables yuxtapuestas quedan pegadas (`G m_1 m_2` →
`Gm₁m₂`, tipografía matemática estándar); **(2)** anular el espaciado dentro de sub/super-
índices (como TeX en script style: `x^{a=b}` sin thick interno); **(3)** regla TeX del unario
—un `+/−` al inicio o tras Bin/Op/Rel/Open/Punct es Ord— así `-U_A` queda pegado y `a-b` con
med a ambos lados.

🔧 **Piezas nuevas** (`text_parser.cpp`): `mathClassOfByte`/`mathClassOfName`, la tabla
`mathGlue`, y `mathAtomSpace` (reclasa el unario, anula en índices, suma los overrides,
avanza `math_prev_class`). `mathSeal()` sella el run previo para que **dos entradillas no se
fusionen** —`=` y la `y` que le sigue, ambas con thick, colapsarían en `=y` perdiendo un
espacio—. `textflush()` **resetea `pre_space` tras hornearlo** (si no, el siguiente run lo
heredaba: un espacio espurio tras un símbolo). Overrides explícitos `\,` `\;` `\!` `\quad`
(aditivos). `add_symbol`/`add_word` reciben el `pre_space`.

**Churn: 6 ejemplos** (quickstart, sines, franck_condon, texto, fig6-4, fig_polybar), los 3
backends, **verificados a ojo uno por uno** (rasterizados vs. el golden limpio): todos mejoran
a espaciado TeX-correcto —`y = x²`, `φ = sin(nπx), n = 1..4`, `v' ≈ 6`, `λ⁻¹(s)`—. `fig1`
quedó **byte-idéntico** (el unario hizo `-U_A` igual que antes) y `symbols`/`turning_points`
tampoco se movieron (átomos sueltos). **c3fail=0** en todo (la paridad de operaciones de texto
entre backends aguantó) y **psfail=0**. Smoke test aparte —overrides, unario/binario en
todas las posiciones, consumo de espacios, varios `$…$` en un `text()`— correcto.

⚠️ **Trampa de método anotada:** el golden LOCAL estaba **rancio** (8 fallos de base antes de
tocar nada: `fill_styles`, `fig1.svg`… por ediciones de fuente posteriores a su última
captura). No se puede medir el churn contra una red rancia: hubo que **capturar un baseline
limpio** (con el árbol stasheado) y recién entonces diferenciar. Bendecido con `capture` +
`images` (los 6 renders públicos y la galería regenerados). Con A y B hechas, lo único que le
falta a `gravitacion_orbita` para entrar al golden es `\frac` inline (`plan_frac.md`), que ya
hereda medición (A) y espaciado (B).

### Cerrado en la sesión del 2026-07-24 (`\frac` inline en producción — `plan_frac.md`)

**El `\frac` del spike pasó de standalone a INLINE y compone igual en los tres backends.** El
spike (2026-07-23) solo detectaba `\frac` cuando era *todo* el `text()`; ahora vive **dentro**
de una fórmula (`$F = \frac{G m_1 m_2}{r^2}$`), se anida (`$\frac{1}{1+\frac{1}{x}}$`) y lleva
espaciado binario correcto alrededor (`$x + \frac{a}{b} - y$`). Golden **`ok=66` intacto** en
todo momento (ningún ejemplo usa `\frac` todavía → es puramente aditivo).

🧱 **Paso 1 — `TextLine` generalizado** de `vector<unique_ptr<Text>>` a
`vector<unique_ptr<GraphicsItem>>`, para que un `Fraction` conviva como átomo inline entre
trozos de texto. Refactor **puro**: la ruta `GI_TEXT` de `width()`/`draw()` quedó idéntica y el
golden salió byte-idéntico. `addText` sigue aceptando `Text` (upcast); `addItem` entra para lo
demás. El ancho por item se despacha por `getType()` (sin RTTI) en `TextLine::itemWidth`.

🧩 **Paso 2 — detección inline** en el bucle math (`case '\\'`, junto a los símbolos): al ver
`\frac` se extraen los dos `{..}` balanceados y se recursa cada uno como math. Dos trampas que
el standalone esquivaba y el inline no podía: **(a) reentrancia** —`parse_text` usa estado
global de archivo y una llamada recursiva lo reinicia—, resuelta partiéndolo en *wrapper
(codifica UTF-8 una vez)* + `parse_text_core` (ya-codificado) y un `parse_sub` que **salva y
restaura** todo el estado global alrededor de la recursión; **(b) doble codificación** —extraer
`A/B` del `input` ya-codificado y re-pasarlos por `UTF8toISO8859_1` corrompería los acentos—,
evitada porque `parse_sub` procesa el cuerpo ya codificado sin re-codificar. La fracción se
clasifica **Inner** (`mathAtomSpace(MC_INNER)`) para heredar el glue de la Parte B; su
entradilla viaja como `Fraction::pre_space`, que `TextLine` suma en `width()` y aplica en
`draw()`, igual que el `pre_space` de un `Text`. El bloque standalone del spike se **eliminó**:
`$\frac{1}{2}$` es ahora un `TextLine` de un solo `Fraction`, y el centrado pasa por `width()`.

🎯 **Paso 4 — avance de pluma y la primitiva `fracRule`.** `Fraction::draw` se reescribió para
inline: arranca en la pluma actual (que `TextLine` ya colocó, alineación incluida) y la deja
**avanzada por `W`**, con movimientos device-relativos de **neto cero** alrededor de cada parte.
La razón de que sean neto-cero y no `gsave/grestore`: **el SVG no salva la pluma simulada
(`cur_x/cur_y`) en push/popDrawState**, a diferencia del `currentpoint` nativo de PS/PDF —
apoyarse en `gsave` divergía entre backends (era la raíz del "SVG roto" del spike). La **raya**
no se puede trazar con `rmoveto`/`rlineto` en SVG (su `rmoveto` no escribe al path-builder, a
propósito, así que el path empezaría con `l` sin `M`): se añadió una **primitiva `fracRule(dy,
len, lw)`** a `Display` + los 3 backends, que cada uno resuelve en su modelo nativo (`currentpoint`
en PS; `cur_x/cur_y` en PDF/SVG) sin tocar la pluma. Es un método nuevo en los backends —el
spike presumía "cero"— pero es la resolución limpia del subproblema que el plan reconocía como
propio del SVG.

✅ **Verificación visual (EPS/SVG/PDF rasterizados y comparados):** composición estructural
correcta y **idéntica en los tres** —centrado, avance, anidado, espaciado binario—; el
**placement/centrado del SVG quedó ARREGLADO** (el subproblema abierto del plan), porque al
unificar bajo `TextLine` el `dx` de alineación ya cuenta el ancho real de la línea.

📐 **Métricas verticales, primera pasada "barata".** Las constantes del spike descolgaban mal
el denominador (`axis - denRaise` = 0.02·fs → **atravesaba la raya** incluso en `1/2`). Un ajuste
intermedio (`axis=0.30`, `numDrop=0.35`, `denRaise=0.70·fs`) limpió las fracciones sin scripts,
pero las holguras fijas **no miran el extent real**, así que `\frac{m_1 m_2}{r^2}` seguía
rozando: el superíndice `²` del denominador subía 0.65·fs y cruzaba la barra. Se dejó anotado y
se atacó a continuación.

### Cerrado en la sesión del 2026-07-24 (`\frac`: extensión vertical MEDIDA — cierra el punto 3)

**El numerador y el denominador se colocan ahora según su altura/profundidad REAL, no con
holguras fijas.** Motivado por `gravitacion_orbita` reescrita con `\frac` (la dejó Alejandro):
`$F = G \frac{m_1 m_2}{r^2}$` mostraba el `²` de `r²` atravesando la raya, porque las holguras
fijas ignoran que el denominador lleva un superíndice alto. Ahora `Fraction::draw` **mide** cuánto
baja el numerador de su línea base (incluyendo subíndices) y cuánto sube el denominador
(incluyendo superíndices), y coloca cada uno para que su borde hacia la raya la libre por
`kFracGap`.

🔧 **Piezas** (`text.cpp`/`text.h`): `runVExtent` (extensión de UN run: corrimiento de script
—los MISMOS 0.56/0.14 que aplica `TextLine::draw`— + altura de mayúscula / profundidad de
descendente aproximadas), `childVExtent` (despacha Text/TextLine/Fraction, **mutuamente
recursiva** con `Fraction::vExtent` → fracciones anidadas miden su altura real), `TextLine::vExtent`
y `Fraction::vExtent`. Constantes compartidas `kFracAxis/kFracGap/kGlyphAscent/kGlyphDescent`
para que medir (vExtent) y dibujar (draw) concuerden. **No hay métricas verticales por glifo**
(los mapas solo dan ancho): la altura de mayúscula (0.70) y la profundidad (0.18) son aproximadas,
así que en glifos sin ascendente/descendente plenos la holgura es un pelo generosa — pero **ya no
hay colisión**, que era el defecto.

✅ **Verificado a ojo (EPS+SVG, rasterizados):** `\frac{m_1 m_2}{r^2}` con subíndices sobre la
raya y superíndice debajo; el anidado `\frac{1}{1+\frac{1}{x}}` se descuelga para librar la raya
externa; `gravitacion_orbita` (ambas fórmulas) queda **limpia y con paridad EPS/SVG**. Cambio solo
visual (ningún ejemplo del golden usa `\frac`): **golden `ok=66` intacto**.

🔤 **Espacio antes de la fracción (Ord→Inner).** Comparando contra las referencias que dejó
Alejandro (`Fuerza_gravitacion.png`, y las de alta resolución `gravitacional.png`/`centripeta.png`),
faltaba el fino entre `G` y la fracción: `G\frac…` salía pegado. Se añadió **`MC_INNER`** al enum
de clases math y a `mathGlue` con las reglas del TeXbook (Ord/Close/Punct/Inner ponen thin ANTES
de un Inner; Inner pone thin/med/thick según el vecino), y la fracción se reclasificó de `MC_ORD`
a `MC_INNER`. `G \frac{…}` ya lleva su fino.

📏 **Tamaño: display style (pleno), NO scriptstyle.** Se probó encoger num/den a scriptstyle
(≈0.75, reduciendo el tamaño del DISPOSITIVO —no cada run— para que el corrimiento de script
`0.56·getFontSize()` escalara solo y el anidamiento cayera en scriptscript). Pero las referencias
de alta resolución muestran num/den **a tamaño pleno** (display style, como en `\[…\]` de LaTeX,
no inline). Se **revirtió** a `kFracScript = 1.0`; la maquinaria de escala queda como knob (un
constexpr) por si algún día se quiere la variante text-style inline. Con pleno, las dos fórmulas
de `gravitacion_orbita` **cuadran con las referencias** (tamaño, espacio y estructura; el `mv^2`
con el `²` alto y `r`/`r^2` bajo la raya). El denominador con superíndice cuelga un pelín más que
LaTeX porque el corrimiento de superíndice (`0.56·getFontSize()`) es constante GLOBAL del motor
—la comparten todos los `x²`/`λ⁻¹` del corpus— y bajarla los movería a todos: no se tocó.

⏭️ **Lo que falta para cerrar `gravitacion_orbita`:** ya solo es meterla en `test/run.sh` y
bendecir golden + `docs/img` + galería (decisión de commit consciente — toca ejemplo publicado y
red golden). La composición de `\frac` (inline + SVG + extent vertical + espacio Inner +
tamaño display) está **completa**.

### Cerrado en la sesión del 2026-07-24 (marcador hereda el color de la línea por default)

**Un marcador sobre una línea toma AHORA el color de esa línea sin pedir nada.** Lo destapó
`gravitacion_orbita` en clase: para una flecha roja había que escribir `color="red",
marker_color="red"` —redundante—, y la intuición (bien planteada por Alejandro) es que
`marker_color` debería ser el OVERRIDE, no un requisito para lo esperable. Antes, en `wrapMarkers`,
el relleno del marcador salía **negro por default** (heredado de `dot` suelto) y el trazo heredaba
el ambiente.

🔎 **Sutileza de orden que corrigió el diagnóstico:** el `color=` por-primitiva (§7.5) se envuelve
en push/**pop alrededor del TRAZO**, y `emitMarkers` corre DESPUÉS del pop — así que al dibujarse
el marcador ese color ya NO está vigente en el dispositivo. Por eso el marcador ni siquiera
heredaba el `color=` de su polyline (salía negro entero, no solo el relleno). El «general de
draw-time» ingenuo (leer `dspstate.linecolor`) habría leído el AMBIENTE, no el rojo.

🔧 **Solución (dos rutas, la correcta):** en `wrapMarkers`, sin `marker_color` el color del
marcador (trazo+relleno) sale de **`named["color"]`** (el `color=` por-primitiva, reusado
explícitamente porque ya se popeó); y si no hay `color=` propio, el relleno **sigue al color de
línea AMBIENTE en draw-time** vía un modo nuevo `AT_FCOLOR_FROM_LINE` (`Attribute::draw` →
`g.setFillColor(g.getLineColor())`; se añadió el accesor `Display::getLineColor()`). El trazo ya
heredaba el ambiente. `marker_color`/`marker_fill` siguen igual como overrides.

**Churn: CERO** (golden `ok=66`). Las flechas del corpus van sobre líneas negras (relleno negro =
color de línea, idéntico) o traen `marker_color` explícito. Verificado en los 3 backends: la
figura da flechas roja («Atracción») y verde («Velocidad») sin `marker_color`, y un smoke test del
caso ambiente (`color "blue"` → flecha azul; negra → negra) cuadra EPS=SVG. **`gravitacion_orbita`
quedó más limpia**: se cae el `marker_color="red"` redundante.

### Cerrado en la sesión del 2026-07-24 (`gravitacion_orbita` ENTRA al golden — corpus a 23)

**La figura que motivó `\frac` ya es parte de la red golden.** Con `\frac` completo (inline +
extent vertical + display + Inner) y el marcador heredando el color de línea, se integró
`gravitacion_orbita` al corpus: se añadió a la lista explícita de `test/run.sh` (23 ejemplos ×
EPS/SVG/PDF = **69 goldens**), se limpió su encabezado (fuera el aviso «FUERA DEL GOLDEN / `\frac`
no existe»; la descripción dice ahora fuerza roja / velocidad verde y estrena `\frac`+`include`+
marcador-hereda-color), se creó `docs/img/gravitacion_orbita.svg` (la presencia del archivo es la
declaración de la compuerta `imgfail`) y se bendijo con `capture` + `images` (galería incluida →
22 tarjetas). **`check` → `ok=69 fail=0 psfail=0 c3fail=0 imgfail=0 errfail=0 galfail=0`.** CLAUDE.md
al día (conteos 22→23 / 66→69, narrativa de `gravitacion_orbita`, roadmap de tipografía cerrado).
La figura va a una clase real de Alejandro; los tres PNG de referencia que dejó (`gravitacional.png`,
`centripeta.png`, `Fuerza_gravitacion.png`) eran solo de la sesión.

### Cerrado en la sesión del 2026-07-24 (llamada = `nombre(` PEGADO — se acaba el footgun del paréntesis en coordenadas)

**Una variable pegada a un `(` ya NO se traga el término siguiente como llamada.** Lo levantó
Alejandro mejorando `fill_styles`: en un bloque de coordenadas `{ a b (c) (d) }`, la `b` seguida
de `(c)` se parseaba como `b(c)` («llamada inválida a función b»), obligando a parentizar TAMBIÉN
las variables sueltas (`{ (a) (b) (c) (d) }`) aunque no fueran expresiones. Choca con el objetivo
de que el lenguaje sea intuitivo.

🔎 **Causa:** `parseAtom`, al leer un identificador, aceptaba con avidez el `(` siguiente como
llamada (`if (lx.accept(T_LPAREN))`) **ignorando el espacio**. Y en este lenguaje el espacio
SEPARA (config, coordenadas). El propio `fig4-4` traía dos comentarios documentando el workaround
a mano (`% sin paréntesis: pondrían u (1/v) = llamada`) — prueba de que la molestia era real y
recurrente.

🔧 **Arreglo (decisión de Alejandro, confirmada en el hilo):** una llamada es `nombre(` **pegado**;
con un espacio, `nombre (…)`, el `(` es un término aparte y —donde no quepa— error. Es
**adyacencia por columnas del token**: `lx.peek().col == idt.col + name.length()` (mismo renglón).
Los tokens ya llevaban `line`/`col`. Cambio contenido a `parseAtom` (case `T_IDENTIFIER`), **sin
plumbing de contexto** — vale igual en expresiones (`sqrt (n)` con espacio deja de ser llamada y
da error, que es prohibirla, como se quería).

**Churn: CERO** (golden `ok=69`). Se verificó que el corpus no tiene ni una llamada con espacio
(los hits del grep eran comentarios/cadenas). **Prueba concreta:** `fill_styles` reescrito con la
sintaxis natural (`{ x yp (x+0.13) (yp+0.1) }` en vez de `{ (x) (yp) … }`) da EPS **byte-idéntico**
salvo el `%%Title`. `fill_styles` (Alejandro) y `fig4-4` (comentarios corregidos + `(1/u)`→`1/u`)
quedaron más limpios; galería regenerada (incrusta el fuente). La referencia (ES+EN, §7 y §14) se
corrigió: el aviso viejo «un identificador seguido de `(` es una llamada / `dx (h+dy)` = `dx(h+dy)`»
era ahora FALSO; la regla nueva deja claro el uso correcto de paréntesis (encerrar solo lo que suma
o resta; las llamadas van pegadas; variables sueltas conviven con coordenadas entre paréntesis).
El `+`/`-` binario sigue necesitando `( )` (inherente al modelo de «el espacio separa»); no se tocó.

### Cerrado en la sesión del 2026-07-26 (rotación en elipses y arcos)

**Rotación de elipses y arcos CORRECTA y alineada con la transformación global.** Las primitivas ahora responden de manera natural a las directivas como `rotate`, manteniendo el principio agnóstico de que los ejes y dimensiones originales se deforman según la matriz afín para todos los tipos de formas. La rotación se extrae limpiamente y se resuelve por backend:
* **Motor (`matrix.cpp` / `matrix.h`)**: Se agregó `Matrix::get_rotation()` para extraer el ángulo directamente de la matriz global usando `atan2(M[1][0], M[0][0])`. El proyecto compila limpio tras ajustar la privacidad de este miembro.
* **EPS (`EPSDisplay.cpp`)**: Se modificó el diccionario y el procedimiento PostScript `/ellipse` para que lea y aplique el ángulo en tiempo de pintado. `EPSDisplay::arc` extrae este valor con `get_rotation()` y lo imprime en el macro.
* **SVG (`SVGDisplay.cpp`)**: Transformación exacta de los puntos de control. Las coordenadas de inicio y fin se calculan primero sobre los ejes originales alineados y luego pasan por `mt.transform()` (reaccionando bien bajo reflexión y sesgo). El ángulo resultante se emite en la propiedad nativa `x-axis-rotation` (tercer parámetro) del comando `A`.
* **PDF (`PDFDisplay.cpp`)**: Se reescribió `arc_bezier` para que la aproximación de libharu acepte la matriz global `mt`. La curva se calcula en el espacio base y cada punto de control se transforma limpiamente antes de enviarlo al PDF, garantizando deformaciones arbitrarias exactas.
**Churn masivo esperado y bendecido (corpus intacto a `ok=69`).** Al tocar el prólogo de EPS y las coordenadas resultantes de PDF y SVG, hubo que regenerar la red. Se ejecutó `test/run.sh capture` para los goldens y `test/run.sh images` para los renders de prueba. La validación corrió sin errores.
**Cobertura visual:** Verificado con `examples/elipse.mg`; al inyectar un `rotate 90`, la elipse obedece a la directiva global y se alinea de forma exacta con primitivas envolventes como `rectangle`. Ese ejemplo era de prueba y se eliminó pero se agregó una elipse al ejemplo rpstest que ahora ilustra la rotación de elipses.

### Cerrado en la sesión del 2026-07-27 (arcos elípticos, y la rotación de arcos/elipses de verdad)

⚠️ **Corrige la entrada anterior.** La sesión del 2026-07-26 dio la rotación por «CORRECTA y
alineada» en los tres backends. Lo era **solo en PDF**. En EPS y SVG el cambio fue un refactor
puro —`atan2(mt.M[1][0], mt.M[0][0])*180/M_PI` → `mt.get_rotation()`, matemática byte-idéntica—,
así que PDF quedó exacto y los otros dos con la aproximación vieja: **los backends discrepaban**,
y el golden lo bendijo porque es autorreferencial y la Capa 3 solo mira conteo de texto y paths
de un segmento. Ninguna compuerta compara *geometría* entre backends.

🔎 **Una sola causa raíz para tres síntomas.** Los backends recibían el arco DESCOMPUESTO (centro,
radios, `from`/`to`) y reparaban esa descomposición en dispositivo con reglas ad-hoc. Esa
descomposición **no es cerrada bajo afinidad**. De ahí salían:

1. **Elipse rotada mal.** `transform_radii` daba las normas de columna, que son los semidiámetros
   **conjugados**, no los **ejes** — solo coinciden cuando u⊥v. Medido en `rpstest` (copia 1 del
   caso 3): EPS/SVG decían `20.888 × 13.049 @ 47.27°` cuando la verdad es `21.757 × 11.541 @ 36.77°`
   (13% de error en el eje menor, 10.5° en el ángulo). Caso extremo: con `scale 2 1` seguido de
   `rotate 45` sobre un círculo unitario, las dos normas salen iguales y EPS dibujaba **un círculo
   donde va una elipse 2:1**.
2. **Arco circular girado perdía el giro.** Con `w==h` se tomaba la rama del operador `arc` nativo
   de PostScript, que **no tiene parámetro de rotación**. La antena de `lib/satellite.mg` no giraba.
3. **Arco reflejado se volvía disco.** Los tres bloques de «corrección de signo» hacían
   `ea = sa + endAng`, tratando el ángulo final ABSOLUTO como si fuera el BARRIDO: la antena
   (`from=190, to=350`, barrido 160°) salía `370 720` = **350°**, casi el círculo entero. Nunca se
   había visto porque **todo el corpus eran círculos completos**, donde 360 = 360 por ambos caminos.

🔧 **Arreglo: dejar de reparar la descomposición.** `Matrix::ellipse_frame` devuelve el centro y los
dos semidiámetros conjugados u,v — la forma `P(t) = C + u·cos t + v·sin t`, que **sí** es cerrada
bajo afinidad. Con eso:

* **EPS** — el proc del prólogo pasa a recibir la **matriz** (`[ux uy vx vy Cx Cy] mgarc`) y traza el
  arco UNITARIO con los ángulos **originales, intactos**; `concat` hace el resto. Los tres bloques de
  signo **desaparecen** en vez de arreglarse. `savematrix setmatrix` ya protegía el grosor de línea.
  Se conserva un atajo al `arc` nativo cuando la matriz es escala uniforme sin rotación ni reflejo
  (casi todos los círculos del corpus no mueven un byte).
* **SVG** — único que no puede recibir una matriz (`A` exige rx/ry/rotación), así que aquí sí se
  DECIDEN los ejes, con el SVD 2×2 en forma cerrada (`Matrix::ellipse_axes`). Las banderas salen del
  barrido real y del signo del determinante, no de ángulos «corregidos».
* **PDF** — ya era correcto; se unificó `arc_bezier` al mismo marco y se arregló el **bounding box**
  (eran las normas de columna; ahora `hypot(ux,vx)`, `hypot(uy,vy)`, exacto).
* Mueren `transform_radii` y `get_rotation`: sin usos, y su comentario («un círculo sigue siendo
  círculo bajo isometría+rotación») era precisamente la premisa falsa.

**`arc` acepta por fin `rx`/`ry`** (§4.5 los documentaba desde siempre; no había cliente hasta
`orbita_polar`). Un resolvedor compartido `resolveRadii` atiende `circle`/`ellipse`/`arc`, con el
nombre del radio opcional como promete §4.1, y **un radio ausente es error** en vez de default 1.
`emitArcMarkers` pasaba `r, r`; su cuerpo ya sabía de elipses (la tangente es la derivada
paramétrica), solo el sitio de llamada lo estrangulaba.

📐 **Cómo se verificó, que es la parte que faltó la vez pasada.** Se rasterizó el corpus entero
(25 ejemplos × 3 backends) ANTES y DESPUÉS y se comparó píxel a píxel con `compare -metric AE`:
* **PDF: cero cambios en los 25** — el refactor es exactamente equivalente, y PDF sigue de referencia.
* Cambian 4 EPS y 6 SVG. De ellos, `primitives` y `tiro_parabolico` solo mueven `largeArcFlag` de 1
  a 0 en arcos de **exactamente 180°**, donde esa bandera es indiferente: se muestrearon los puntos
  medios de los arcos y son idénticos. `orbita_polar` y `gravitacion_orbita` cambian a la forma
  canónica (`96.378 175.748 @ 15` → `175.748 96.378 @ -75`, con el eje mayor primero): se muestrearon
  ambas parametrizaciones y la desviación máxima es **0.000000 pt**. Lo demás son `rpstest` y el
  satélite, que estaban rotos.
* Y el número que cierra el caso: SVG emite hoy `21.757 11.5411 @ 36.7585` para la elipse de
  `rpstest`, **exactamente** lo que se había extraído de las Béziers del PDF. Los tres coinciden.

🕸️ **Cobertura nueva.** El corpus no ejercitaba ni un arco **parcial** girado, que es el hueco por el
que se coló el bug del barrido; solo lo hacía un `test_sat.mg` efímero. Se dobló en `rpstest`
(`arc(.3, .15, from=200, to=340)` dentro de `Cuadro`), que ya hace el giro acumulado y llega a
matrices que reflejan: los 13 arcos conservan `200 340`, antes las copias reflejadas salían `380 720`.
**`check` → `ok=69 fail=0 psfail=0 c3fail=0 imgfail=0 errfail=0 galfail=0`**; re-bendecido y
`images` regenerado (4 SVG publicados + galería).

**Pendiente propuesto, NO hecho:** una «Capa 4» que rasterice EPS y PDF con `gs` y los compare. Es la
única que caza esta clase —discrepancia de geometría entre backends— y en esta sesión se usó a mano.

**Añadido en la misma sesión: la invariante (c) de Capa 3 — paridad GEOMÉTRICA de arcos.**
`tools/arcparity.py`, invocada desde `test/run.sh`. Muestrea cada arco del EPS y exige que SVG
y PDF contengan una curva que pase por esos puntos, más el conteo de comandos `A` del SVG (un
arco de 360° son DOS, porque SVG no admite el completo). Los tres backends comparten espacio de
dispositivo —el volteo de SVG vive en el `<g transform="scale(1,-1)">`, fuera de las coordenadas
del path—, así que se comparan coordenadas directas sin normalizar.

⚠️ **Es la única compuerta sin escapatoria por bendición, y esa es toda su razón de ser.** Las
demás comparan contra un golden, pero el flujo normal tras tocar el motor es **re-bendecir**, y
ahí un cambio equivocado se bendice solo — que es exactamente lo que pasó esta vez. Verificado
reintroduciendo el bug a propósito (`ellipse_axes` devolviendo normas de columna): tras
`capture`, el golden da **`ok=69 fail=0`** —el bug queda bendecido e invisible— mientras
arcparity reporta **12.540 pt** de desviación en SVG contra 0.006 del PDF. Cableada, `capture`
da `c3fail=1`.

⚠️ **Entran los TRES backends, no dos.** Durante todo el bug EPS y SVG **coincidían entre sí** y
los dos estaban mal (ambos derivaban los ejes de las normas de columna). El PDF es la tercera
opinión independiente porque no decide ejes ni ángulos: transforma puntos de control de Bézier.
Una compuerta EPS-vs-SVG habría dado verde de principio a fin.

**Dos tolerancias, ninguna a ojo** (se calibraron midiendo, y el primer intento dio 4 falsos
positivos que resultaron ser cosas reales):
* El PDF **no dibuja arcos**, los aproxima con Béziers cúbicas de 90°, cuyo error radial máximo
  conocido es ≈2.7e-4·R. Medido en el corpus: 0.029 pt para R=113 y 0.041 para R=176 — justo esa
  cota. Por eso la tolerancia **escala con el radio** (`max(0.02, 1e-3·R)`); una constante o se
  pasa de laxa en las figuras grandes o da falsos positivos en ellas.
* Los 4 falsos positivos restantes eran todos arcos de **exactamente 180°** (las mitades en que
  SVG parte un arco de 360°). Ahí la conversión extremos→centro está malísimamente condicionada:
  `SVGDisplay` imprime 6 cifras significativas, así que un extremo real de 155.9055 sale
  155.906, y ese error de 5e-4 pt se **amplifica ~150×** hasta correr el centro 0.075 pt. Es
  artefacto de precisión de impresión, no desacuerdo entre backends, así que en la vecindad
  degenerada (`lam > 0.999`) el centro se fija en el punto medio de la cuerda. Resultado: **cero
  falsos positivos en los 25 ejemplos**. *(Subir la precisión de impresión del SVG lo quitaría de
  raíz, pero movería TODOS los goldens SVG y todo `docs/img` por 0.075 pt invisibles — no se hizo.)*

**Alcance declarado:** solo arcos y elipses, que es donde vivió el bug. **No** cubre texto ni
tramado (los dos pendientes de `PENDIENTES.md`), a propósito: una compuerta que promete más de
lo que mide es peor que ninguna. Coste: la red completa sigue en ~3 s.

### Cerrado en la sesión del 2026-07-27 (bis) — marcadores paramétricos y `place` sobre elipse

Tres cosas de `orbita_polar`, la figura que motivó todo el trabajo de arcos de esta sesión.

**1. Las órbitas no eran concéntricas con la Tierra.** `rotate` gira el plano entero, así que
con el centro en `{0 earth_y}` el propio centro se desplazaba: las dos elipses quedaban
descentradas ~2.6 mm hacia lados opuestos (centros en x = 166.41 y 173.75 con la Tierra en
170.08). Se lleva el origen al centro con `translate 0 earth_y` y las elipses se colocan en
`{0 0}`. Ahora ambas comparten centro exacto con el globo.

**2. `marker_at`: marcadores en posiciones PARAMÉTRICAS de `arc`/`ellipse`/`circle`.** Resuelve
«flechas de sentido sobre la órbita». La maquinaria ya existía y solo estaba atada a los
extremos: `emitArcMarkers` calcula `centro + (rx·cosθ, ry·sinθ)` con la tangente paramétrica
correcta —y esta misma sesión se le arregló el `rx≠ry`—, pero solo se le llamaba con `from`/`to`.
Además `ellipse` y `circle` no admitían marcador alguno (§4.5 lo decía: «esperan una figura que
los pida»; ya la hay).

Los ángulos van en **grados**, el mismo espacio que `from`/`to` de la primitiva. Se descartó
`t ∈ [0,1]`: `point_at`/`sample` lo recorren por LONGITUD DE ARCO, y tener dos parametrizaciones
en un mismo comando confunde. ⚠️ El costo aceptado: en una elipse los ángulos paramétricos no
quedan equiespaciados, así que repartir marcadores «parejos» pedirá un `marker_count` por
longitud de arco cuando una figura lo pida. Con `marker_at` presente, `marker=` pasa a ser solo
la FORMA (si no, pedir una flecha a media órbita daría dos más en las puntas sin haberlas pedido).

**3. `place` sobre elipse, con `at=`: la struct COMPLETA sobre la órbita.** Resuelve «colocar el
satélite sin calcular la posición a mano».

🔎 **Se probó primero el marcador y NO sirve** —vale la pena registrarlo—: un marcador es
**monocromo por construcción** (recibe `marker_color`/`marker_fill` y estampa *una* forma), y el
satélite es un ícono de varios colores. Además `markerShapeFromStruct` solo extrae `GI_POLYLINE`
y `GI_POLYGON`, y `Satellite` está hecho de `rectangle` y `arc` → «marcador desconocido». Aunque
se arreglara la extracción, saldría aplastado a un color. El primitivo correcto es `place`, que
emite `g.structure()` y conserva todo.

`place` ya colocaba structs sobre un arco (el `ARCST` de V1), pero **solo circular**: `r` era un
único radio — exactamente la carencia que tenía `arc` (§4.5) hasta esta mañana. Se añadió
`rx`/`ry`, y `at=[…]` con los ángulos. Con `at` presente el locus **NO se dibuja**, siguiendo el
precedente del locus de path (que tampoco dibuja el path); el locus de línea y el de arco sí lo
dibujan, así que la regla ya estaba dividida.

🐛 **Bug encontrado de paso en `StructureArc`:** orientaba con `angf ± 90`, que es la tangente de
un **círculo**. Sobre una elipse deja la struct torcida. Ahora usa la tangente paramétrica real,
`atan2(dir·ry·cosθ, −dir·rx·sinθ)` (idéntica a la de `emitArcMarkers`). **Es la misma clase de
error que las normas de columna de la entrada anterior**: una fórmula válida solo en el caso
isótropo, aplicada al anisótropo. No se veía porque nadie había puesto una struct sobre una
elipse. Vale la pena buscar más casos de esta familia antes de que los encuentre una figura.

**Churn: CERO** (`ok=69`, atributos nuevos; ninguna salida existente se mueve).

**Pendiente en la figura:** ocultar la mitad trasera de la órbita. NO hace falta motor booleano
—órbita y globo son concéntricos, así que los cruces con el limbo salen de `|u·cosθ + v·sinθ|² = R²`
en forma cerrada—, pero el lenguaje **no tiene trigonometría**: no hay `sin`, `cos` ni `sqrt` en
el evaluador. O lo calcula el compilador, o el evaluador gana funciones matemáticas.

### Cerrado en la sesión del 2026-07-27 (ter) — `orbita_polar` terminada y EN EL CORPUS

La figura que motivó todo el trabajo de arcos queda cerrada, y con ella el `plan_orbita_polar`.

**1. Oclusión de la mitad trasera — cero compilador.** La entrada anterior cerró diciendo que
el lenguaje «no tiene trigonometría». Es falso: `sin`, `cos`, `tan`, `sqrt`, `abs`, `atan2`,
`exp`, `ln`, `mod` y `pi` llevan tiempo en `include/ast.h:137,228-243`. Con eso la oclusión se
resuelve **dentro del `.mg`**, sin tocar `bin/mg` y sin motor booleano: es profundidad, no
conjuntos en 2-D —una intersección de contornos no sabe qué mitad está detrás—, y con órbita y
globo concéntricos sale en forma cerrada. En el marco propio `P(t) = (a·cos t, b·sin t)` la
mitad lejana es `t ∈ (90°, 270°)`, y el cruce con el limbo sale de `|P(t)|² = R²`:

    a² + (b² − a²)·sin²t = R²   →   sin t = √((R² − a²)/(b² − a²))

Oculto = lejano ∩ dentro del disco = `t ∈ (180−tc, 180+tc)`. Con `a=3.4, b=6.2, R=5` la raíz da
`√½` y **`tc = 45°` exacto**. No hay `asin`, pero `atan2(s, √(1−s²))` lo expresa. Cada órbita
pasa de `ellipse` a `arc` con el barrido recortado.

📐 **Los cortes caen sobre el limbo por CONSTRUCCIÓN, no por ajuste**: el disco del mapa es un
`circle(1)` de `lib/mapa_p30_n55.mg` escalado por `scale=earth_radius`, o sea exactamente el
mismo `R` y el mismo centro que la ecuación. Verificado rasterizando a 1600 px: el trazo termina
dentro del ancho de línea del limbo, sin muñón.

**2. Cuál mitad va detrás es MODELADO, no geometría.** La 2-D admite las dos; hay que elegir y
**mirarlo**. Se eligieron opuestas —la de +15° esconde su izquierda, la de −15° su derecha— para
que se lean como dos planos que se cruzan y no como copias de uno solo. Al recortar el barrido
hay que reponer los `marker_at`: el de 180° caía en la zona oculta, así que queda **una** flecha
por órbita y en lados opuestos (`[360]` y `[180]`). `marker_at` no valida rango, solo evalúa
`cos`/`sin`, por eso 360 es legítimo dentro del barrido 225→495.

**3. Segundo satélite, a `at=[270]`.** Se pidió «abajo, mirando a Bolivia». Proyectando Bolivia
(lat −17, lon −65) en la ortográfica del mapa (vista lat 30, lon −55) cae en `(−0.83, −3.62)`
desde el centro del globo, o sea **−102.9°**; el punto `t=270` de esa órbita está a **−105°**.
Es además el extremo inferior del eje mayor, así que su tangente es horizontal y el satélite
queda acostado, en contrapunto al de arriba. Se compararon 215/240/250/270 sobre el render:
`250` se va 10° al suroeste y `240` monta sobre el limbo. La descartada interesante es `215`
—delante del globo, a la altura de Bolivia—, que exhibe que la mitad cercana pasa por DELANTE.

**4. La figura entra al corpus: `ok=72`** (24 ejemplos × 3 backends). Hasta hoy no la vigilaba
ninguna compuerta pese a ser el **único cliente** de `arc(rx, ry)`, `marker_at` y
`place(..., rx/ry, at=)`; y es el primer ejemplo con arcos elípticos **girados**, justo lo que
mira la invariante (c) de la Capa 3. Se le hizo `docs/img/orbita_polar.svg` (entra a `imgfail`)
y tarjeta 23 de la galería. Encabezado a la convención de 2026-07-23, y comentarios reescritos:
explican lo que hace la figura, sin arqueología de versiones anteriores ni referencias `§n`.
La limpieza se verificó **byte a byte** contra el render aprobado, y regenerar `docs/img`
entero no movió ninguno de los otros 25 SVG publicados.

**Churn: CERO en el motor** — no se tocó una línea de C++ en toda la entrada.

**Addendum (misma sesión) — `docs/referencia.md` descongelada.** Alejandro levantó el freno
en cuanto la figura cerró. Lo que se le añadió es lo que hoy quedó *usable*, no una lista de
cambios: **recortar un arco** por una condición geométrica calculada en el propio `.mg` (§4,
con la receta de la órbita y la nota de que esto NO es álgebra de trayectos: la oclusión es
profundidad); **`asin`/`acos` vía `atan2`** (§7); **arcos y elipses bajo transformación**, que
ahora dan la elipse girada correcta en los tres backends, y el aviso de que **`rotate` gira el
plano, no la figura** —con el `translate`-al-centro como receta— (§9); y los **tres mapas del
mundo de `lib/`**, que estaban sin documentar desde el 2026-07-24 (§12). Los cuatro fragmentos
nuevos se compilaron antes de escribirlos, para que la referencia no publique código que no
corre.

**Addendum 2 (misma sesión) — la órbita ahora sale de kilómetros.** Al revisar la figura
terminada apareció que **el rótulo no cuadraba con la geometría**: con la Tierra en 5 unidades
(6371 km), el semieje `b=6.2` corresponde a ~1500 km de altura, no a los 800 que decía el
letrero. Venía de la lámina de internet en que se inspira, y sobrevivió porque nadie lo
calculó — exactamente el defecto que MG existe para no tener.

Arreglado **declarando la física, no el dibujo**: `orbit_km = 800` y `earth_km = 6371` fijan
`axis_y = earth_radius*(earth_km+orbit_km)/earth_km`, el semieje menor sale de un
`plane_angle` explícito, y el rótulo se arma con `str(orbit_km)`. Ahora el número que
gobierna la geometría **es** el que se imprime: no pueden divergir.

📐 **La prueba de que la figura está calculada y no ilustrada**: la corrección fueron **dos
declaraciones**. `tc` pasó solo de 45° a 56.8° (el tramo oculto de 90° a 113.6°), y los dos
satélites, las flechas y el rótulo se recolocaron sin tocarlos. En la lámina original habría
sido volver a borrar a mano la mitad tapada.

⚠️ **Cambia la LECTURA, y se aceptó a sabiendas:** a 800 km la órbita está apenas 12.6% sobre
la superficie, así que abraza el globo y lo que asoma fuera del disco son dos gajos cerca de
los polos. La versión anterior comunicaba mejor «dos planos orbitales que se cruzan», pero
mentía en la altura. Se prefirió la honesta. La alternativa que no se tomó —exagerar la
escala **a propósito y declarándolo**, como hacen los libros— queda registrada aquí.

Único ajuste a ojo de toda la sesión: el rótulo se acercó de x=−3.5 a −2.9, porque al bajar la
órbita se le había quedado lejos.

### Cerrado en la sesión del 2026-07-27 (quater) — las dos decisiones de semántica anisótropa

Cierra `plan_anisotropia.md`, y con él el hilo entero abierto esta mañana. **Cero líneas de
C++**: lo que faltaba no era arreglar nada, era **elegir** y escribirlo. Se registran también
las opciones descartadas, que es la parte que no sobrevive sola.

**A. El radio de un arco en la ruta log de `plot`.** La ruta lineal envuelve el contenido en
una matriz; la log no puede (el log no es afín) y remapea punto por punto, así que el radio
—miembro del `Arc`, no punto del path— no se transforma. El mismo `circle(0.5)` medido en dos
marcos de idénticas proporciones daba elipse de 11:1 por la ruta lineal y círculo de 14.17 pt
por la log.

**Decidido: la ruta log mapea POSICIONES, no formas.** Los tamaños quedan en coordenadas de la
página. Lo que convenció no fue que sea lo que ya hacía, sino que es la **generalización de una
regla existente**: esa ruta ya dejaba intactos `line_width`, la tipografía, el radio de
`dot`/`marker` y `hatch_gap` —el propio código lo llama «invariante físico gratis»—, y el radio
de `circle`/`arc`/`ellipse` y el `width` de `polybar` no eran la excepción sino el mismo caso
sin enunciar. Enunciada así deja de ser un accidente y pasa a ser algo que se puede enseñar.

🔎 **Las dos descartadas, con su razón:**
- **Linealizar el radio en el centro** (dibujar la elipse de la derivada local del mapa log)
  daba consistencia entre las dos rutas —el argumento fuerte a su favor—, pero es exacta solo
  en el límite infinitesimal: bajo un logaritmo una circunferencia de datos no es ni círculo ni
  elipse, es un huevo asimétrico. Habría producido una figura que *parece* calculada sin
  estarlo, que es justo lo que este proyecto no hace.
- **Rechazarlo como error** encajaba con la tradición de la casa (38 pruebas negativas: aquí se
  falla fuerte y claro), pero bajo la regla elegida el resultado **sí** tiene significado —un
  círculo trazado sobre la hoja, en la posición que le toca—, así que la guarda pagaría el
  costo de prohibir sin el beneficio de resolver.

⚠️ El footgun queda y se asume: `circle(0.5)` mide distinto según el eje sea lineal o log.
**Avisa la documentación, no el compilador** (`especificacion_mg.md` §13.7 y
`docs/referencia.md` §11, esta última con el ejemplo compilado y verificado por render).

**B. La dirección «out» de las marcas de eje.** `px = uy, py = -ux` calcula la perpendicular en
**mundo** y `physOut` la usa en **dispositivo**; bajo `stretch` no son la misma.

**Decidido: perpendicular en el PAPEL**, y no como preferencia sino como corolario de algo ya
decidido: `tick_size`, el grosor y la tipografía de una marca ya son físicos. Una marca de eje
es **mobiliario** —un trazo legible que sale del eje—, no un vector con sentido en el espacio de
datos; una longitud física en dirección derivada del mundo es un híbrido sin dueño.

**Sin cambio de código, a propósito.** Para que muerda hacen falta DOS cosas a la vez:
`world_window … stretch=true` a nivel de documento —que ningún ejemplo usa; los tres que dicen
`stretch` lo hacen en `fit`, otro mecanismo— y un eje **diagonal**, que no existe. Cuando
aparezca la figura, el arreglo es calcular la perpendicular después de pasar a dispositivo.

📌 **Lo que queda vivo de `plan_anisotropia.md`** no es el inventario de bugs sino «La firma»
(los cuatro tics: radio por un solo factor, ±90 para una perpendicular, atan2 sobre una
columna, ángulo de mundo usado como de dispositivo) y «Cómo cazar más». Es el documento a leer
antes de meter geometría nueva.

### Cerrado en la sesión del 2026-07-27 (quinquies) — la puerta de entrada: galería bilingüe y READMEs

Trabajo de **atracción de usuarios**, que es la condición 4 del 1.0 («uso real por gente que no
es el autor»). No es marketing: la condición pide retroalimentación sobre **ergonomía y
nombres**, y esa es la única que el autor no puede darse a sí mismo —ya sabe cómo se llaman las
cosas—. Todo lo de esta entrada existe para bajar el costo de que alguien de fuera llegue,
compile una figura y opine.

**1. La galería ahora son DOS páginas**, `docs/galeria.html` (es) y `docs/gallery.html` (en),
generadas por el mismo `tools/galeria.py` y enlazadas entre sí; cada README apunta a la de su
idioma. El README ya venía en dos idiomas desde antes: la galería es la que de verdad se ve
primero, y estaba solo en español.

⚠️ **El inglés NO puede salir de los `.mg`.** Van comentados en español por política del
proyecto, y meterles un segundo encabezado los volvería ilegibles —además de romper la
convención de encabezado que publica la galería—. Las traducciones viven en una tabla `TRAD`
dentro del tool. **Un ejemplo sin traducir igual aparece**, en español y con aviso por stderr:
la regla de que un ejemplo nuevo salga solo pesa más que la uniformidad del idioma.

**2. El orden es ahora editorial, y ese era un bug de presentación real.** La página abría con
`quickstart` y las dos figuras más vistosas —`orbita_polar` y `gravitacion_orbita`— caían al
**pie**, en «Más ejemplos», porque nadie las había puesto en un grupo. Ahora abre con «Figuras
que se calculan solas» y los catálogos van al final. Lo que no se liste sigue cayendo al pie:
esa es la válvula que mantiene la propiedad de «aparece solo».

**3. Caja «Pruébalo» y aviso de beta en el encabezado.** Tres comandos —clonar, `make`,
compilar una figura— porque la tarjeta enseñaba el código y ahí se acababa el camino. El aviso
de beta está a propósito: baja el costo de las primeras roturas y ahuyenta a quien quiere algo
estable hoy, que no es el usuario que esta etapa necesita.

**4. Los READMEs decían «las 21 figuras de ejemplo» y son 23.** La cara pública, rancia, y
**nada la vigilaba** — la misma clase de bug que inventó `galfail`, un escalón más afuera. Se
quitó el número en vez de corregirlo: un número en prosa no tiene compuerta que lo cuide, y lo
que no puede envejecer no hay que vigilarlo.

**5. Sección «¿Por qué no TikZ o matplotlib?»** en ambos READMEs. Un usuario adopta una
herramienta cuando entiende qué se **niega** a hacer, y no lo decía ningún documento. Dice sin
adornos que si tu figura es una vista de un conjunto de datos uses matplotlib, y reconoce que
TikZ ya está instalado en todas partes y tiene una década de paquetes que MG no tendrá. La
ventaja que sí ofrece va medida, no adjetivada: **el corpus completo, 24 figuras, compila en
90 ms**.

**6. Canal de retroalimentación explícito** (el gestor de issues) en el punto que lo pedía: el
README ya decía «buscamos tu opinión» sin decir dónde. Con la nota de que un «no encontré cómo
hacer X» sirve tanto como un error — que es, literalmente, la evidencia que la condición 4
necesita recoger.

La compuerta `galfail` mira ahora **las dos** páginas (`galeria.py --check` compara ambas), sin
cambios en `test/run.sh` más allá de los comentarios y del texto del mensaje.

### Cerrado en la sesión del 2026-07-27 (sexies) — Windows: `mg.exe` cruzado con MinGW

Es el hueco que más usuarios cuesta y el que menos se puede tapar con documentación: en
Windows no hay compilador de sistema, así que o se reparte un `.exe` hecho o no hay usuarios.
Se cruza desde Linux con MinGW-w64 —como la versión de 1999— y **no hace falta una máquina
Windows para producirlo**, solo para probarlo.

🔎 **La auditoría de portabilidad salió mucho mejor de lo temido**, y conviene registrar por
qué, porque es mérito de decisiones viejas:
- **La fuente matemática va EMBEBIDA** (`g_lmmath_ttf` por memoria, `font_lmmath_eps.h` como
  texto): no se abre ningún archivo en tiempo de ejecución, que era el obstáculo grande.
- **Los tres backends abren con `"wb"`** (`EPSDisplay.cpp:187`, `SVGDisplay.cpp:195`, y
  libharu en `hpdf_streams.c:937`). En Windows el modo texto traduce `\n` a `\r\n`: habría
  corrompido el PDF en silencio. Ya estaba bien.
- **Cero POSIX en el código propio**: ni `unistd.h`, ni `dirent`, ni `getopt`, ni `fork`.
- `libharu` es C portable y va vendorizado; solo `zlib` es externa (`libz-mingw-w64-dev`).

Tres cambios, todos chicos:

**1. `src/lexer.l` gana `nounistd never-interactive`.** El único `#include <unistd.h>` del
árbol lo ponía flex. El lexer nunca lee de una terminal —siempre de un `.mg`—, así que la
prueba de interactividad no hace falta en ninguna plataforma. Verificado antes de tocarlo que
el `lexv3.cpp` committeado sale de este mismo flex 2.6.4 (el diff eran solo los `#line`).

**2. `Makefile`: `make CROSS=x86_64-w64-mingw32` → `bin/mg.exe`.** Fija CXX/CC/AR con el
prefijo, añade el sufijo `.exe` a los targets y enlaza **estático**
(`-static -static-libgcc -static-libstdc++`): el `.exe` tiene que correr recién
descomprimido, sin DLLs de gcc al lado. El build nativo no cambia (`EXE` vacío).

**3. `include` junto al `.exe`** (`parserv3.cpp`, `exeDir`, bajo `#ifdef _WIN32`). En Unix la
biblioteca §15 vive en una ruta horneada con `-DMG_LIBDIR`; en Windows no hay `make install`
ni `/usr/local`, el reparto es un `.zip` que el usuario descomprime donde quiera. Se añade
`<dir del .exe>/lib/` como último candidato, y de paso se reconocen `C:\…` y `\\servidor`
como rutas absolutas. Fuera de Windows no se compila ni una línea de esto, así que el golden
no se entera (`ok=72`).

**4. `.github/workflows/release.yml`** — no había CI de ninguna clase. Con una etiqueta `v*`
compila Linux, macOS y Windows, y publica los tres paquetes con `lib/`, los ejemplos y la
referencia dentro.

⚠️ **Lo importante del workflow no es que compile, es que EJECUTA el `.exe`.** El binario
cruzado no se corre en la máquina que lo produce, así que hay un trabajo `smoke-windows` en
`windows-latest` que lo desempaca y dibuja en SVG, PDF y EPS; comprueba que el PDF siga
empezando con `%PDF` (si Windows hubiera traducido saltos de línea, no lo haría) y compila un
`.mg` con **`include "satellite.mg"` sin ruta**, que es el único camino de código exclusivo
de Windows y el único que no se puede probar en otra plataforma. Publicar un binario que
nadie ejecutó sería justo el tipo de hueco que este proyecto cierra con compuertas.

📌 En Linux `test/run.sh capture` **bloquea** el release (cinco de las seis compuertas: todas
menos el golden por bytes, que necesita una red que no está en git). En macOS es informativo
a propósito: una diferencia de último dígito en `libm` movería los renders publicados sin que
nada esté roto.

**Addendum (misma sesión) — el `.exe` compilado y EJECUTADO de verdad.** Alejandro instaló el
toolchain, así que el build cruzado dejó de ser teoría. Cuatro hallazgos, tres arreglados aquí:

🐛 **`M_PI` no existe en MinGW.** `matrix.h:23` (`constexpr double deg2rad = M_PI / 180`) no
compila: `M_PI` no es de C++ estándar, glibc la da siempre y MinGW solo con
`_USE_MATH_DEFINES` definida **antes** de `<cmath>`. Va en `CPPFLAGS`, no en un header, porque
tiene que llegar antes que cualquier inclusión. Inocua fuera de Windows.

🐛 **Los objetos del cruce no pueden compartir `obj/` con los del build nativo.** Alternar
`make` y `make CROSS=…` dejaba objetos ELF que el `ld` de MinGW no lee, y el error que salía
—«undefined reference to kExtraTextGlyphs»— no dice nada de eso: parece un símbolo perdido.
El cruce usa ahora `obj-win/`, y `clean` borra los dos.

📏 **`-s` al enlazar: 15.6 MB → 1.9 MB.** El `.exe` se descarga, no se depura.

🧹 **Cinco warnings que clang no da y g++ sí** (`-Wmisleading-indentation` ×2,
`-Wsign-compare` ×3). Se arreglaron para conservar el «compilación limpia» del Code style
ahora que hay dos toolchains: dos `if` que compartían renglón, y tres comparaciones de un
`int` con `string::npos` que funcionaban por la truncación a −1 y ahora lo dicen con un cast
explícito. Cero cambio de salida (`ok=72`).

📐 **Y la medición que no se podía hacer de otro modo: la salida de Windows contra la de
Linux, byte a byte** (24 ejemplos × 3 formatos, el `.exe` corriendo bajo wine, normalizando el
`%%Title` del EPS igual que el harness):

    idénticos 68 / 72   ·   difieren 4   ·   errores 0

**Los 24 SVG y los 24 EPS son idénticos.** Difieren **cuatro PDF**, y los cuatro por lo mismo:
la cadena `0.000000000000000061232` (Linux) contra `0.00000000000000006123` (Windows). Es
`cos(90°)` —el cero numérico de `PDFDisplay::deviceRotate`, `PDFDisplay.cpp:736`— y los cuatro
archivos son justamente los que rotan un rótulo de eje 90°. La diferencia no es nuestra: la
pone `HPDF_FToA` (`hpdf_utils.c:182`), que deriva el número de decimales de un `log10()` y
emite los dígitos con `modff`, todo en **float**, así que hereda la libm de la plataforma
—glibc da 21 decimales, msvcrt 20—.

✅ **Verificado también el único código exclusivo de Windows**, `exeDir()`: con un `.mg` de
biblioteca que existe **solo** junto al `.exe` (no en `/usr/local`, para que wine no lo
resolviera por el camino de Unix y diera un falso positivo), invocado desde otro directorio de
trabajo. Resuelve.

**Addendum 2 (misma sesión) — cerrada la última diferencia: 72/72.** Se redondea a cero el
coseno de un giro recto en `PDFDisplay::deviceRotate`. **No es cosmética y conviene entender
por qué:** la matriz exacta de un cuarto de vuelta es `0 1 -1 0`, y `cos(pi/2) = 6.123e-17` es
el error de punto flotante — redondearlo **acerca** al valor verdadero, no se aleja de él. El
umbral (1e-12) es holgado: los ceros de verdad quedan a ~1e-16 y un giro de 1e-10 grados no
existe en ninguna figura.

Movió exactamente los cuatro goldens previstos (`fig1`, `fig_polybar`, `franck_condon`,
`quickstart`, todos en PDF: son los que rotan un rótulo de eje 90°), sin un solo cambio
visible. Re-medido después:

    Windows vs Linux, 24 ejemplos × 3 formatos:  idénticos 72 / 72

📌 **Y se vuelve invariante, no anécdota.** El workflow gana un paso que compila el corpus con
`mg.exe` sobre Windows y lo compara byte a byte contra la salida de Linux del mismo commit.
Una medición que nadie vuelve a hacer se pudre —es la lección que ya habían enseñado
`docs/img` y la galería—, y esta en particular es de las que se rompen en silencio: cualquier
`printf` que herede la libm de la plataforma reintroduce la divergencia sin mover un solo
golden, porque el golden se genera **en una sola** plataforma.

🔎 Detalle de implementación que importa: las salidas de referencia se escriben con una ruta
**relativa idéntica** en las dos plataformas. El EPS lleva su ruta de salida dentro
(`%%Title`), así que compararlas exige o normalizar —lo que hace `test/run.sh`— o, más simple,
pedirle a los dos la misma ruta.

### Cerrado en la sesión del 2026-07-27 (septies) — fuera el front-end V1: `main` es solo V3

Pregunta de Alejandro: ¿está cerrado el traductor, para poder borrar `Parser.cpp` y el lexer
viejo? Sí, y el borrado destapó de paso una red de pruebas podrida.

**El traductor está cerrado** (`tools/mg1to2.py`, `ok=14`) y **no depende del front-end V1 en
tiempo de ejecución**: es Python, lee los `.mg` de V1 directamente. `Parser.cpp` y `mgpp.l`
servían de **referencia de la semántica V1** —la aridad exacta de cada comando de dos letras—,
y esa referencia sigue viva en la rama: `git show v1-legacy:src/Parser.cpp`.

Borrados de `main`: `src/Parser.cpp`, `src/mgpp.l`, `include/Parser.h`, `include/MGLexer.h`,
`include/mgpp_tab.h`. Ninguno se compilaba desde el cutover —estaban en `SRCS` del Makefile
pero fuera de `V3_ENGINE_OBJS`, o sea que la lista *decía* que se construían y no era cierto,
que es peor que no estar—. Con ellos se fue **`include/font_cmmi.h`**, 1339 líneas de fuente
Type42 empotrada, **huérfano** desde la migración a LM Math del 2026-07-20: no lo incluía
nadie (`cmmiUnicode()` es otra cosa, vive en `text_parser.h` y sí se usa). Build limpio y
`ok=72` sin mover un byte.

🔎 **Y el hallazgo lateral, que vale más que el borrado: `test/golden_translator` llevaba SEIS
DÍAS rancia.** `bash test/run_translator.sh check` daba `ok=9 fail=5`. Ninguno era un fallo del
traductor —que no se ha tocado—: los cinco eran cambios **intencionales del motor** que nadie
había bendecido ahí, porque esa red se genera con «traductor + `bin/mg`» y la mueve cualquier
cambio del compilador:
- `fig2-3` y `primitives`: **toda** línea distinta era un arco. La bandera *large-arc* de un
  arco de 180° cambió con la reconstrucción de arcos de hoy; en 180° la elección es ambigua
  (las dos mitades miden lo mismo) y el dibujo es idéntico.
- `fig6-1` y `fig4-10`: un `<text>` con **un espacio suelto** que el golden traía y la salida
  de hoy ya no emite — lo quitó `plan_text_space`. Mejora, no regresión.
- `fig6-10`: idéntico ya, fallaba por arrastre de la captura vieja.

📌 **La causa raíz es estructural: `test/run.sh` no corre el harness del traductor**, así que no
existe el reflejo de re-bendecirlo. Es exactamente la lección de `docs/img` y de la galería, un
escalón más afuera. Queda documentado en `CLAUDE.md` («Build and test») como paso obligatorio
tras tocar el motor. **Si se repite, la respuesta es una séptima compuerta**, no otra nota.

**Addendum 3 (misma sesión) — la primera corrida de CI: el proyecto NO compilaba en macOS.**
La corrida en seco del workflow (`workflow_dispatch`, que valida sin publicar) dio Linux ✓ y
el cruce a Windows ✓, y **macOS falló al enlazar**: `ld: unknown options: --gc-sections`. El
`ld` de Apple no conoce esa opción de GNU ld —allí se llama `-dead_strip`—, así que
`LDFLAGS` se elige ahora por `uname -s`.

📌 **Es un defecto viejo que nadie podía ver**: `-Wl,--gc-sections` lleva en el Makefile desde
antes de esta sesión, y el proyecto nunca se había compilado en un Mac. El README ofrecía
macOS y no era cierto. La primera corrida de CI se pagó sola.

**Addendum 4 (misma sesión) — macOS pasa a BLOQUEAR, y se le mide la salida.** Alejandro
mencionó que ya no tiene la MacBook, y eso invierte una decisión del workflow: las pruebas de
macOS estaban como **informativas** (`continue-on-error`), razonando que una diferencia de
último dígito en `libm` movería los renders publicados sin que nada estuviera roto. Con un Mac
a la mano era lo prudente —si algo se veía raro, se miraba—. **Sin Mac es al revés: ese paso es
el único ojo que queda sobre la plataforma, y estaba sin poder decir que no.**

Dos cambios, y el segundo desactiva el miedo que justificaba el primero:
1. `test/run.sh capture` **bloquea en las dos plataformas nativas**, no solo en Linux.
2. **`smoke-macos`**, espejo de `smoke-windows`: desempaca el paquete, dibuja el corpus con el
   binario que se va a publicar y **exige que la salida sea idéntica byte a byte a la de
   Linux**. Si lo es —como resultó con Windows, 72/72—, no hay diferencias de `libm` que temer
   y bloquear es gratis. Si no lo es, eso es justo lo que hay que saber sin un Mac: que un
   usuario de Mac obtiene archivos distintos de los de la galería publicada.

⚠️ Puede fallar en la próxima corrida, y **si falla es un hallazgo, no un accidente**.
No se prueba ahí el `include` sin ruta: el rescate «biblioteca junto al ejecutable» es código
`#ifdef _WIN32`, y en Unix la ruta la hornea `-DMG_LIBDIR`.

📌 Anotado sin resolver: `macos-latest` es **arm64**, así que el paquete sirve a Apple Silicon
y no a los Mac Intel. Se dice en la tabla de la página de descarga; añadir un segundo binario
x86_64 espera a que alguien lo pida.

**Addendum 5 (misma sesión) — el primer CI en un Mac: 24 fallos falsos por el `wc` de BSD.**
Con el enlace ya arreglado, macOS compiló y **falló en las pruebas**: `c3fail=24`. No era el
compilador. El mensaje traía la pista completa:

    C3FAIL quickstart (texto EPS/SVG/PDF = 18/      18/18: un backend omite texto)

Los tres conteos son **iguales** —18, 18 y 18—, pero el de SVG viene con espacios delante. El
`wc -l` de BSD (macOS) **rellena a la izquierda** y el de GNU no, y la invariante compara
*cadenas*: `"18" != "      18"`. Se arregla con un `tr -d ' '`.

📌 **Lo que sí dice esa corrida, y es la buena noticia: `imgfail: 0` en macOS.** O sea que los
renders publicados en `docs/img` salieron **byte a byte idénticos** compilados en un Mac. El
miedo que motivó poner esas pruebas como informativas —que `libm` moviera el último dígito—
queda desmentido antes incluso de que corra `smoke-macos`.

🧹 **Y los cuatro avisos de la corrida**, ninguno de código propio: tres «Node.js 20 is
deprecated» de `actions/checkout@v4` y uno de `brew`. Se subieron las acciones a sus mayores
vigentes (checkout v5, upload-artifact v7, download-artifact v8, gh-release v3) y **se eliminó
el `brew install flex`**: macOS ya trae flex y `src/lexv3.cpp` va committeado, así que ese paso
solo aportaba el aviso. Aparte, `HARU_CFLAGS` gana `-Wno-deprecated-declarations`: libharu es
código vendorizado que no mantenemos y suelta 11 avisos de `sprintf` en clang; 11 líneas de
ruido ajeno tapan un aviso propio cuando aparezca.

**Addendum 6 (misma sesión) — la MISMA lección por tercera vez, y ahora en un solo sitio.**
`smoke-macos` dio **71 de 72** y el diagnóstico recién añadido dijo exactamente qué:

    Linux:  [-28.3465  6.88426e-15  -5.50741e-15  -8.85827  170.079 124.016]
    macOS:  [-28.3465  6.62074e-15  -5.87255e-15  -8.85827  170.079 124.016]

Los dos números que difieren son **ceros numéricos** junto a valores de 28: es la matriz de
`rpstest`, el único ejemplo con **rotación acumulada** (`repeat(..., transform=rotate(60))`
compuesto hasta 180°), donde los términos fuera de la diagonal deberían ser 0 exacto. Cada
`libm` deja un residuo distinto y `%g` lo imprime con seis cifras.

Es la tercera aparición del mismo fenómeno en el día —`cos(90°)` en el PDF, y antes la
familia entera de `plan_anisotropia`—, así que en vez de un tercer parche ad-hoc se puso
**`snap_zero(v, ref)` en `include/matrix.h`**, con la explicación completa en un solo lugar, y
lo usan los dos sitios: `PDFDisplay::deviceRotate` (referencia 1, porque `c` y `s` viven en
[-1,1]) y la emisión del arco en `EPSDisplay` (referencia = la escala de la matriz, la misma
`s` que ya usaba la prueba `plain` de ahí arriba). El umbral es **relativo**, no absoluto: en
coordenadas de dispositivo un 1e-9 legítimo existe.

Movió un solo golden —`rpstest.eps`, que ahora emite el `[-28.3465 0 0 -8.85827 …]` que
corresponde a media vuelta— y **nada más**. Re-medido después del cambio:

    Windows vs Linux:  idénticos 72 / 72

📌 Con esto las **tres** plataformas deberían coincidir byte a byte. Lo dirá la corrida, que es
precisamente el punto de tener la compuerta.

### Cerrado en la sesión del 2026-07-27 (octies) — la punta de la flecha, y dos bugs que destapó

Alejandro vio que la flecha gorda de rotación de `orbita_polar` salía **chata** y supuso que era
el ancla. No lo era —el ancla está en la punta, verificado en los bytes del SVG: el marcador
arranca exactamente en el extremo del arco—. Eran **tres defectos encadenados**, ninguno visible
a 0.2 pt y los tres obvios a 2 pt:

🐛 **1. Un lazo dibujado como camino ABIERTO.** El contorno de la flecha empieza y termina en
(0,0) (`markers.h`), pero los tres backends emitían `moveto`/`lineto` + `stroke` **sin cerrar**.
Donde debía haber una unión había **dos tapas planas enfrentadas**: una muesca, no un vértice.
Se cierra cuando el último punto repite el primero (`markerSubpathIsLoop`), y de paso mejora
`square`, `diamond` y `triangle`, que tenían la misma muesca escondida bajo su relleno. En SVG
la forma cerrada es `<polygon>` con `fill="none"`, no `<polyline>`.

🐛 **2. Los tres formatos NO dibujaban el mismo marcador, y llevaba así desde siempre.** El
`stroke-miterlimit` por default es **4 en SVG** y **10 en PostScript y PDF**. Esta flecha pide
**5.1** en la punta (1/sen 11.3°) y **6.25** en las lengüetas (1/sen 9.2°), o sea que caía
justo entre los dos defaults: SVG biselaba todo y EPS/PDF afilaban todo. Comprobado renderizando
el EPS con Ghostscript: con 10 a las lengüetas les salen **púas**. Los tres fijan ahora **5.5**,
elegido para caer entre ambas necesidades: punta en punta, lengüetas biseladas. Verificado a
500 % en los tres backends (rsvg, gs, pdftoppm).

📌 **La lección repetida:** un default heredado no es una decisión. Mientras los tres backends
usaran el suyo, la salida dependía del formato sin que nadie lo hubiera elegido.

**Y la figura, con toques de Alejandro:** órbitas `dash="dashed"` a 0.4 pt y eje en gris a 0.4.
El dash no es decorativo — `gravitacion_orbita` **ya dibuja su órbita punteada**, así que las
dos figuras comparten vocabulario: una órbita es un lugar geométrico, no un objeto. Se descartó
teñirlas de verde: en la otra figura el verde **significa velocidad** y el rojo fuerza, y
reusarlo aquí como adorno costaba esa consistencia. ⚠️ Se recomendó 0.4 pt y **no** `line_width=0`
(el hairline de `gravitacion_orbita`): 0 significa «lo más delgado que el dispositivo pueda», y
en una filmadora a 2400 dpi eso puede desaparecer.

### Cerrado en la sesión del 2026-07-27 (novies) — `limb` opcional, y la raya que cruzaba el globo

Dos cosas del generador de mapas, las dos destapadas por Alejandro afinando `orbita_polar`.

**1. `limb` es ahora un parámetro, y va en el GENERADOR.** Alejandro quería el limbo opcional y
lo había logrado metiéndolo dentro del `if grid` de `mapa_p30_n55.mg`. Tres objeciones, ninguna
estética: (a) el limbo **no es parte de la retícula** —acoplarlos borra dos combinaciones
legítimas, «mapa con limbo sin retícula», que es justo lo que esta figura tenía, y su recíproca—;
(b) solo se editó **uno** de los tres mapas, así que `Mapa(grid=false)` y `PolarMap(grid=false)`
dejaron de significar lo mismo; y (c) es un archivo **GENERADO**: el cambio moría en la siguiente
regeneración. Ahora `geo2mg.py` emite `struct X(grid=true, limb=true, …)` en sus dos modos, y
`orbita_polar` pide `limb=false`, que documenta la intención donde se lee. Churn cero:
`gravitacion_orbita` invoca `PolarMap` sin argumentos y su salida es byte-idéntica.

⚠️ Detalle del modo line-art: ahí el limbo se dibuja ANTES de las costas y las sentencias
`color "black"`/`line_width 0.8` que lo preceden también gobiernan lo que sigue. Meter las tres
en el `if` habría dejado las costas sin color con `limb=false`; solo entra el `circle(1)`.

🐛 **2. Una raya recta atravesando el globo, de borde a borde.** Con `grid=true` aparecía una
polilínea de **2 puntos** cruzando el disco. Reproduciendo el pipeline con pyproj/shapely línea
por línea, el culpable resultó ser **el paralelo de latitud −lat₀: el único que pasa por el
ANTÍPODA de la vista**. Y en AEQD el antípoda no es un punto, **es todo el círculo de radio πR**:
entre dos muestras consecutivas —lon +124 y +126 en la vista lat 30— la línea **salta 39 865 km**
de un borde al opuesto, y el segmento recto que las une cruza el disco visible. El recorte lo deja
en una cuerda de dos puntos.

Sistemático, no accidental: pasaba en la vista lat 30 (paralelo −30) y en la lat 0 (el ecuador);
la polar se salva porque sus meridianos **terminan** en el antípoda en vez de atravesarlo.

📌 **Y el arreglo ya estaba escrito: `partir_saltos()` existía en el archivo desde siempre y NO
SE LLAMABA DESDE NINGÚN LADO.** Código muerto que hacía exactamente esto —cortar donde hay un
salto mayor a 1500 km—. Conectado al bucle de la retícula, antes del recorte. Verificado:
17 piezas en lat 30, 11 en lat 0, ninguna degenerada; la polar no se mueve.

### Cerrado en la sesión del 2026-07-27 (decies) — el primer release con binarios

`v3.0.0-beta` publicado: `mg.exe` para Windows, `.tar.gz` para Linux y macOS, cada paquete con
`lib/`, los ejemplos y la referencia dentro. Es la primera vez que probar MetaGráfica **no
exige compilar**, que era el filtro que se llevaba por delante a casi todo el que llegaba de la
galería. El workflow corrió los seis trabajos en verde, incluido el que nunca se había
ejecutado (`publicar`), y los permisos alcanzaron: el bloque `permissions: contents: write` del
workflow **sobrescribe** el default de solo lectura del repositorio (verificado por API:
`default_workflow_permissions: "read"`).

📌 **Lo que confirmó la corrida sobre la etiqueta, y es el dato que vale:** los mismos **72
archivos idénticos byte a byte en Linux, Windows y macOS**, dicho por un Windows y un Mac
reales, no por la máquina de desarrollo.

🔎 **Y una lección que no es de código: la bandera `prerelease` degradaba justo lo que queremos
que la gente descargue.** Al marcar `v3.0.0-beta` como pre-release, GitHub movió el título
«Latest» al release de 2024 —que **no tiene un solo adjunto** y cuyas propias notas dicen «this
version is still beta»—, o sea que la portada mandaba a un tarball de código de hace dos años.
La bandera significa «existe una versión estable, usa esa»; como no existe, solo hacía daño. Se
invirtió: el nuevo es Latest y el viejo queda marcado como lo que siempre dijo ser.

Las notas del release se reescribieron con el mismo criterio. Decían «la gramática todavía
puede cambiar, y cambia cuando una figura nueva lo pide» —una advertencia que espanta y que
además era inexacta: lo de esta versión fueron **adiciones** con su hueco ya en la
especificación (`limb=`, `marker_at`, `arc(rx,ry)`, `place(rx/ry, at=)`), no cambios de
gramática; el último renombre real fue el `title`→`label` del 2026-07-16—. Ahora dicen **qué**
está en beta (los nombres, no la salida), que los nombres viejos fallan ruidosamente y nunca en
silencio, y que la salida está medida en tres plataformas. La misma información, pero como
argumento en vez de como aviso.

### Cerrado en la sesión del 2026-07-28 — la referencia inglesa, y una compuerta para lo que no se regenera

`docs/reference.md` llevaba **88 líneas de atraso en 5 commits** —del 24 al 27 de julio—, y lo que
le faltaba era, con precisión incómoda, **lo más nuevo**: `marker_at`, `arc(rx, ry)` y el recorte
de arcos, `asin`/`acos` vía `atan2`, arcos bajo transformación con el aviso de que `rotate` gira
el plano, la regla de la ruta log, y los tres mapas de `lib/` con `limb`. O sea justo lo que
querría leer alguien que llega de fuera — que es para lo que existe esa traducción. Los seis
bloques quedaron portados, con sus fragmentos de código verificados igual que los del español.

📌 **Y la causa es la cuarta instancia del mismo patrón en dos días.** `docs/img`, la galería, el
conteo de ejemplos del README y los goldens del traductor se pudrieron todos por lo mismo: salida
derivada que nadie vigila. La referencia inglesa es eso, con un agravante — **no se puede
regenerar**: traducir es trabajo humano, así que no admite una compuerta al estilo `galfail`, que
compara contra lo que el generador produciría hoy.

**Séptima compuerta (`trfail`): se vigila la PROCEDENCIA, no el contenido.** `reference.md` lleva
grabado al final, en un comentario HTML, el `git hash-object` del `referencia.md` del que se
tradujo; la compuerta comprueba que siga siendo el vigente. No sabe si la traducción es buena
—nada automático puede saberlo—, sabe si es **vieja**, que era exactamente lo que nadie notaba.
Cuando falla imprime las tres cosas útiles: que está rancia, el `git diff <hash> -- docs/referencia.md`
que enseña lo que falta traducir, y la línea con la que sellar al terminar.

⚠️ **Se re-sella A MANO, y es deliberado.** Si sellara `capture` o `images`, sellar sería un
efecto colateral de otro comando y volveríamos al punto de partida. Sellar tiene que significar
«ya traduje». Es la misma razón por la que `capture` no toca `docs/img`.

Verificada como las anteriores: se le metió un cambio al español y la cazó (`trfail=1`) con las
otras seis en cero; revertido, vuelve a `trfail=0`. Corre en `check` y en `capture`, así que
también bloquea un release con la referencia inglesa atrasada.

### Cerrado en la sesión del 2026-07-28 (bis) — la condición 4 dio su primer dato, y no fue un bug

Alejandro le pasó a un modelo la **referencia del lenguaje** y una imagen (`geo/infra.png`, el
espectro electromagnético de su curso de Percepción Remota) y le pidió la figura, **sin manera
de ejecutar `mg`**. El resultado, `geo/espectro.mg`, compila a la primera y se parece bastante:
`display_size`/`world_window`, `rectangle` por dos esquinas, `fill` con hex, `text` con
`align`/`valign`/`color`, matemáticas `$10^2$`, subtrayectos con `;` y hasta `/n` para partir
renglón. Todo eso se lee de la referencia y se aplicó a ciegas.

Lo valioso no es el parecido: son **las dos cosas que su intento reveló, y que el autor no podía
ver**.

🔎 **1. Descubribilidad — cómo se le pone una flecha a una línea.** Escribió esto:

    polyline { 63 90  68 90 }
    marker(shape="arrow", marker_orient=0) { 68 90 }

Dos primitivas y la coordenada repetida a mano, cuando lo idiomático —y lo que hace **todo** el
corpus— es `polyline(marker_end="arrow") { 63 90  68 90 }`. **No lo encontró porque la referencia
no lo decía:** `marker_end` aparecía **una sola vez**, de pasada, dentro del párrafo de
`marker_at`, y nunca como *la* manera de ponerle una punta a una línea, que es lo más común que
alguien va a querer. Un lector competente con solo la referencia **no puede descubrirlo**.

Arreglado el mismo día en los dos idiomas: bloque propio junto a las formas de `marker`, con los
cuatro modos compilados antes de escribirlos, tabla de los ocho atributos, y el punto que lo
justifica —la flecha **se orienta sola** a la tangente, así que estampar un marcador suelto
obliga a repetir la coordenada y calcular el ángulo a mano—.

📌 **Esto es exactamente lo que la condición 4 existe para recoger.** No es un bug: ninguna
compuerta podía verlo, y el autor tampoco, porque ya sabe que `marker_end` existe. Hizo falta
alguien de fuera intentando una figura.

🎨 **2. Capacidad — MG no tiene gradientes.** La banda del espectro **es** un gradiente continuo,
y el modelo lo aproximó con franjas planas porque es lo único que el lenguaje permite. Ausencia
notoria (cualquier sistema 2-D los tiene) que nadie había pedido hasta ahora. Abierto
`plan_gradientes.md`, con la viabilidad ya verificada por backend — y con un hallazgo que
condiciona el diseño: **libharu solo implementa el sombreado tipo 4** (malla de triángulos), así
que el lineal sale por ahí pero el **radial no**, y se difiere por eso y no por gusto.

### Cerrado en la sesión del 2026-07-28 (ter) — el segundo dato de la condición 4, y el aviso de lienzo en blanco

Segundo experimento del mismo día y el más informativo de los dos, porque el dato salió de una
**equivocación**. Alejandro le pidió la misma clase de trabajo a otro modelo —una figura desde
una imagen, en chat, sin poder ejecutar `mg`— pero le pasó por error **`docs/bitacora.md` en
lugar de la referencia**. Se conservan los tres archivos en `Dropbox/metagrafica/`:
`fig2-3-flash.mg` (con la referencia), `fig-flash-bitacora.mg` (con la bitácora) y `test2-3.mg`
(la corrección a mano del segundo).

🔑 **El hallazgo: con la referencia eligió la herramienta EQUIVOCADA; con la bitácora, la
correcta.** El intento con la referencia levantó los ejes a mano sobre `world_window` —`grid()`,
dos `axis()`, dos `numbers()`, una struct de círculo por marcador—. El intento con la bitácora
fue directo a `plot(x=…, y=…) { xaxis … yaxis … }`, que es exactamente para lo que existe. Los
dos fallaron al compilar, pero **el segundo falló por sintaxis y el primero por diseño**: sus
errores de sintaxis se arreglan en cinco minutos y debajo queda una figura ilegible.

Por qué: `world_window 0 1 0 6` en un `display_size 12 8`. El motor es isométrico, la escala es
`min(12/1, 8/6) = 1.33 cm/unidad`, y el eje x entero ocupa **1.33 cm de los 12**. Los datos caen
DENTRO de la ventana —el tropiezo nº 1 de §14 no aplica— y aun así no se ve nada útil. Encima
`circle(0.007)` en unidades de mundo da un radio de 0.26 pt: los marcadores están en el SVG y son
invisibles.

La referencia describía las dos piezas por separado (la isometría en §2, `plot` en §11) y en
ningún sitio decía **cuándo usar cuál**. La bitácora no describe ninguna, pero está llena de
sesiones que cuentan por qué se construyó `plot`, y de ahí salió la elección correcta. La
lección no es que la bitácora sea mejor documento —no lo es, ni sirve para escribir figuras—:
es que **una referencia puede tener todos los hechos y ninguna regla de decisión**, y quien la
lee no puede inventarla. Añadida como tal en §2 de los dos idiomas (🔑 «de ahí sale la regla
para elegir herramienta»), más el caso hermano en §14, `smooth(&p)` en §10 (existía en el
motor, no en el documento) y el aviso de que el locus de `place` no admite `&path`.

⚠️ **Y un fallo silencioso que ninguna de las siete compuertas podía ver.** Al corregir el
intento de la bitácora apareció esto: `plot(x=(0,1), y=(0,6), box=(2, 1.5, 15, 9.5))` **sin
declarar `world_window`** compila con código 0, escribe un SVG válido y **sale en blanco**.
`box=` va en unidades de MUNDO y la ventana default es el cuadrado unitario, así que la caja
entera cae fuera. No hay nada a lo que agarrarse: ni error, ni aviso, ni diferencia observable
respecto de un bug del motor.

Cerrado con un **aviso no fatal** (`Aviso: la figura sale EN BLANCO…`, con el lienzo y el dibujo
en cm y la ventana vigente). Tres decisiones que vale la pena registrar:

1. **Se mide en coordenadas de DISPOSITIVO, no de mundo.** `Display` acumula una caja de
   cobertura alimentada por `inkPoint()` —`mt.transform` más el registro—, que los tres backends
   usan en lugar de `mt.transform` justo donde nace una coordenada que se va a pintar. Los
   backends también transforman **vectores de dirección** (la tangente de un marcador, el versor
   con que `text` deduce el giro): ésos siguen con `mt.transform` a secas, porque no son puntos
   de la página y arrastrarían la caja hacia el origen. Medir en dispositivo es lo que hace el
   diagnóstico exacto bajo `transform`, structs y el `box` de un `plot`, que en mundo no se ven.
2. **Se avisa solo cuando la caja NO TOCA la página.** Es la condición segura: sin intersección,
   nada visible se pintó, y no hay falsos positivos. Al revés no vale, y esos casos se callan a
   propósito — en un aviso, un falso negativo cuesta mucho menos que enseñar a ignorarlo.
   Salirse en parte por un borde es corriente y a menudo deliberado.
3. **No se avisa cuando no hubo tinta ninguna.** `examples/curvas3.mg` es biblioteca de datos,
   compila en blanco y está en el corpus. «No dibujé nada» es una decisión; «dibujé fuera del
   papel» es un accidente.

La compuerta 5 (pruebas negativas) no servía tal cual: exige `exit 1` y **cero** archivo de
salida, y un aviso es lo contrario de las dos cosas. Se le añadieron dos marcadores,
`% EXPECT_WARN:` y `% EXPECT_NO_WARN:`, con la misma convención auto-declarativa. Y hacía falta:
**un aviso es el diagnóstico MÁS expuesto a la regresión por silencio que esa compuerta
persigue**, no el menos — un error que deja de darse rompe algo visible tarde o temprano, pero
un aviso que deja de darse no rompe nada: la salida sigue byte-idéntica, las otras seis
compuertas siguen verdes, y lo único que se pierde es la única pista que tenía el usuario.
`EXPECT_NO_WARN` cubre el reverso, que es la otra forma de matar un aviso: llenarlo de falsos
positivos hasta que se ignore.

Las dos verificadas reintroduciendo a propósito lo que deben cazar: enmudecido el aviso →
`ERRFAIL lienzo_en_blanco (compiló en silencio)`; endurecida la condición a «algo se salió» →
`ERRFAIL lienzo_desborde_parcial (FALSO POSITIVO)`. Con ambos bugs dentro, las otras siete
compuertas siguieron en cero — que es justo la prueba de que ninguna podía ver esto.

Estado: `ok=72 … errfail=0 (err_ok=40)`, salida byte-idéntica (el aviso no añade un byte a
ningún archivo), traductor `ok=14`.

**Queda abierto, y es decisión de semántica, no de código:** `place(P, &datos)` no existe —el
locus se escribe literal—, y es la generalización que cualquiera hace de la regla de §3 («el
trayecto va como primer argumento, siempre»). Los dos modelos la intentaron. Antes de añadirla
hay que decidir cómo se lleva con las formas de 2 puntos (`count=`, `gap=`, `both_sides=`) y con
el locus de arco: hoy el número de puntos ES la sintaxis que elige el modo, y un `&path` de
longitud variable la vuelve dinámica.

### Cerrado en la sesión del 2026-07-28 (quater) — gradientes, Fases 1 y 2

`plan_gradientes.md`, abierto esa misma mañana por lo que destapó el experimento del espectro.
Cerradas las dos primeras fases: `gradient=[colores]` + `gradient_angle` en los tres backends,
`examples/espectro.mg` en el corpus (`ok=75`), y la cuarta invariante de la Capa 3 en el mismo
commit, como el plan exigía. La Fase 3 (paradas arbitrarias, radial, transparencia) sigue
diferida por la regla de demanda.

**La decisión de diseño, y va contra lo que decía el plan.** §2 proponía que el eje del degradado
viviera en la caja de la figura (el `objectBoundingBox` de SVG, «el gradiente acompaña a la
forma»). Se descartó al implementarlo, por dos razones que solo aparecen mirando el código:

1. **Ya había precedente y decía lo contrario.** `hatch_angle` barre su familia de líneas sobre el
   bbox de DISPOSITIVO. Se verificó antes de decidir: dos rectángulos con `hatch=45`, uno girado
   30° y otro no, comparten un solo `patternTransform="rotate(45)"` en el SVG — o sea el tramado
   sale a 45° **en el papel**, no respecto de la forma. Tramado y degradado son las dos maneras de
   rellenar un área con algo que no es un color plano; orientarlos en marcos distintos habría sido
   una incoherencia gratuita.
2. **`objectBoundingBox` sesga el ángulo.** Mapea la caja al cuadrado unidad, así que en una caja
   4:1 un gradiente «a 45°» sale a ~76° en la página. Es la familia de `plan_anisotropia.md`, y
   además habría obligado a EPS y PDF —que no tienen ese modo— a reproducir el sesgo a mano para
   no discrepar.

Con el eje en la página, los tres backends consumen **el mismo** (`Display::gradientAxis`) y
coinciden por construcción en vez de por vigilancia. Cada uno lo emite en su mecanismo nativo:
`<linearGradient gradientUnits="userSpaceOnUse">` en SVG (no objectBoundingBox, por lo anterior),
`shfill` con sombreado axial en EPS, malla de triángulos en PDF.

⚠️ **El EPS pasa a nivel 3** y lo declara (`%%LanguageLevel: 3`) **solo** cuando hay degradado, para
no mover la salida de todo lo demás. Se eligió `shfill` sobre la alternativa de franjas finas
porque es exacto, no crece con la resolución, y las franjas son justamente lo que ya se puede
escribir a mano en un `.mg`: emitirlas no añadiría nada al lenguaje. Ghostscript lo interpreta y
`psfail` lo verifica en cada corrida.

> ⚠️ **CORRECCIÓN 2026-09-03 — el diagnóstico del párrafo siguiente es FALSO.** `hpdf_shading.c`
> sí se vendorizó: entró completo el 2026-06-29 (`ff385e1`) y lo borró **nuestro propio recorte**
> del 2026-07-04 (`e630e08`, el que corta los encoders CJK), donde `plan_pdf.md` lo listaba como
> «API que mg no usa». El restaurado de hoy es byte-idéntico al original (`cmp` entre `ff385e1` y
> `1c791b0`), lo que prueba que upstream nunca lo omitió. La lección buena no es «la vendorización
> llegó mal» sino que **recortar una dependencia vendorizada no tiene compuerta**, y que el
> criterio debe cerrar el conjunto bajo las llamadas internas de la biblioteca, no solo bajo las
> nuestras. Se deja el texto original abajo, sin tocar, porque es lo que se creyó ese día — pero
> no lo cites. Detalle en `plan_gradientes.md` §7.2 y el aviso en `plan_pdf.md`.

🔎 **La copia vendorizada de libharu estaba INCOMPLETA, y nadie lo sabía.** El plan daba por hecho
que el sombreado tipo 4 estaba disponible porque `hpdf.h` lo declara. No lo estaba:
`src/hpdf_shading.c` nunca se vendorizó, aunque sí la mitad consumidora —`HPDF_Page_SetShading`,
`HPDF_Page_GetShadingName`, el dict `/Shading` de `hpdf_pages.c`, todo compilado y enlazado—. El
árbol llevaba siendo incoherente con su propio header desde el día uno del backend PDF, y solo se
notó al necesitar la primera característica que lo usa. Se restauró el archivo de upstream v2.4.6
tal cual (misma licencia ZLIB, cero ediciones, el `wildcard` del Makefile lo toma solo). La
política de no parchear libharu sigue en pie: esto no es un parche, es completar la vendorización.
La limitación REAL —no expone los tipos 2 (axial) ni 3 (radial)— se confirma, y es la razón
técnica por la que el degradado radial queda diferido.

🐛 **Y un bug que ninguna compuerta habría cazado.** El tipo 4 codifica cada coordenada como entero
contra el rango de `/Decode`, y una coordenada FUERA de ese rango no se recorta: **envuelve**. Los
cuadriláteros que reproducen el `/Extend [true true]` del EPS —que por definición se salen de la
forma— reaparecían por el otro lado, encima de la figura, pintándola plana del color del extremo.
El degradado entero se veía de UN SOLO COLOR con el mesh perfectamente correcto: 24 vértices, los
colores buenos, las coordenadas buenas. Se corrige declarando el bbox del sombreado sobre los
vértices ya construidos y no sobre el del path.

📌 **Por qué no lo habría cazado nada, que es lo que vale la pena recordar:** la invariante (d)
cuenta operaciones de sombreado, y aquí había exactamente una por figura en los tres formatos —el
conteo era correcto—. El PDF era byte-estable, así que el golden lo habría bendecido. Se encontró
**mirando el render**. Las siete compuertas cazan clases de fallo, no «se ve mal»; para eso sigue
haciendo falta abrir la figura.

**La cuarta invariante de la Capa 3** cuenta rellenos degradados en los tres formatos
(`shfill` / `fill="url(#mggrad…)"` / `/ShN sh`) y exige que coincidan. Se cuentan **usos, no
definiciones**: dos formas con el mismo degradado y la misma caja comparten un `<linearGradient>`,
así que contar defs daría 1 donde EPS emite 2. Verificada como manda la casa —enmudeciendo el
degradado del SVG—: `c3fail=1`, y sobre todo `capture` **también** da `c3fail=1` mientras bendice
la salida rota sin protestar. Es, como (c), una invariante sin escapatoria por bendición.

`examples/espectro.mg` entra al corpus y a la galería, y es el ÚNICO sujeto de esa invariante: si
sale, la compuerta se queda sin nada que mirar. Está anotado en su encabezado y en `CLAUDE.md`.

### Cerrado en la sesión del 2026-07-28 (quinquies) — el diagnóstico del bloque huérfano

Salió escribiendo `examples/espectro.mg`: bajar el `{ }` de coordenadas a la línea siguiente
falla, y el mensaje hablaba de «se esperaba un comando… pero se encontró el número 0»,
señalando la primera coordenada. Cierto y sin embargo inútil.

**Por qué el mensaje era así**, que es lo que hacía falta entender antes de tocar nada: un `{ }`
suelto **es un constructo válido** —el bloque de ámbito de §7.1—. Así que el compilador no veía
una primitiva rota: veía una primitiva sin coordenadas y, detrás, un bloque de ámbito lleno de
números donde esperaba sentencias. El error era correcto; nombraba el síntoma.

La regla, acotada probándola antes de documentarla: por **dentro** tanto los `( )` como los
`{ }` pueden ocupar cuantas líneas quieras y llevar comentarios —una lista de paradas partida en
dos líneas compila, y un bloque de coordenadas partido también—; lo único que no puede haber es
un salto de línea **antes** del `{`. Vale igual para una primitiva sin paréntesis.

El diagnóstico nuevo vive en **`parseBlock`, no en la rama de `PrimStmt`**, y esa es la decisión:
ahí cubre de una sola vez todas las formas con bloque (`text`, `place`, `fit`, `sine`,
`compound`) en vez de repetirse en cada una. Da dos renglones: qué pasó, y **la línea que hay que
juntar** —se busca hacia atrás en el vector de tokens saltando los saltos de línea, que es barato
porque el archivo se tokeniza entero de antemano—.

⚠️ **Y da una segunda mitad distinta en el cuerpo de un `for`/`if`**, porque ahí la causa es otra:
`for i = 0 to 3 { 0 0  1 1 }` es querer generar coordenadas con un lazo, y juntar las líneas no
arreglaría nada. El primer renglón vale igual; el segundo manda a acumular en un `path` con `+=`.
Sin esa distinción el mensaje habría mentido en un caso para acertar en el otro.

Mismo defecto y mismo remedio que la rama de «`%s` no es un comando conocido (¿primitiva mal
escrita?)» de `parseStateStmt`, que se añadió en su día por la misma razón: el error señalaba al
`{` pidiendo «una expresión» y no nombraba nunca la palabra que había que corregir.

Dos fixtures nuevos (`bloque_coords_otra_linea`, `bloque_coords_en_for`), con `EXPECT_AT` para
que además se verifique **dónde** apunta; `err_ok` sube de 40 a 42. Verificados como manda la
casa: devuelto el diagnóstico genérico, los dos se ponen rojos («falló, pero sin decir…»), que es
justo lo que protegen — no que falle, sino que falle diciendo la causa.

📌 Y una lección de mantenimiento en el mismo movimiento: la entrada de §14 se había escrito unas
horas antes **citando el mensaje viejo**. Cambiar el mensaje la volvió rancia al instante. Se
actualizó en los dos idiomas, pero conviene tenerlo presente — **citar un mensaje del compilador
en la referencia crea un acoplamiento que ninguna compuerta vigila**, y aquí se salvó solo porque
las dos cosas se hicieron seguidas.

### Cerrado en la sesión del 2026-07-28 (sexies) — `elevacion_solar`: al corpus SIN cobertura nueva

Figura nueva, `examples/elevacion_solar.mg`: reconstrucción en español de la Fig. 7.4 de
Lillesand, Kiefer & Chipman (ángulos de elevación solar), pedida para el curso de Percepción
Remota de la ENCiT. Entra al golden — `ok=75` → **`ok=78`**, 26 ejemplos.

**La construcción es física, no medida.** Los dos números declarados arriba —`lat` y la
oblicuidad— gobiernan todo: la posición del observador sobre el limbo, la inclinación del plano
tangente, la de los tres rayos, el barrido de los tres arcos y el número que imprime cada
rótulo (`h = 90° − lat + δ`). Es la misma regla de `orbita_polar`: el valor que manda sobre la
geometría es el que se publica, así que el dibujo no puede desmentir al letrero.

🔎 **La lámina original no aguanta esa regla, y por eso no se copió.** Medidos sobre el escaneo,
sus tres rayos se separan ~10° entre sí, cuando entre un solsticio y el equinoccio va la
oblicuidad, 23.44°; y su punto de tangencia cae a ~24° de latitud, donde el Sol de verano pasa
al norte del cenit. Se rehízo, no se tradujo.

**El limbo es un meridiano.** `lib/fulldisk_map.mg` es una vista ortográfica desde el ecuador,
así que el borde del disco es el meridiano a 90° de la vista, visto de canto: un punto del limbo
a ángulo φ está **exactamente** a latitud φ. El observador se posa ahí sin corrección de ninguna
clase, y el ecuador del mapa cae solo sobre el plano ecuatorial dibujado. Nada de esto se ajustó
a ojo porque nada hacía falta ajustar.

El giro del satélite tampoco es a ojo: su antena apunta a +y en el marco del icono, así que para
mirar a la Tierra hay que llevarla a `lat + 180`, o sea `rotate = lat + 90`. Escrito con la
variable, sigue mirando a la Tierra si se cambia la latitud.

⚠️ **La latitud más significativa es la que no se puede dibujar.** En el trópico de Cáncer
`lat = obl`, luego `h = 90.0°` exacto: el Sol al cenit en el solsticio — que *es* la definición
del trópico. Pero entonces el rayo de verano y la línea del cenit son la MISMA línea, y la
composición de Lillesand supone al satélite sobre esa línea: el Sol le queda pegado detrás y los
rótulos se encabalgan (se compiló para verlo, no se supuso). El despeje del icono vale
`d·sin(lat − obl)`, que con `d = 8.8` y medio ancho ~1.5 pide **lat ≳ 33°**, y en el trópico vale
cero: no hay tamaño ni distancia que lo salve, solo sacar al satélite del cenit. Se eligió
latitud media (45°) y conservar al satélite en el cenit; el trópico queda como posible lámina
aparte, donde la coincidencia sería la lección y no el estorbo.

📌 **Por qué entró al corpus, que es lo nuevo aquí: NO ejercita ni una característica exclusiva.**
Se revisó una por una antes de proponerlo, y todas tienen ya quien las cubra — listas de cadenas
indexadas en `fill_styles`/`symbols`/`line_patterns`, el arco con flecha en los dos extremos y
`marker_start_orient="reverse"` en `fig2-5:96` (el mismo renglón), el texto girado en los rótulos
de eje de `fig1`/`quickstart` (en SVG sale el mismo `<g transform="rotate()">`; solo cambia el
ángulo), los dos `include` de `lib/` en `gravitacion_orbita`. Lo que aporta es **ser el único
usuario de `lib/fulldisk_map.mg`**: un asset generado, committeado y documentado en §12 de la
referencia que **ninguna de las ocho compuertas miraba**. Los otros dos mapas sí tenían usuario;
este no. Sienta un criterio de admisión que no existía: un ejemplo puede entrar por cubrir un
**asset** del repo, no solo una característica del lenguaje. Y es la primera figura del corpus
hecha para una **audiencia externa** —un curso— y no para probar el motor.

De paso, el conteo de tarjetas de `CLAUDE.md` estaba rancio: decía 23 desde el 2026-07-23 y eran
24 desde que entró `espectro`. Ahora 25, y el número sale de contar los `<article>` de la página
generada, no de la memoria.

### Cerrado en la sesión del 2026-07-29 — la cara tipográfica se fugaba entre renglones, y solo en PDF

`text("(1) Radiación incidente $E$/n(con factor de atenuación)")` sacaba el **segundo renglón en
itálico matemático**, y lo dejaba puesto para los textos siguientes. Solo en PDF: EPS y SVG
salían bien. Se vio mirando el render de una figura nueva, no por una compuerta.

**La causa es un guard que compara contra el estado equivocado.** `PDFDisplay::setFontFace`
abría con `if (face == dspstate.fontFace) return;`, y `dspstate` es el estado **lógico**, que
`push/popDrawState` restauran. Pero la cara del **dispositivo** vive en `current_font`, que es un
miembro nuestro y el `q`/`Q` de libharu no toca. Al salir de un bloque el estado lógico volvía a
la cara de fuera mientras el dispositivo seguía con la de dentro, y el guard —viendo `dspstate`
ya restaurado— **no re-seleccionaba**. Arreglado con un caché de dispositivo `dev_face`, fuera de
`dspstate`: exactamente la misma familia y el mismo remedio que el bug de `font_size` en EPS del
2026-07-09.

Vale la pena el detalle de por qué no bastó lo que ya había: `TextBlock::draw` **sí** acota cada
renglón con `push/popDrawState`, y su comentario describe este mismo caso —se puso el 2026-07-21
justo para eso—. El motor tenía la arquitectura correcta; lo que la derrotaba era el caché de un
backend. Un `push/pop` solo sirve si todos los guards de abajo miden contra el dispositivo.

⚠️ **El golden lo bendecía, y no de casualidad: `test/golden/texto.pdf` tenía los cuatro renglones
en negrita**, cuando `texto.mg:86` es un `text()` aparte y sin `/b`. O sea que el ejemplo que
existe para cubrir `TextBlock` —el único— llevaba el bug horneado en su propio golden desde que se
capturó. La invariante (a) de la Capa 3 cuenta operaciones de texto: son las mismas con la cara
bien o mal, así que es ciega a esto. Ninguna de las ocho compuertas podía verlo; el arreglo se
verificó comparando PDF contra EPS y contra la intención declarada en el `.mg`.

Repro mínimo, por si vuelve: cinco rótulos —`"uno $E$ dos"`, `"tres cuatro"`, `"cinco $E$/nseis"`,
`"siete ocho"`, `"nueve $\frac{a}{b}$ diez"`— rendeados en PDF y en EPS lado a lado. Antes
diferían en tres de los cinco; después son idénticos. Y da la forma exacta de la fuga: un run
math **en la misma línea** siempre restauraba bien (por eso «dos» nunca salió mal); lo que no
restauraba era el **corte de renglón**, y de ahí en adelante contaminaba a los vecinos hasta que
un `\frac` volvía a fijar la cara.

Movió **un solo golden** en todo el corpus, `texto.pdf`. `ok=78` y traductor `ok=14`.

### Cerrado en la sesión del 2026-07-29 (bis) — el Sol como icono de biblioteca

`lib/sun.mg` nueva: `struct Sun(rays=12, disc="gold", ray="darkorange", ray_in=1.35,
ray_out=1.9, lw=0.6)`. Disco de **radio 1**, así que `scale` ES el radio en unidades de mundo,
igual que en los mapas. Los rayos van en un anillo **aparte** —de `ray_in` a `ray_out`, en
radios—, separados del disco: ese hueco es lo que lo hace legible a tamaño chico, y es la única
decisión de dibujo del archivo. Estilo tomado de una lámina de pictogramas de sol (no va en el
repo): rayos de línea, no púas.

Adoptada en `elevacion_solar`, donde reemplaza tres `circle(fill="gold")` **y sus tres
`text("Sol")`**: el icono se lee solo, el rótulo era andamio. Lo dijo Alejandro antes de verlo
—«seguramente no necesitará la etiqueta, pero tal vez los rayos se encimen»—, y acertó en las
dos, aunque el encimamiento no fue donde se esperaba: no entre rayos de soles vecinos (los
separan 4.75 unidades y el anillo mide 1.52) sino entre el anillo y **las etiquetas de época**,
que colgaban de `sun_r + 0.5` y quedaban debajo de los rayos. En el primer intento
«Primavera/Otoño» se salía del lienzo.

**Lo que arregla el choque es medir desde el radio LIBRE, no desde el disco.** `sun_out =
2.15*sun_r` es el radio pasado el cual ya no hay rayos, y de ahí cuelga todo lo que se separa del
sol: el corte del rayo entrante (si llegara al borde del disco, como antes, atravesaría el anillo)
y el margen de los rótulos. Con eso el icono puede crecer o encogerse sin recalibrar nada.

Aun así hizo falta margen, y la columna de soles pasó de `x = 14.5` a `13.9`. 📌 **Mover la
columna no cambia ningún ángulo**, y eso es lo que hace que sea un ajuste de composición y no una
mentira: la altura de cada sol se calcula de su declinación (`sy = Py + (sun_x − Px)·tan δ`), así
que los tres resbalan por su propio rayo. Las elevaciones siguen imprimiendo 68.4/45.0/21.6, que
es la regla de la entrada del 2026-07-28: el número que gobierna la geometría es el que se
publica. Queda escrito en las NOTAS del `.mg`, porque un `13.9` sin explicación es justo lo que
alguien «corrige» de vuelta a `14.5`.

⚠️ **Un detalle cosmético que se decidió NO perseguir:** en el sol del equinoccio el rayo entrante
es horizontal y uno de los doce rayos del icono también, así que quedan colineales con el hueco
en medio y se leen como una raya cortada. En los solsticios no pasa: 23.44° no cae en la malla de
30°. Se quita con `rays=10` en ese sol si algún día molesta.

`lib/sun.mg` **nace con un usuario vigilado por las compuertas**, que es lo que a los tres mapas
les faltó hasta el 2026-07-28. Y de paso: §12 de la referencia enumera el contenido de `lib/`, así
que enumerarlo mal es la clase de podredumbre que este proyecto persigue — se añadió en los dos
idiomas y se re-selló `reference.md`.

### Cerrado en la sesión del 2026-07-29 (ter) — `marker_mid` no tenía una sola prueba

Sección 5 nueva en `markers-demo.mg`, el catálogo: `marker_start` / `marker_mid` / `marker_end`
sobre una polilínea de cuatro puntos, en contraste con la sección 2, donde `marker=` decora
**todos** los vértices. Sale un círculo al arranque, **dos** flechas en los vértices intermedios y
una al final, y eso es lo que enseña: `marker_mid` toma los intermedios, así que un vértice de más
es un marcador de más — es la manera de poner una punta a media línea sin partirla en dos.

⚠️ **Por qué hacía falta: `marker_mid` estaba documentado en la tabla de §4 de la referencia y NO
lo ejercitaba ningún `.mg` del árbol.** Sus dos hermanos sí tienen quien los use (`marker_start` y
`marker_end` salen en `fig2-5`, `fig4-1`, `elevacion_solar` y `gravitacion_orbita`); el de en medio,
nadie. Y `markers-demo`, que es el catálogo y el sitio donde un lector va a buscarlo, cubría las
dos clases de marcador —la primitiva y el atributo— pero ninguna de las tres formas posicionales.
Su regresión natural es la peor de todas: la punta desaparece, la salida sigue siendo
byte-estable, y las ocho compuertas siguen verdes. Queda anotado como cobertura exclusiva en el
encabezado del ejemplo.

Para hacerle sitio, el lienzo creció hacia abajo (`display_size 12 13.6`, `world_window 0 12 -1.6
12`). **Ventana y lienzo crecen lo mismo**, así que la escala isométrica no se mueve y nada de lo
que ya estaba cambia de tamaño ni de posición; va dicho en un comentario, para que el `13.6` no
parezca un número mágico. Verificado en los tres backends: círculo relleno y tres arpones, idénticos.

📌 **Y el motivo de la auditoría, que es la parte que sirve para después.** Todo esto salió de
preguntar si `examples/efectos_atmosfera.mg` —una figura del curso de Percepción Remota, la Fig.
1.11 de Lillesand— debía entrar al corpus. Se revisó característica por característica, como con
`elevacion_solar`: `angle_at`/`point_at`/`curve=true` los cubre `path_sample` (que además lo
declara como cobertura propia), `path X = sine(…)` lo cubren `franck_condon` y `turning_points`,
`atan2` `orbita_polar`, y `sqrt`, `hatch`+`hatch_gap`, el subíndice de grupo `_{…}`, el icono
girado por un ángulo derivado de la escena y los varios `include` en una figura tienen todos dueño.
**Lo único exclusivo era `marker_mid`.** Y el argumento de asset —entrar por ser el único usuario
de `lib/sun.mg`, que es exactamente por lo que entró `elevacion_solar`— se había evaporado una hora
antes, al adoptar `Sun` en `elevacion_solar`.

Así que la figura **no entra**, y la bandera se cubre donde le toca. La regla que queda, dicha por
Alejandro mientras prepara el curso —«va a ver más figuras y no todas entrarán al corpus»—: una
figura de curso **no entra por default**. Entra si aporta cobertura que nadie más da, o si es el
único usuario de un asset vigilado; y si lo que aporta es UNA bandera, la bandera se cubre en el
ejemplo que le corresponde, no se admiten 120 líneas por ella. Es el complemento del criterio del
2026-07-28, que dijo cuándo SÍ; este dice cuándo no basta.

La figura se queda fuera del repo por ahora: un `.mg` committeado en `examples/` que no está en la
lista `EXAMPLES` sería un archivo que **ninguna compuerta compila**, justo el patrón que `imgfail`
y `galfail` existen para evitar. Si las figuras de curso se acumulan, pedirán carpeta propia
declarada como no-corpus.

### Cerrado en la sesión del 2026-07-29 (quater) — la novena compuerta: los bloques de la documentación

Las ocho compuertas anteriores vigilan la **salida** del compilador. Ninguna mira lo que la
documentación **afirma**, y una afirmación falsa ahí es peor que un bug: es un bug que el lector
copia con confianza. `tools/docblocks.py` compila los bloques ```octave de `docs/referencia.md` y
`docs/reference.md`; `docfail` en `test/run.sh`.

**En su primera corrida encontró uno, y de los caros.** El ⚠️ de §10 declaraba que la forma de
partir de un trayecto que ya tienes es la de paréntesis —`smooth(&nodos)`—, «igual que en el
resto del álgebra», y añadía «vale lo mismo para `bezier`, `polyline` y las demás». Medido:
`polyline(&p)` y `bezier(&p)` sí; **`smooth(&p)` y `sine(&p, …)` no compilan**, los generadores
exigen su bloque literal. O sea que el aviso era cierto para las primitivas que CONSUMEN un
trayecto y falso justo para los generadores, que era el párrafo al que estaba pegado. Llevaba ahí
en los dos idiomas sin que nada lo viera. Corregido el texto a lo que el compilador hace hoy
—incluida la limitación, dicha en voz alta: suavizar un trayecto que ya está en una variable no se
puede— y anotada aparte la pregunta de gramática, que es de Alejandro: implementar `smooth(&p)` o
dejarlo así.

📌 **De dónde salió, porque explica el diseño.** No de auditar la referencia, sino de preguntar
qué contexto necesita un **agente externo** —un ChatGPT, sin repo y sin compilador— para escribir
una figura sencilla. La respuesta empieza antes del contenido: que todo lo que el contexto afirme
compile. ⚠️ **Un humano tropieza con un ejemplo malo y desconfía del documento; un modelo obedece.**
Para él la referencia es la única fuente de verdad, así que un error ahí no es una molestia, es
código roto con toda seguridad. Y es una compuerta que le sirve igual al lector humano: nadie
había comprobado nunca que los ejemplos de la referencia funcionen.

**Cómo declara cada bloque lo que espera: en el propio `.md`**, con un comentario HTML invisible al
renderizar, y no en una lista dentro del tool — misma política que `test/errors/*.mg`, porque dos
listas que mantener se desincronizan. `<!-- mg-noexec: razón -->` para lo que no es código (el
bloque de firmas de §10, con sus corchetes de argumento opcional); `<!-- mg-expect-error -->` para
un contraejemplo ❌ deliberado, que **debe** fallar — y que rompe la compuerta también si algún día
**compila**, porque un contraejemplo que dejó de serlo enseña lo contrario de lo que dice. Es el
mismo par que `EXPECT_WARN`/`EXPECT_NO_WARN` de las pruebas negativas.

**Los fragmentos no se marcan, y el argumento de por qué es lo interesante.** Nueve bloques usan una
`struct`, un `path` o una variable que el texto definió párrafos antes y no repiten; no pueden
compilar solos. No hacen falta marcadores porque `struct no definida`, `path no definido` y
`variable no definida` son errores de **EVALUACIÓN**: si el parseo hubiera fallado, el error sería
de sintaxis y se reportaría **en su lugar**. O sea que ver uno de esos tres prueba que el bloque
parseó — que es exactamente lo único que esta compuerta juzga. Sin ese argumento habría hecho falta
marcar nueve bloques a mano, y cada marca es una cosa más que se pudre.

Estado: 28 compilan, 9 fragmentos, 1 notación, 1 contraejemplo, 0 fallos, en los dos idiomas.
Verificada como manda la casa, reintroduciendo las tres clases: el bug real de vuelta (lo caza), el
marcador del contraejemplo quitado (lo caza, o sea que la marca es load-bearing) y el contraejemplo
vuelto válido (lo caza con su mensaje propio). `ok=78 … docfail=0`.

### Cerrado en la sesión del 2026-07-29 (quinquies) — el Modelfile del agente, con números

`tools/generar_modelfile.py` reescrito: ahora emite el Modelfile COMPLETO (`docs/modelfile_llm.txt`)
en vez de solo la galería, y `docs/galeria_llm.md` desaparece. Las tres decisiones salieron de un
experimento de tres brazos, no de opinión: mismo modelo (`qwen2.5-coder`, temp 0.1, seed 42), tres
SYSTEM —**A** referencia completa, **B** galería de 8 ejemplos sin NOTAS, **C** las dos—, tres
tareas cortas y `bin/mg` como juez. Artefactos en `../agente/exp3/`, fuera del repo.

**Contexto medido:** A 15.8k tokens · B 10.0k · C 25.2k · Modelfile anterior ~49k, o sea **1.5×
por encima de `num_ctx 32768`**: más de la mitad de la galería se descartaba en silencio. Con un
prompt largo, C llegó a 30.1k/32.8k = 92%, así que **C no es viable**.

**Lo que decidió cada cosa.** (1) Fuera la referencia completa: el brazo A compilaba igual que los
otros y **alucinaba mobiliario** —un `legend` vacío, un `table` con cuatro filas inventadas,
argumentos que no existen (`frame=`, `grid_dash=`)—; darle el catálogo entero a un modelo chico
hace que use todo lo que ve. Y era el único que **no lograba corregirse** con el mensaje del
compilador ni en dos vueltas, mientras B se corregía en una. (2) §15 va al frente: es el destilado,
y en la referencia vive al final —donde le toca para un lector humano—, que es lo primero que se
pierde si algo se trunca; reordenar es trabajo del Modelfile, no del documento. (3) Ejemplos sin
`% NOTAS` y lista explícita: las NOTAS eran el **28%** de lo que se mandaba y son procedencia
bibliográfica, mediciones y avisos de cobertura — ruido para quien escribe una figura. Es la misma
decisión que `tools/galeria.py` ya había tomado para el caso gemelo.

📌 **Los tres brazos eligieron `plot`**, o sea que la regla de decisión que se añadió a §2 el
2026-07-28 funciona — y B la acierta con `fig6-4` sola, sin referencia.

⚠️ **Y lo que NO se arregló, que es el resultado importante: las tres gráficas compilan y las tres
son ilegibles.** Causa raíz verificada arreglando solo eso: ponen **`world_window` en unidades de
DATOS**. Con la ventana en geometría de página y un `box=`, el resto de lo que escribió el modelo
estaba bien. Es UNA idea equivocada, es la regla más explícita del Modelfile, la ignoró en las tres
versiones, y **compila limpio**, así que el bucle con el compilador tampoco la ve. Apunta a un
aviso del motor —la clase del aviso de lienzo en blanco del 2026-07-28—, que es lo único que un
modelo no puede ignorar y que además le sirve a un humano.

💡 **Una trampa de prompt que conviene no repetir:** la primera versión de la regla del salto de
renglón decía «va `/n`… `\n` no existe en MG», y el modelo escribió **`\n`** — la regla *nombraba*
la forma incorrecta y eso fue lo que copió. Reescrita sin mencionarla, solo con la buena deletreada
y un ejemplo marcado «cópialo», salió bien a la primera. Las otras nueve reglas están expuestas a
lo mismo.

⚠️ **Dos trampas de instrumento, ninguna del modelo.** `ollama run` escribe **escapes ANSI a
stdout** aunque redirijas a archivo (`\x1b[4D\x1b[K` partiendo números por la mitad): tumbó una
corrida entera y es el mismo artefacto del 2026-07-28, cuyo diagnóstico —«redirigir a archivo»— no
bastaba; hay que usar `/api/generate`. Y la descripción de figura que se le daba (un volcado de
visión sobre un escaneo malo) **no es una tarea válida**: confunde tres habilidades, y los brazos
fallaban por la primera sin llegar a medir la tercera. Lo señaló Alejandro.

### Cerrado en la sesión del 2026-07-29 (sexies) — dónde vive una figura de curso: fuera del repo

`efectos_atmosfera.mg` —reconstrucción en español de la Fig. 1.11 de Lillesand, Kiefer & Chipman,
el balance radiativo que ve un sensor remoto, para el curso PercepcionRemota2026 de la ENCiT— se
terminó hoy y **no vive en el repo**: Alejandro la movió a los `assets` del curso y le cambió los
`include` de `"../lib/sun.mg"` a `"sun.mg"`, o sea a la **biblioteca instalada**. Compila así.

📌 **Y eso zanja la pregunta que quedaba abierta.** La entrada (ter) de hoy decía que la figura se
quedaba fuera del repo «por ahora» y anotaba que un `.mg` en `examples/` que ninguna compuerta
compila es el patrón que `imgfail` y `galfail` existen para evitar. La solución resultó no ser una
compuerta nueva ni una carpeta `examples/curso/`: **una figura de curso vive con el curso**, y la
forma de `include` de nombre a secas (§12) es exactamente el mecanismo que lo permite —`lib/` es
instalable justamente para esto—. Vale para las que vienen: al corpus solo entra lo que aporta
cobertura, y lo demás se apoya en la biblioteca instalada desde donde le toque vivir.

⚠️ **La dependencia que eso crea, dicha en voz alta:** la figura del curso depende de `lib/sun.mg`
y `lib/satellite.mg` **instalados**, no de una copia propia. Si `lib/` cambia de forma incompatible,
la figura del curso se rompe sin que ninguna compuerta lo note — la red de pruebas mira `examples/`.
Lo que la protege de hecho es que `lib/sun.mg` tiene ahora un usuario dentro del corpus
(`elevacion_solar`), así que su geometría está vigilada aunque su cliente externo no lo esté.

**Lo que la figura enseñó, ya recogido en el repo:** el sensor es `lib/satellite.mg` orientado por
el rayo que lo alimenta —`atan2` de sensor→terreno menos 90°, porque la antena del icono apunta a
+y, y el origen retirado `1.05·scale` para que la BOCA de la antena caiga donde convergen las
flechas— y el sol es `lib/sun.mg`, la biblioteca que nació de aquí (entrada *bis*). También destapó
el leak de cara tipográfica en PDF (entrada de la mañana) y motivó la auditoría de admisión que
cerró `marker_mid` (entrada *ter*). Verificada en los tres backends: paridad de texto 23/23/23,
`gs` limpio, `arcparity` OK, cero avisos.

### Cerrado en la sesión del 2026-07-30 — `make install` reparte también ejemplos y doc legible

Un `mg` instalado no tenía **de dónde aprender el lenguaje**: `install` dejaba binario, man y
`lib/*.mg`, pero la referencia y los ejemplos vivían solo en el árbol de fuentes. Ahora `install`
lleva la referencia (`referencia.md`/`reference.md`), la galería (`galeria.html`/`gallery.html` +
`docs/img/*.svg`) y el ensayo `calcular_en_vez_de_medir.md` a `share/doc/metagrafica/`, y los 26
ejemplos a `share/metagrafica/examples/`. La bitácora y `plans/` **NO se instalan**: son de
mantenedor.

📌 **Por qué los ejemplos van a `share/metagrafica/examples` y NO a `share/doc`.** Varios ejemplos
hacen `include "../lib/x.mg"` (ruta relativa) o `include "curvas3.mg"` (hermano). La búsqueda §15 es
`g_baseDir` (dir del archivo principal) → `MG_LIBDIR`. Si el ejemplo se instala **hermano de `lib/`**
bajo `share/metagrafica/`, ese `../lib/` resuelve igual instalado (`examples/../lib`) que en el árbol
—**sin editar un solo `.mg`**—. La alternativa que propuso Alejandro —dejar el `include` de nombre a
secas y que caiga a `MG_LIBDIR`— es más limpia para el binario instalado, **pero rompe el árbol sin
instalar**: en un checkout `MG_LIBDIR` apunta a `/usr/local/...` que no existe, y hoy los tres
ejemplos con mapa (`orbita_polar`, `gravitacion_orbita`, `elevacion_solar`) compilan en el golden
*precisamente por* la ruta relativa. Rescatarla exigía que el binario no instalado hallara el `lib/`
del repo (hornear `MG_LIBDIR=$(pwd)/lib`, no portable; o un candidato `exeDir/../lib`, y las dos
disposiciones difieren). Se descartó: la opción de hermanos es cero-edición, cero-motor, cero-riesgo
para las compuertas.

⚠️ **`install -d $(PREFIX)/bin ${MANPREFIX}/man1` como primera línea:** el `install` previo asumía
que esos dos dirs ya existían (normal para `/usr/local`), y reventaba en un prefijo virgen. Cazado
al probar la instalación en un stage temporal.

Verificado reconstruyendo con el `PREFIX` del stage (para que `MG_LIBDIR` apuntara dentro) e
instalando en un prefijo **virgen**: los cuatro casos con `include` rinden SVG correcto desde su
ubicación instalada —`orbita_polar`, `gravitacion_orbita` (dos `../lib/`), `fig4-1` (hermano
`curvas3.mg`) y `elevacion_solar` **desde otro cwd**, que confirma que `g_baseDir` sale de la ruta
del archivo y no del cwd—. `uninstall` refleja todo y deja `share/doc` (compartido) intacto. Solo se
tocó el `Makefile`; el motor y los ejemplos quedaron sin cambiar, así que no movió ningún golden.

---

## 2026-07-31 — `plan_pseudo3d.md`: nueve figuras en vez de tres clientes abstractos

Sesión de **documento, no de motor** (`ok=78 … docfail=0` sin moverse; único archivo tocado
además de este, `docs/plans/plan_pseudo3d.md`).

El plan de pseudo-3D derivaba todo su diseño de tres figuras del libro de Percepción Remota
(Fig. I.2, II.11, II.10) **que nadie había visto**, y de ahí sacaba una sola necesidad —malla de
suelo + rayos—, una sola adición al motor (`xyz()`) y un orden de fases que la seguía. Alejandro
juntó **nueve imágenes** en `local/simulate3d/meta/` con las figuras que se aspira a poder hacer,
y al mirarlas una por una **no piden todas lo mismo**. El plan no tenía dónde registrar eso, así
que se le añadió una §2 con un **vocabulario de seis estrategias (A–F) y una tabla
figura×estrategia**.

📌 **Lo que la tabla hace visible, y era el punto:** dentro de `fig2-7b` la **pantalla y el
cristal son estrategias distintas** (plano de la escena vs. sólido de caras); `lira_II-1` y
`waves`, de libros distintos, son **la misma**; `richards_1-6` y `1-7` también, así que una sola
figura de prueba cubre las dos; y `lira_II-7` con `fig18-5` comparten la única pieza que pide
geometría nueva, así que **se difieren juntas**. También aparece que en tres figuras **más de la
mitad del dibujo es anotación 2-D que ya se sabe hacer** (estrategia F) — reconocerlo es lo que
mantiene chico el alcance de todo lo demás.

**Hallazgo que cambió el diseño: una elipse del motor YA ES un círculo proyectado.**
`Matrix::ellipse_frame` entrega centro + semidiámetros conjugados `P(t) = C + u·cos t + v·sin t`,
que es literalmente la forma cerrada de la proyección ortográfica de un círculo del espacio (`u`,
`v` = proyecciones de la base del plano por el radio), y los tres backends **ya la consumen**
desde la reconstrucción de arcos del 2026-07-27. Consecuencia: una sentencia `plane3d` que empuje
la matriz del plano hace que `circle(r)` sobre un plano de la escena salga como **la elipse
exacta, con cero cambios en los backends** — se implementa reusando `OPMPUSH`/`Transform` como ya
hace la sentencia de transformación, más `using_ellipse` como hace `shear`. Es la pieza **más
barata del plan y la de más clientes (9 de 9 figuras)**: sin ella cada elipse se sigue midiendo a
ojo, como hoy en `fig2-7b-v3.mg` (`ellipse(0.6, 1.3)`, calibrada contra el `.png`). Por eso las
adiciones al motor pasaron de una a **dos** (`xyz()` **y** `plane3d`) y el orden de fases se
invirtió: primero el plano, después los rayos.

**Corolario gratis:** dentro de un `plane3d` el dibujo 2-D corriente funciona sin enterarse
(`sine`, `smooth`, `polygon` relleno, `place`), así que `lira_II-1` y `waves` **no necesitan
muestrear nada a mano ni usar `xyz()`**. ⚠️ Y de ahí el footgun a documentar: `xyz()` devuelve un
punto **ya proyectado**, o sea que dentro de un `plane3d` se transformaría **dos veces**.

**Decisión de ejes: `z` = PROFUNDIDAD** (x derecha, y arriba, z hacia el observador), no `z`
vertical. La razón es que hace de **`view3d(azimuth=0, elevation=0)` la identidad**: la vista
frontal de `fig10-2`/`fig2-7b` —donde la cara que importa conserva su forma real— queda como el
caso por default y no como un caso especial. El suelo de `richards`/`waves` es entonces el plano
**xz**. ⚠️ Ojo con `fig18-5`: sus rótulos `x`/`y`/`z` son de la física que ilustra, no de este
marco. Con eso quedan cerradas las cuatro decisiones que §7 dejaba abiertas (`xyz`, `view3d`,
una sola sentencia con `type=`, y los ejes).

⚠️ **Se corrigió también la fase «las figuras entran al corpus», que estaba mal escrita.** No
entran las siete: `local/` es confidencial **a propósito** (`.gitignore`: «figuras de artículos
sin publicar»), y el precedente del corpus (`franck_condon`, `turning_points`, `fig4-4`) es que
entra la **reproducción** con su procedencia en el encabezado, nunca el escaneo. Y una figura
entra por cobertura **de motor**, no de tema —la regla que dejó fuera a `efectos_atmosfera`—, así
que la recomendación es **tres**: `lira_II-4` (única usuaria del plano en bruto, ~14 círculos en
dos `for`), `richards_1-7` (única de los rayos) y `waves` (única del relleno en un plano y del
orden de pintado). Con nombre de la física (`angulo_solido`, `push_broom`, `onda_3d`): el número
de figura solo se usa cuando la edición es verificable por un lector, y estas no lo son.

🚧 **Y una frase de alcance que faltaba, dicha por Alejandro y ahora escrita en el encabezado del
plan:** todo esto es *simulación* de 3-D hecha en 2-D. Si algún día hace falta 3-D de verdad, eso
es Blender u otra herramienta, y **MG no la va a sustituir**. El valor de MG aquí es que la figura
sale de un `.mg` que se lee, se versiona y se recompila — no competir con un motor de render.

⚠️ **Los bloques ```octave de este plan son ILUSTRATIVOS** (sintaxis que aún no existe) y van
marcados como tales, porque a `docs/plans/` **no lo mira ninguna compuerta**: `test/run.sh` solo
le pasa `referencia.md` y `reference.md` a `docblocks.py`. Por eso la documentación de verdad es
una fase aparte del plan, en la referencia, donde `docfail` sí la compila.

---

## 2026-07-31 (bis) — Fases A+B y C del plan pseudo-3D: la cámara ya es un parámetro

Tres commits: `32f4089` (`tools/ver.sh` + hallazgos), `c7e3aca` (`view3d`/`plane3d`/`xyz()`),
`7af7866` (`lib/pseudo3d.mg` reescrita). `ok=78 … docfail=0 (err_ok=44)`, traductor `ok=14`.

### El método, que es lo que más conviene reusar

**La figura se escribió ANTES que la sintaxis, a propósito.** Se reconstruyó la fig. II-4 de
Lira —una esfera reticulada con el casquete del ángulo sólido, catorce círculos del espacio—
armando a mano la matriz de cada plano y descomponiéndola **QR en el propio `.mg`** para
emitirla como `rotate/scale/shear`. Cuatro líneas de álgebra por círculo, repetidas tres veces.
Eso compró dos cosas: la geometría quedó **probada en los tres backends antes** de añadir
gramática (y por tanto, si algo fallaba después, era la sintaxis y no las matemáticas), y
`plane3d` nació como **abreviatura de algo ya funcionando** en vez de como apuesta de diseño.
Al portar la figura, `tools/ver.sh --diff` dio **0 px en EPS/SVG/PDF y también con otra cámara**
(35°/42°) — lo segundo es lo que lo vuelve prueba y no coincidencia—, con los bytes de EPS y SVG
sí cambiando. Cuerpo del fuente: 113 → 87 líneas.

⚠️ **Pero 0 px solo es criterio válido si la figura YA era escena-derivada.** En la Fase C,
`fig2-7b-v3` no podía darlo **por construcción**: sus piezas no compartían cámara, y se puede
medir —la pantalla (`plano k=0.3`) recedía a **73.3°** y el cristal (`prisma a=35`) a **35.0°**,
treinta y ocho grados—. Cuando las piezas no comparten mundo, meterlas en uno **obliga** a
cambiar el dibujo: ese cambio *es* el arreglo. Confundir las dos situaciones llevaría a
perseguir un 0 px imposible o, peor, a "conseguirlo" conservando el defecto.

### `plane3d` cuesta cero cambios de backend, y por qué

`Matrix::ellipse_frame` representa una elipse por **centro + semidiámetros conjugados**
`P(t) = C + u·cos t + v·sin t`, que es literalmente la forma cerrada de la proyección ortográfica
de un círculo del espacio (`u`, `v` = proyecciones de la base del plano por el radio). Los tres
backends ya la consumen desde la reconstrucción de arcos del 2026-07-27. Así que `plane3d` es un
`Stmt` que empuja esa matriz con `OPMPUSH`/`Transform` —como ya hace la sentencia de
transformación— y enciende `using_ellipse`; un `circle(r)` dentro sale como la elipse **exacta**.
Y el `from`/`to` de un `arc` sigue siendo ángulo **del plano**, lo que hace que recortar por
visibilidad se escriba solo. `xyz()` devuelve un `Value::LIST` de dos, el mismo mecanismo de
`point_at`: **la gramática no se tocó**.

**Ejes: `z` = profundidad** (x derecha, y arriba, z hacia el observador). Se eligió porque hace
de `view3d(azimuth=0, elevation=0)` la **identidad** — la vista frontal es el default y no un
caso especial. Verificado a 0 px contra el dibujo plano de siempre.

📌 **El ocultamiento de la mitad trasera salió en forma cerrada**, como en `orbita_polar`: un
punto se ve si `P·w > 0`, y sobre un círculo eso es `A + B cos t + D sin t > 0`, o sea un solo
`acos`. Los cortes **caen sobre el limbo por construcción** (el borde de visibilidad es el plano
`P·w = 0`, y su intersección con la esfera ES el limbo). Para un meridiano `A = 0` ⇒ media
elipse exacta; para un paralelo `A/M = tan(lat)·tan(elev)`.

### Fase C: retirar una struct también es trabajo

`plano` **se fue**: era `plane3d` con menos generalidad y una cizalla propia horneada. `prisma`
pasó a tres planos de la escena con `pos=[x,y,z]` (`at=` sigue siendo palabra de colocación,
§8), y entró `lamina`. ⚠️ **El plan decía mal que `fig10-2v3` fuera oráculo**: no usa la
biblioteca, tiene su propio `shear`. El único cliente es `fig2-7b-v3`.

📌 **Y el puerto salió MÁS FIEL al original publicado, no menos.** Una pantalla perpendicular al
haz es un plano y-z, y en las dos proyecciones el eje y va vertical en la página: la pantalla
tiene lados **verticales** y arriba/abajo inclinados, que es lo que muestra `meta/fig2-7b.png` y
lo contrario de lo que producía `plano`. La pieza llevaba años **girada 90° en carácter**
respecto de su fuente, y no se había visto porque no había con qué compararla. La cámara se
**despejó del `.png`** (borde de la pantalla → `angle=44°`; razón del anillo, que vale
`f·cos(angle)` → `foreshorten=0.375`): dos medidas independientes que caen sobre la misma
cámara, lo que no estaba garantizado en un dibujo a mano.

### `tools/ver.sh`, y las dos cosas medidas que codifica

Las ocho compuertas cazan **clases** de fallo; ninguna contesta «¿se ve bien?». **(1)** Un SVG de
MetaGráfica hay que rasterizarlo con un **navegador**: `rsvg-convert` e Inkscape ignoran el
`@font-face` de LM Math y caen a una sans, o sea que mienten sobre la tipografía matemática (una
ρ correcta se ve como «ø»). **(2)** `--diff` es del **mismo formato**: entre backends el
antialiasing deja 6333 px de ruido contra los 524 de un rótulo desplazado 1.4 pt — la señal
queda debajo del ruido, y por eso la paridad entre backends se cuenta por operadores (Capa 3) y
no por píxeles. Dentro de un formato el piso es **0 px exactos**. No sustituye al golden, que es
más sensible: contesta la que el golden no puede, «los bytes cambiaron a propósito, ¿cambió el
dibujo?».

### Tres hallazgos, todos de escribir una figura de verdad

- 🐞 **Un `arc` de barrido CERO tumba el PDF entero** (libharu 0x1051); EPS y SVG lo toleran.
  Es exactamente `to == from`. Importa porque un barrido cero es la salida **natural** de
  recortar por visibilidad y significa «no se ve nada», que es legítimo. Ninguna compuerta lo
  caza: sin PDF escrito no hay golden que comparar.
- **`scale sx sy` a media línea** no toma `sy`; la salida —`scale sx (sy)`— vive solo en un
  comentario del código, y el error dice «variable no definida: shear», señalando una línea
  correcta.
- **La fuente math del SVG no lleva lista de respaldo.** Exposición baja (la ruta de publicación
  es un navegador y sí la carga); mejora de robustez, no bug de salida.

---

## 2026-08-01 — El arco de barrido cero, y la compuerta que no podía verlo

Cierra el primero de los tres hallazgos de ayer, que era el que bloqueaba a los demás: la
figura `angulo_solido.mg` no podía entrar a ningún lado mientras necesitara un `if` para
esquivar un bug del motor.

### El bug: la salida temprana estaba en el renglón equivocado

`arc_bezier` (`src/PDFDisplay.cpp`) abría con `if (sweep == 0.0) return;` **antes** de emitir
el `MoveTo` inicial. Con eso el path quedaba **vacío**, y el `Stroke` que hace quien llama
reventaba con `HPDF_PAGE_INVALID_GMODE` (0x1051) — el manejador de errores de libharu es fatal
a propósito (el primer error deja el documento inválido), así que un arco degenerado en
cualquier rincón de la figura costaba el PDF **entero**, con exit 1 y sin archivo.

El arreglo es mover la salida **debajo** del `MoveTo`/`LineTo`. Así el arco de barrido cero **no
traza nada pero sí deja la pluma en su punto de inicio**, que no es una invención: es lo que ya
hacían los otros dos, y por eso no fallaban. PostScript `arc` con `start == end` añade el punto;
SVG omite el comando `A` de extremos idénticos —lo dice su especificación— y conserva el `M`/`L`
que lo precede. El PDF era el único que se quedaba sin nada que trazar.

Se verificaron los **tres caminos** del constructor de paths, que son estados distintos de
libharu y no uno: arco suelto, arco como **primer** trazo de un `compound` (abre con `MoveTo`) y
arco **en medio** de uno (se une con `LineTo`). Los tres backends salen con la misma estructura
de operadores.

### Lo que costó más que el bug: la compuerta no alcanzaba a verlo

La prueba obvia era un fixture en `test/errors/`, y ahí apareció el problema de fondo: **el
harness de errores compila solo a SVG**. Un bug que vive en PDF le es invisible por
construcción. Y las otras compuertas, menos: sin archivo PDF escrito no hay golden que comparar
ni tres salidas que confrontar en la Capa 3. El bug no estaba en un hueco entre compuertas —
estaba en un punto ciego que **ninguna** cubría.

Se amplió `EXPECT_NO_WARN` para compilar a los **tres** backends. Y solo ése: los fixtures
fatales abortan en el parser, antes de que el backend importe, así que triplicar sus corridas
sería gasto sin cobertura. El razonamiento es que `EXPECT_NO_WARN` afirma *«esto es legítimo y
compila limpio»*, y esa afirmación no está completa en un solo backend. La clase de fallo que
abre —un backend que **aborta** donde los otros dos toleran— es justo la que se le escapa a todo
lo demás.

Verificado por el método de siempre, reintroduciendo el bug: `errfail=1` señalando `[pdf]`, con
los 78 goldens y las otras siete compuertas en verde. Esa asimetría **es** la demostración de
que la compuerta nueva mira algo que las demás no.

### La guarda se quitó, y ésa era la prueba de verdad

`angulo_solido.mg` esquivaba el bug con un `if tc > 0.001` alrededor de sus paralelos. Se quitó:
el SVG sale **byte-idéntico**, y EPS y PDF difieren únicamente en los cinco pares
`gsave`/`grestore` que abría el propio `if` — o sea cero cambio de dibujo, y la diferencia que
queda es la huella del alcance de estado que se fue. La figura ya no pierde su PDF al subir la
elevación (probada a 42°, donde un paralelo queda entero detrás del globo). `arcparity.py` pasa.

Que un paralelo entero oculto dé barrido cero **no es un caso a esquivar**: es la respuesta de la
cuenta. «No se ve nada» es un resultado legítimo de recortar por visibilidad, y el motor tenía
que aceptarlo sin que el autor lo envolviera en un condicional — sobre todo si la figura va a
entrar al corpus, donde el `if` habría quedado enseñando a esquivar un bug.

---

## 2026-08-01 (bis) — Fase D: la referencia aprende 3-D, y `docfail` cobra su primer ejemplo del plan

**§13 «Escenas pseudo-3D»**, nueva y en los dos idiomas. Contenido: la convención de ejes y por
qué es ésa, las dos proyecciones con sus fórmulas y los casos de comprobación que orientan
(θ=φ=0 identidad, φ=90° planta), `plane3d`, `xyz()`, el footgun del doble transform y las piezas
de `lib/pseudo3d.mg`.

### Dónde ponerla, y qué se renumeró

Entró **después de §12 Bibliotecas**, no después de §9 Transformaciones —que es donde encaja
conceptualmente, porque `plane3d` es una transformación—, por una razón concreta: ahí habría
renumerado seis encabezados y nueve referencias cruzadas **en dos idiomas**, y después de §12
renumera tres. La adyacencia con Bibliotecas tampoco es arbitraria: `lib/pseudo3d.mg` se
describe en §12 y ahora se apoya en §13.

Lo que sí hubo que barrer son las **anclas**: diez `#14-errores-comunes` que el renumerado dejó
apuntando a nada. Un enlace roto en Markdown no falla, solo no lleva a ningún sitio — y ninguna
compuerta los mira. (Anotado como candidato barato: `grep -o '(#[0-9]' vs los encabezados.)

Se tocaron además dos sitios fuera de la sección, y los dos importan más de lo que parecen: la
**referencia rápida** de §16, que es la tabla que alguien consulta sin leer nada más, y el «**No
hace 3D**» de §1 — que es de lo primero que lee alguien de fuera y a partir de hoy es medio
falso. Ahora dice qué es y qué no: una cámara que proyecta, sin superficies ocultas ni
iluminación.

### `docfail` cobró su primer ejemplo del plan, y el hallazgo no era de 3-D

El ejemplo `text("CIV") { xyz(3*d, 0, 5*d) }`, copiado tal cual de §4.5 de `plan_pseudo3d.md`,
**no compilaba**. `text` validaba la paridad de sus coordenadas en **parse-time contando
términos**, así que un punto `[x,y]` contaba como **uno** y el diagnóstico decía «número impar de
coordenadas (1)» señalando una línea perfectamente correcta.

Lo revelador es que **no era un hueco del 3-D**: `text("A") { point_at(&p, 0.5) }` fallaba
exactamente igual, y rotular un punto calculado sobre una curva es de lo más natural que se
puede querer. Las primitivas aceptaban puntos desde siempre (`PrimStmt::evalPath`); `text` era
la excepción, y nadie lo había notado porque quien tropieza parte el punto a mano en dos
expresiones y sigue. Se arregló difiriendo la paridad a eval-time, igual que las primitivas.

Eso obligó a **mudar una comprobación de fase**, que es justo cuando una comprobación se pierde
sin que nadie lo note. De ahí los dos fixtures y no uno: `text_punto_calculado.mg` fija que
compile, y `text_impar.mg` fija que el error de coordenada impar **siga existiendo** en su fase
nueva. `coords_impares.mg` vigila el de las primitivas y no habría dicho nada.

📌 El plan había escrito ese ejemplo marcándolo como ilustrativo, y ahí estuvo bien: a
`docs/plans/` no lo compila nadie, y por eso el plan dice explícitamente que la documentación va
en la **referencia**. El valor de la compuerta no es que la documentación esté bien escrita: es
que una afirmación falsa sobre el lenguaje no sobreviva a su primer commit. Un humano tropieza y
desconfía del documento; un modelo obedece.

### Un límite de `docblocks.py`, anotado

Un bloque ```octave **dentro de un blockquote `>`** no se extrae bien: el `> ` se cuela en el
fuente y el compilador se atraganta con él. Salió al documentar de paso la regla `scale sx (sy)`
—el menor que quedaba anotado en `PENDIENTES.md`—, y la salida fue poner esos ejemplos **en
línea**, que es como el resto del documento escribe sus avisos. No se tocó el extractor: hoy no
hay ningún otro bloque en esa posición, y el estilo del documento no la pide.

---

## 2026-08-01 (ter) — La primera figura pseudo-3D entra al corpus

`angulo_solido` es el ejemplo 27: **`ok=81`**, ocho compuertas en verde. Reproduce la fig. II-4
de Lira (proyección del ángulo sólido) y es la única del corpus que ejercita `view3d`, `plane3d`
y `xyz()` — si sale, las tres se quedan sin una sola prueba. Aporta además el caso duro de la
invariante (c) de la Capa 3: sus elipses tienen semidiámetros conjugados **genuinamente
oblicuos** (`u·v ≠ 0`), que es donde los tres backends toman caminos distintos —EPS traza con
matriz, SVG resuelve un SVD 2×2, PDF transforma puntos de control—.

### El detalle que la separaba del original, y por qué el camino evidente no sirve

En la figura publicada un meridiano parte el casquete por la mitad. Conseguirlo **no** es poner
el casquete sobre el plano de un meridiano (`gam = lam`): ese plano corta el disco por su centro
en el ESPACIO, cierto, pero la circunferencia dibujada va a radio 1 mientras el centro del disco
está a `rho = 0.62`, así que el arco pasa **por encima**, descentrado unos 0.29. Es la trampa
natural del problema: la condición correcta en 3-D no es la condición correcta en la página.

Lo que hace falta es que el arco cruce el centro **proyectado**, y eso no es un plano sino un
**punto de la esfera**: el rayo visual que pasa por el centro del casquete la corta en dos
puntos, y el **delantero** —el que no se oculta— fija la longitud del meridiano que hay que
dibujar,

    |C + s·w| = 1   ⟹   s = −(C·w) + √((C·w)² + 1 − ρ²)

📌 **Y lo que midiendo apareció:** el meridiano de 135° **ya pasaba** por el centro proyectado,
con 0.0067 de error, o sea prácticamente exacto — **pero en su mitad oculta**, que es justo la
que la figura recorta. El problema nunca fue la geometría; era de qué lado caía. Sin medirlo, lo
más probable habría sido mover el casquete a ojo hasta que se viera bien, que es exactamente lo
que esta figura existe para no hacer.

**Qué parámetro gastar fue la decisión de modelado:** se movió la **fase de la retícula**, no el
casquete. La fase de los meridianos es libre —nada en la física elige la longitud cero— mientras
que la posición del casquete es el asunto de la figura. Y como `lam0` sale de la cámara, la
propiedad **sobrevive a cambiarla**: verificado a 35°/38°, el meridiano sigue partiendo el
casquete. Un número puesto a ojo no lo haría, y esa es la tesis entera de la figura.

### Ni prefijo ni subcarpeta: la familia se distingue en la galería

Se consideraron las dos formas de marcar que ésta es «de las 3-D». Ninguna se sostuvo:

- **Prefijo `pseudo3d_`** — choca con la regla de nombres del proyecto: los ejemplos se llaman
  por su **asunto**, no por su técnica (`franck_condon`, `turning_points`, `elevacion_solar`), y
  por esa lógica `quickstart` sería `plot_quickstart` y `fig2-1` sería `struct_fig2-1`. Trae
  además un problema de frontera sin final: `orbita_polar` y `gravitacion_orbita` ya son escenas
  espaciales resueltas con trigonometría, y habría que decidir si entran.
- **Subcarpeta `examples/pseudo3d/`** — cuesta cuatro piezas de maquinaria **plana**, y una de
  ellas falla en silencio: `make install` usa `install -m 644 examples/*.mg`, así que no las
  instalaría. Las otras tres son la profundidad `examples/../lib` —que ese layout existe para
  garantizar, y que pasaría a tener dos convenciones conviviendo—, el `glob("*.mg")` de
  `galeria.py` y el `cd "$EXDIR"` de `run.sh`. Todo arreglable; ninguna razón para hacerlo.

La distinción se puso donde un lector la consume: un **grupo editorial** «Escenas pseudo-3D» en
la galería, que es el mecanismo que ya existía para esto y que costó una entrada en `GRUPOS`.
Queda además junto a §13 de la referencia, que es a donde salta quien vea la tarjeta.

---

## 2026-08-01 (quater) — `asin`/`acos`/`atan`, `deg`/`rad`, y la guarda que faltaba en `sqrt`

Salió de una pregunta de Alejandro —«¿valdría la pena implementar `acos` y simplificar el
código de algunas figuras?»— y la respuesta corta es sí, pero **no por lo que la pregunta
suponía**. El ahorro de código es de dos líneas en todo el corpus. La razón real es otra.

### El rodeo no era feo, era inseguro

La referencia **enseñaba** el rodeo en §14: «no hay `asin` ni `acos`, pero `atan2` los
expresa». Medido:

```
q = 1.3
t = atan2(sqrt(1 - q*q), q)     →  <circle cx="-nan" cy="-nan">, exit 0
```

`sqrt` no tenía guarda de dominio —`ln` sí—, así que `sqrt(negativo)` devolvía NaN callando,
`atan2` lo propagaba y las coordenadas salían `-nan` con **código 0 y archivo escrito**. Es
exactamente el modo de falla que `evalError` se volvió fatal para eliminar el 2026-07-15,
sobreviviendo en este rincón. En la prueba solo lo delató el aviso de lienzo en blanco, y
porque *todo* era NaN; con un punto malo entre cien no habría dicho nada.

O sea que la documentación estaba recomendando la forma insegura de escribir un ángulo. Eso es
lo que decidió el cambio, no la legibilidad.

Entran entonces **`asin`, `acos`** (con guarda de dominio al estilo de `ln`), **`atan`** de un
argumento —`atan2(y,1)` lo expresa, pero quien lo busca lo busca por su nombre— y la **guarda de
`sqrt`**, que es la que cierra la clase entera y no solo este rodeo. Se eligió error DURO y no
tolerar un −1e−16 de redondeo: la cultura del proyecto es que el autor acote a mano cuando la
geometría lo pide (el `clamp` de `angulo_solido` es justo eso, y **es** geometría, no un parche).
El corpus entero pasa con la guarda puesta, que es la evidencia de que no hay falsos positivos
hoy.

### `deg` y `rad`, con la constante del motor

Quince conversiones `* 180 / pi` escritas a mano en el corpus, **diez en una sola figura**.
Entran `deg` y `rad` usando `deg2rad` de `matrix.h` —la misma constante que usa el compilador,
no una copia—, que fue la condición que puso Alejandro y resultó ser más que higiene.

### Lo que destapó: el nº de segmentos de un arco lo decidía el ruido

Al portar `angulo_solido` a `deg`/`rad` la salida se movió, y no por donde se esperaba. El SVG
salió **byte-idéntico** en las dos figuras; el PDF de `angulo_solido` no: un meridiano pasó de
**3 segmentos de Bézier a 2**.

La causa es que `arc_bezier` usa `ceil(|barrido| / 90)`, de modo que un arco de **exactamente
180°** cae justo en la frontera. Con `v0 = psi − 90` y `v1 = psi + 90`, la resta
`(psi+90) − (psi−90)` **no** da 180 exacto en coma flotante para cualquier `psi`: daba
`180.00000000000003`, y ese ε de más pedía un tercer segmento. Con `deg()` el barrido sale
exacto y quedan dos, que es lo que la regla pretende.

Medido con `tools/ver.sh --diff` (mismo formato, piso de ruido 0 px): **471 px**, todos
antialiasing a lo largo de esa única curva, sub-píxel. El dibujo es el mismo. Anotado en
`PENDIENTES.md` junto al ítem de las constantes de Mortensen, porque es del mismo vecindario:
si algún día se toca `arc_bezier`, ahí está el argumento de que esa frontera merece un epsilon.

📌 Vale la pena quedarse con la forma del hallazgo: **el tercer segmento era un accidente**, y
por casualidad daba un poco más de precisión que la regla. Nadie lo habría encontrado buscándolo;
apareció porque un cambio que se creía cosmético movió bytes y hubo que explicar por qué.

### Las pruebas

Cuatro fixtures nuevos (`err_ok` 47 → 51): `dominio_acos`, `dominio_asin` y `dominio_sqrt` fijan
que aborten con su mensaje —van los tres porque son **tres guardas distintas** en el código y
una podría perderse sin que las otras lo noten—, y `deg_rad` fija que el par exista y compile en
los tres backends, cerrando el círculo dentro del propio fixture (`deg(rad(x))` devuelve `x`).

La referencia perdió el ⚠️ que enseñaba el rodeo y ganó, en los dos idiomas, la lista nueva de
funciones, el puente grados/radianes y un aviso de que las cuatro funciones con dominio
**abortan** — con el porqué, que es que un NaN en una coordenada no hace ruido.

---

## 2026-08-01 (quinquies) — `sine` deja de tragarse sus atributos, enrutándola por `PrimStmt`

Lo destapó `onda_3d.mg`, el ejercicio preliminar de la onda electromagnética:
`sine(half_cycles=1, amplitude=1, fill="#ffcdcd")` compilaba sin una queja y salía
`fill="none"`. Y no era solo `fill`: `parseSineArgs` aceptaba **cualquier** nombre sin
validarlo, y `SineStmt::exec` solo leía la geometría y empujaba una `Polyline` pelada, así que
`color=`, `line_width=`, `dash=` y `marker_*=` corrían la misma suerte.

Es **la misma clase de bug que el proyecto ya había cerrado dos veces** —el no-op mudo del
argumento nombrado, que hace que un typo parezca puesto y no haga nada—. `sine` se libró de
aquellas dos pasadas por una razón estructural y no por descuido: **tiene parser propio**
(`parseSine`), no pasa por `PrimStmt`, y por eso no heredó `isKnownPrimAttr`. Vale la pena
anotarlo como patrón: cuando un constructo se sale del camino común, hereda los bugs que el
camino común ya arregló.

### La decisión, y por qué (a) y no (b)

Había dos salidas: **(a)** que `sine` honre los atributos como todas las demás, o **(b)** que
rechace los que no entiende. Alejandro eligió (a), que era también lo que apuntaba la evidencia:
`bezier(&p, fill=)` **sí** los honra, y tener dos conductas para la misma curva —una que rellena
y otra que no— es lo confuso.

### Cómo, sin duplicar el aparato

En vez de copiar en `SineStmt` las diez líneas de estilo de `PrimStmt`, `parseSine` **arma un
`PrimStmt`** de nombre `"sine"` cuyo `pathArg` es la onda. La pieza que lo hace barato ya
existía: `PathSine`, el generador que servía al álgebra de trayectos (§9). Los nombrados se
reparten en el parser —`half_cycles`/`amplitude`/`phase`/`squared` al generador, el resto a
`PrimStmt`— y `SineStmt` desaparece.

Con eso `sine` hereda de una vez tres cosas y no una: el estilo por-primitiva **con su alcance**
(`gsave`/`grestore`), el **`closed=`** —que es justamente lo que vuelve rellenable una onda— y
la **validación** contra la lista blanca. Ese reparto es además lo que hace que un
`half_cicles=` mal escrito ya no se pierda: lo que no es geometría llega a la lista blanca y se
rechaza por su nombre.

**Cero churn en los 81 goldens**, que es la comprobación de que el enrutado no cambió el camino
sin atributos: cuando no hay ninguno, `attrs` queda vacío y se emite exactamente lo de antes.

### La cobertura, que son dos cosas distintas

Una compuerta de errores puede fijar que el typo se rechace, pero **no** que el atributo surta
efecto —para eso hace falta un golden—. Así que van las dos: `test/errors/
sine_atributo_desconocido.mg` para el rechazo, y **`sines.mg`** —la lámina de referencia de
`sine`, su casa natural— gana un grupo con una onda **rellena** (`fill=` + `closed=`), una
**morada gruesa** (`color=` + `line_width=`) y una **discontinua** (`dash=`, que hereda el verde
ambiente: el ejemplo enseña de paso que un atributo por-primitiva anula uno solo del estado, no
todos). `docs/img/sines.svg` se regeneró: es cara pública.

📌 **Queda abierto el otro hallazgo de `onda_3d`:** `polygon(&p)` sobre una curva generada toma
los puntos de control como vértices y rellena una cometa. La conducta es defendible; lo que
falta es una línea en §10 y otra en §13 diciendo que para rellenar una curva generada va
`bezier(&p, fill=)`.

---

## 2026-08-01 (sexies) — `onda_electromagnetica` al corpus, y el ejercicio se descarta

Segunda figura pseudo-3D del corpus: **`ok=84`**, 28 ejemplos. Reproduce la fig. II-1 de Lira —E
y B en planos perpendiculares— y cubre exactamente lo que `angulo_solido` no: un **generador**
(`sine`) y un **relleno** dentro de un `plane3d`, que es la promesa de §13 de la referencia —«ahí
dentro funciona el dibujo 2-D de siempre»— que hasta hoy no tenía una sola prueba, y
**marcadores bajo una matriz no conforme**.

Esto último merece anotarse porque era una pregunta abierta, no una casilla: los marcadores bajo
una matriz que no conserva ángulos son de la familia de `plan_anisotropia.md`, la más recurrente
del proyecto. **Sale limpia**: las puntas de los peines de E salen verticales —su dirección es
`proj(ŷ) = (0, cos φ)`— y las de B arriba-derecha, `proj(−ẑ)`. Ahora hay una figura del corpus
que lo vigila.

### Las dos amplitudes son distintas, y el factor se deriva

El plano de B es el horizontal, que la cámara escorza. Con la misma amplitud que E, B saldría
más corto y la figura **diría algo falso**: que un campo es menor que el otro. Se pide que las
dos se vean igual de largas y el factor se despeja de la cámara:

    ampb = amp · cos(el) / hypot(sin(az), cos(az)·sin(el))

Lo comparable en el dibujo es la **longitud**: E y B tienen unidades distintas y su razón física
no es dibujable, así que igualar lo que se ve es la lectura honesta. Y como sale de la cámara,
sigue valiendo si se cambia — la misma propiedad que `angulo_solido` con la fase de su retícula.

📌 **La cota de λ va DENTRO del plano de E, no en la página.** Así queda paralela al eje —que
desciende con esta cámara— y sus dos patas miden lo mismo sin una sola cuenta: bajo `plane3d` un
segmento vertical del plano se proyecta con la misma longitud sea cual sea su x. Verificado
porque *pareció* que no: a ojo la pata izquierda se veía más larga, y midiendo en el SVG salieron
26.458 y 26.457 pt. La lección es la de siempre al revés — mirar destapa defectos, pero también
inventa alguno; el que sobrevive es el que se mide.

### El ejercicio se descarta, habiendo servido

`onda_3d.mg` (de `waves.png`) se escribió como ejercicio preliminar y **se borró** al existir la
figura buena: era la misma escena sin peines, sin cota y sin rótulos. No se pierde nada porque lo
que valía ya está capitalizado en otra parte — la cámara medida quedó en la bitácora, y los **dos
hallazgos de motor que produjo** (que `sine` se tragaba sus atributos, y que `polygon(&p)` sobre
una curva generada rellena una cometa) están arreglado el primero y documentado el segundo.

Es el mismo criterio de la política V1: antes de borrar, lo que debe sobrevivir son las
**medidas**, no el archivo.

### De paso, el segundo hallazgo cerrado

§10 de la referencia gana, en los dos idiomas, el aviso de que para **rellenar una curva
generada** va `bezier(&p, fill=)` y no `polygon(&p, fill=)`. Lo que lo hace digno de un ⚠️ y no
de una nota al pie es que **nada avisa**: las dos son lecturas legítimas de la misma lista de
puntos —vértices contra puntos de control—, así que el error no falla, dibuja otra cosa.

---

## 2026-08-01 (septies) — `irradiancia`: la silueta no necesitaba motor, y el ángulo se dibuja donde vive

Tercera figura pseudo-3D del corpus (`ok=87`, 29 ejemplos), y con ella la **estrategia E** de
`plan_pseudo3d.md` queda resuelta. ⚠️ **El plan decía que E pedía «geometría nueva» en el motor.
Era falso.**

### La derivación, que cabe en veinte líneas de `.mg`

La proyección restringida al plano de la base es una **afinidad**, y la tangencia es invariante
afín. Así que no hay que resolver «tangente a una elipse desde un punto» en la página: se
**retro-proyecta el ápice al marco de la base** —un 2×2— y allí el borde vuelve a ser un
**círculo**, donde la tangencia es de secundaria: `θ = atan2(b,a) ± acos(r/D)`.

📌 Lo que hace la construcción limpia es el paso final: los puntos de tangencia se devuelven al
ESPACIO y las generatrices se dibujan con `xyz()` en sus dos extremos, **porque son rectas de
verdad del cono**. La retro-proyección solo sirvió para encontrar el ángulo, no para dibujar.

El cilindro que pedirá `fig18-5` es el hermano fácil: dos círculos iguales en planos paralelos
comparten marco, así que las tangentes comunes tocan en `atan2(s) ± 90°`, sin `acos` siquiera.

Verificado **dos veces**: numéricamente sobre seis configuraciones aleatorias —cámara, ápice,
centro y una base `u,v` deliberadamente no ortonormal— la elipse nunca cruza la generatriz
(≥ 3e−10) y la toca (≈ 2e−9); y **dentro de la propia figura**, porque `dΩ` es la sección del
cono a una fracción del recorrido y sale tangente por construcción. Si la derivación se rompe,
deja de estarlo y se ve.

⚠️ **Y la pieza que lo destrabó llegó por otro camino:** `acos` se añadió esa misma mañana
porque el rodeo `atan2(s, sqrt(1-s*s))` que la referencia enseñaba producía `-nan` en silencio.
Cuando se escribió la Fase F, `acos` no existía — que es probablemente por qué E parecía pedir
motor.

### El ángulo se dibuja en su plano, y eso es mejor que el original

El original marca φ con una **flecha doble plana**, en el papel. Eso miente un poco: el ángulo
entre dos direcciones proyectadas no es la proyección del ángulo del espacio. Aquí el arco vive
en el plano que contiene a n̂ y al eje, con marco `u = n̂` y `v =` la componente del eje
perpendicular a n̂ — y entonces se escribe `from=0 to=fid`, en grados y sin convertir nada.

📌 **La diferencia se midió sin buscarla.** Al colocar el rótulo de φ en la bisectriz **del
espacio**, cayó encima de la flecha de n̂: la proyección tampoco conserva la bisección de un
ángulo. Es la misma razón por la que el arco tiene que ser geométrico. El arco mide; el rótulo
solo señala, así que ése sí va en la bisectriz de la página — y bisecando contra la
**generatriz** más cercana, no contra el eje, porque el hueco libre lo bordea el cono (medido
desde P: n̂ a 90°, generatriz a 75.7°, eje a 63.5°).

### Dos veces la misma lección de método

Durante esta figura leí mal los píxeles **dos veces** y la medición me desmintió las dos: las
patas de la cota de λ (que parecían desiguales y median 26.458 y 26.457 pt) y el final del arco
de φ (que parecía terminar en la generatriz y termina en el eje, 63.540° los dos).

Es el contrapeso a la lección de `ver.sh`: **mirar destapa defectos que las compuertas no ven,
pero también inventa alguno**. El que sobrevive es el que se mide.

---

## 2026-08-01 (octies) — `\hat` y `\vec`, dibujados; y §13 gana su regla de decisión

Dos cosas, y van juntas por el archivo que comparten (la referencia), no por el tema.

### La tabla de §13: la referencia tenía los hechos y no la regla

Alejandro preguntó si las tres figuras pseudo-3D estaban bien explicadas para alguien de fuera.
Medido: **§13 no hacía ni una referencia a un ejemplo**, contra **22** en el resto del documento
— justo la sección donde un ejemplo trabajado más falta. Y la regla de decisión (qué alcanzar
para cada pieza de la figura) existía, pero vivía en `docs/plans/plan_pseudo3d.md`: material de
mantenedor, que ninguna compuerta compila y que `make install` no reparte.

Es **literalmente el hallazgo de la condición 4** del 2026-07-28: todos los hechos, ninguna
regla de decisión, y el modelo eligiendo la herramienta equivocada. §13 contestaba «cómo se
escribe `plane3d`», no «qué uso para esto». Entró una tabla de seis filas —cada una con el
ejemplo que la demuestra— y un «por dónde empezar». Ahora §13 cita a los tres (2/5/2).

### `\hat` y `\vec`: el acento se dibuja, y hay una razón

`irradiancia` entró al corpus con el sombrero de n̂ hecho a mano: una polilínea de tres puntos
con desplazamientos literales. Geometría puesta a ojo haciendo de tipografía, en la figura que
presume de no medir nada a ojo.

**Lo que decidió el diseño fue un dato, no un gusto.** Meter U+0302 al subset de LM Math no
habría bastado: un acento combinante tiene **avance cero** y se posiciona con las tablas
GPOS/MATH de la fuente. MG no tiene motor de shaping —coloca glifos por ancho de avance— así
que el código de posicionado hay que escribirlo **por los dos caminos**. Lo único que cambia es
de dónde sale la forma de la marca. Siendo así, la geometría cuesta estrictamente menos: no
toca el subset, no toca la ruta PUA del PDF, y escala con `font_size` por construcción.

Es además el criterio que el proyecto ya había aplicado: la raya de `\frac` es un trazo
(`Display::fracRule`), no un glifo — como en TeX, que también la dibuja.

**Cómo:** `Accent` es una `Fraction` con un hijo. Reusa toda la mecánica que `\frac` construyó
—composición inline con neto cero alrededor del hijo, medición de extent vertical, `TextLine`
como contenedor— y añade `Display::penSegment`, que es `fracRule` generalizado a un trazo
cualquiera. Un circunflejo son dos segmentos; una flecha, tres.

📌 **La marca se dimensiona por el ancho de la base**, así que sobre una letra ancha sale ancha
— lo que en TeX obliga a pedir `\widehat` aparte.

⚠️ **Y una heurística acotada, que conviene conocer antes de tocarla.** `childVExtent` usa
`kGlyphAscent`, que es altura de MAYÚSCULA, porque no hay métricas verticales por glifo. Sobre
una minúscula sin ascendente —`n̂`, `r̂`, `v̂`: justo el caso de la física— eso dejaba la marca
flotando un cuarto de em de más. La corrección baja a la altura de la equis **solo** cuando la
base es una letra suelta, sin script y de las que no suben; cualquier otra cosa conserva el
extent completo, que nunca queda corto.

**Cero churn** en los 87 goldens salvo `irradiancia`, que es donde se cobró el premio: el
sombrero dibujado a mano se fue y quedó `text("$\hat{n}$")`.

La familia se queda en dos a propósito. `\bar`, `\tilde` y `\dot` entran cuando una figura los
pida — la regla de demanda de siempre.

---

## 2026-08-01 (nonies) — `cono` y `cilindro` a la biblioteca, y una compuerta que probaba la máquina

Extraídas a `lib/pseudo3d.mg`, **después** de que `irradiancia` probara la receta en los tres
backends y no antes: es el método que funcionó con `plane3d`, donde la abstracción nació como
abreviatura de algo que ya andaba.

`cono` y `cilindro` toman `axis`, el vector que va de `pos` al otro extremo — lleva dirección y
longitud juntas, así que no hay parámetro de altura. El cilindro resultó el hermano fácil: dos
círculos iguales comparten marco, así que sus tangentes comunes tocan a `atan2(s) ± 90°`, sin
`acos`.

### La extracción se verificó portando la figura, y luego se revirtió

`irradiancia` se reescribió sobre `cono(...)` y `ver.sh --diff` dio **16 px**, que resultaron ser
**dos motas en los puntos de tangencia**: ahí se cruzan la elipse de la base y las generatrices, y
lo único que cambió fue el orden de pintado. Geometría idéntica ⇒ extracción fiel.

Y aun así se **revirtió**, por una razón que conviene registrar: `irradiancia` necesita los
puntos de tangencia para colocar el rótulo de φ, y **una struct de MG no puede devolver lo que
calculó**. Llamando a `cono` tendría que recalcularlos igual, así que la figura se quedaría con
la cuenta *y* la llamada. Se queda inline, que además es lo que §13 promete al mandar ahí «para
ver la derivación»; la biblioteca sirve a quien solo quiere la forma.

⚠️ **Consecuencia: `lib/pseudo3d.mg` sigue sin cliente en el corpus.** Cuatro piezas que ninguna
figura compila. Anotado en `PENDIENTES.md`; lo cerrará `fig2-7b` o `fig18-5` cuando alguna entre.

### Y el hallazgo de verdad: `docfail` estaba probando la máquina, no el repo

Al documentar las piezas nuevas, el bloque ```octave de §12 **falló** diciendo que `prisma` no
tiene `pos=`. Pero sí lo tiene — desde la Fase C.

La causa: `docblocks.py` compila el bloque en un directorio temporal y copia ahí las
bibliotecas, de modo que `include "pseudo3d.mg"` (nombre a secas) resuelve. Pero
`include "../lib/pseudo3d.mg"` —la forma que usa un ejemplo del corpus, y que la referencia
enseña— **no resolvía**, y caía a la búsqueda instalada (`-DMG_LIBDIR`). Estaba compilando
contra `/usr/local/share/metagrafica/lib/`, una copia de dos días antes con el `prisma`
**anterior** a la Fase C.

O sea que la compuerta habría **bendecido una API que el repo ya no tiene**, y en una máquina sin
`make install` habría fallado por no encontrar el archivo. Ninguna de las dos cosas tiene que ver
con lo que el bloque afirma.

Arreglado copiando las bibliotecas **dos veces** —al lado del bloque y en un `lib/` hermano— y
compilando el bloque en un subdirectorio, para que las dos formas de `include` resuelvan contra
el árbol. La prueba está en las dos corridas: antes fallaba contra el `prisma` instalado, después
pasa contra el del repo.

📌 Es la tercera vez en el día que una compuerta resulta estar mirando el sitio equivocado (las
otras dos: el harness de errores compilando solo a SVG, y §13 sin una sola referencia a un
ejemplo). El patrón que las une es que **ninguna fallaba**: había que preguntarles qué estaban
mirando.

---

## 2026-08-01 (decies) — `fig2-7b`: el original no es coherente consigo mismo, y se queda fuera

Alejandro señaló que las dos piezas pseudo-3D de la figura están simuladas de formas distintas, y
que la pantalla no es un paralelogramo en un espacio afín. **Las dos cosas son ciertas, y se
midieron.**

### La medición

Con las dos aristas verticales de la pantalla bien localizadas (mi primer intento las buscó con
extremos de `x±y` y capturó otra tinta — dio 0.845, y **estaba mal**):

| | |
|---|---|
| lado lejano | 415 px |
| lado cercano | 602 px |
| **razón** | **0.689** (un paralelogramo daría 1.000) |
| aristas superior / inferior | −28.54° / +28.80° — **convergen** |
| **punto de fuga** | **(353, 366)** |
| el cristal ocupa | x 300..439, y 320..449 |
| centro de la pantalla | y = 368 |

📌 **El punto de fuga cae DENTRO del cristal, a la altura exacta del centro de la pantalla.** La
pantalla está construida como la ve el punto de dispersión: la perspectiva no es adorno, es el
cono de difracción abriéndose. Y el cristal, en cambio, es un paralelepípedo afín.

O sea que **el original mezcla dos geometrías proyectivas en la misma figura**. Es el hallazgo de
la Fase C un nivel más abajo —allí eran dos *cámaras* distintas (73.3° contra 35.0°), aquí son
dos *geometrías*— y de él se sigue que **ninguna escena coherente puede reproducirlo**. Eso es
propiedad de la fuente, no límite de MG.

### Se intentó la versión afín, y quedó mejor

Midiendo razones contra el alto de la pantalla, el port tenía: la pantalla corta para la escena
(1.06 contra 0.885 del original), poco profunda (0.238 contra 0.284), las láminas **más bajas**
que la pantalla cuando el original las tiene **más altas** (0.80 contra 1.055), el lienzo
demasiado ancho (1.717 contra 1.243), el cristal chico, gris y sin girar, y dos rótulos
encabalgados. Todo eso se corrigió.

Para el giro del cristal, **`prisma` ganó orientación**: `ex`/`ey`/`ez`, las direcciones de sus
tres aristas, en el mismo estilo con que `plane3d` toma `u` y `v`. Se dan como vectores y no como
un ángulo **porque un ángulo obliga a elegir alrededor de qué**, y la respuesta depende de la
figura. El giro tampoco es adorno: la lámina es *poli*cristalina, así que el cristalito orientado
al azar es lo que la figura dice.

**Decisión de Alejandro: no entra al corpus.** Queda una sola diferencia y es la que un motor
afín no puede dar. Lo pulido se conserva en `local/`; si algún día entra, entrará por la figura y
no por cobertura. El hueco de `lib/pseudo3d.mg` sigue abierto.

### El bug que salió por el camino, y por qué no se arregló

Los rótulos del port salían en redonda contra la itálica del original. La causa: **`font
"italic"` como SENTENCIA es un no-op mudo**. `text(..., font="italic")` funciona; la sentencia
no, y **no avisa** (`font "noexiste"` sí avisa), así que dos maneras de escribir lo mismo dan
resultados distintos y una calla.

Causa exacta: `TextStmt::exec` hornea `FN_DEFAULT` cuando no hay `font=` por-primitiva, y eso
gana sobre la cara ambiente; solo se hereda con `FN_NOFACE`, que es como nacen los rótulos de
`axis`/`legend`. El comentario del código lo justificaba como «idéntico al comportamiento
previo» — inercia, no decisión.

⚠️ **El arreglo obvio se probó y NO es seguro:** cambiar el default a `FN_NOFACE` da `fail=30`,
`c3fail=2` e `imgfail=9`. Y no viene de los tres ejemplos que usan la sentencia —`fig4-4`,
`symbols` y `turning_points` piden `roman`/`Times-Roman`, o sea el default, así que ahí el no-op
es invisible—. Viene de otro sitio, y **que rompa la paridad entre backends** es lo que obliga a
averiguar de dónde antes de tocarlo. Revertido y anotado.

En la figura se resolvió por la vía correcta y de paso mejor: los rótulos son símbolos, así que
van en **modo matemático** (`$L$`, `$O$`, `$R$`, `$P$`) y salen de LM Math — que es exactamente
la itálica del original, no Times-Italic.

---

## 2026-08-01 (undecies) — La galería SÍ publica las NOTAS, y dos documentos decían lo contrario

Salió de una pregunta de Alejandro —si un modelo menor podría escribir `push_broom` con la
galería y la referencia como contexto— porque para contestarla había que saber qué lleva
realmente una tarjeta.

**Lleva el fuente COMPLETO**, `PROCEDENCIA`, `COBERTURA EXCLUSIVA` y las derivaciones incluidas.
Comprobado buscando esas palabras en `docs/gallery.html`: están.

Y dos documentos afirmaban lo contrario:

- el docstring de `tools/galeria.py`: «lo que sigue a `% NOTAS` nunca sale de aquí»;
- `CLAUDE.md`: «`tools/galeria.py` publica el título y la descripción, y **descarta las NOTAS**».

Las dos frases son **ciertas de la descripción de la tarjeta y falsas de la página**. El código
corta en `NOTAS` al extraer la descripción —eso sí— pero el desplegable emite el archivo entero.
Es un fósil de la misma familia que los otros de esta semana: escrito cuando era verdad de lo
único que había, y nunca revisado al añadir el bloque de fuente.

⚠️ **La consecuencia práctica es lo que importa: todo lo que se escriba bajo `% NOTAS` es cara
pública.** La limpieza del 2026-07-23 barrió la arqueología de los CUERPOS justificándose en que
«sale impresa en la cara pública» — resulta que las NOTAS también.

**Se revisó qué hay hoy ahí**, y sale limpio: de los 29 ejemplos, la única mención a material
interno es un puntero a `PENDIENTES.md` en `primitives.mg`, que es archivo público del repo y
apunta a deuda técnica reconocida. Nada confidencial se está publicando.

📌 Y para la pregunta que lo originó: que las NOTAS se publiquen **mejora** las probabilidades de
un modelo que lea la galería, porque se lleva las derivaciones y no solo la descripción. El
experimento quedó afinado y anotado en `PENDIENTES.md`, con lo que de verdad mediría: no si
compila, sino si **usa `plane3d`/`xyz()` o se calcula la proyección a mano**.

---

## 2026-08-03 — `multietapa` al corpus: una biblioteca sin ejemplo no la compila nadie

`examples/multietapa.mg` (reconstrucción de la fig. 1.25 de Lillesand, Kiefer & Chipman:
el mismo punto del terreno visto desde satélite, avión alto, avión bajo y suelo) entró al
golden. `ok=87 → **ok=90**`, con las ocho compuertas en cero.

**Por qué entra, si no ejercita nada nuevo.** Se revisó característica por característica y
no aporta ninguna en exclusiva: `include` de biblioteca ya está en `gravitacion_orbita`,
`polygon` en `irradiancia`/`path_sample`/`primitives`, `dashdot` en `line_patterns` y
`angulo_solido`, `gray()` en tres más, el texto multilínea (`/n`) en cuatro. Entra por la
razón de `elevacion_solar`: es el **único usuario de `lib/aircraft.mg` y `lib/people.mg`**,
los dos iconos que llegaron el 2026-08-02 (`c6495e2`).

📌 **Una biblioteca de `lib/` sin ejemplo que la incluya no la compila ninguna compuerta.** Se
pudre en silencio y el aviso llega el día que alguien la usa —o sea, en la peor sesión posible,
la de quien la estrena—. `lib/` es código publicado por `make install` y ninguna de las ocho
compuertas mira un `.mg` de ahí directamente: solo lo alcanzan **a través** del ejemplo que lo
incluye. Con esto, de los ocho `.mg` de `lib/` solo `pseudo3d.mg` sigue sin usuario en el
corpus — el hueco que dejó abierto la sesión del 2026-08-01 (decies).

**Lo que hubo que tocar, y lo que no.** Cero motor: el ejemplo compilaba ya a los tres
backends. Los `include` pasaron de `"satellite.mg"` a `"../lib/satellite.mg"`, que es la forma
que resuelve igual en el árbol e instalada (los ejemplos son hermanos de `lib/` a propósito).
Se añadió `multietapa` a `$EXAMPLES` en `test/run.sh` —lista explícita, no glob—, se generó
`docs/img/multietapa.svg` **a mano la primera vez** (la compuerta `imgfail` itera sobre
`docs/img/*.svg`: la presencia del archivo ES la declaración, así que `images` no puede crear
el primero) y se le escribió su tarjeta inglesa en la tabla `TRAD` de `tools/galeria.py`, en el
grupo editorial «Ilustraciones y diagramas».

**Dos afirmaciones falsas en el encabezado, cazadas al publicarlo.** Las NOTAS citaban
`barredor_mecanico.mg` como precedente de la rejilla en perspectiva, y ese archivo **no existe
en el repo** — es de otro árbol. Se reescribió la frase para que se sostenga sola. Y el título
y la descripción venían sin acentos (`Observacion multietapa`, `satelite`, `MAS detalle`):
inofensivo en un comentario, salvo que esas dos primeras líneas son justo lo que `galeria.py`
**publica**. Es la misma clase de la limpieza del 2026-07-23: un encabezado mal formado sale
publicado, y `galfail` vigila que la galería esté al día, no que el encabezado esté bien.

**Verificado mirando** (`tools/ver.sh`, rasterizado con Chrome): los tres formatos coinciden y
la figura se lee. Las dos aeronaves son de clase distinta —reactor arriba, avioneta abajo— y
esa es media figura: antes eran la misma silueta y solo los rótulos separaban «gran altitud»
de «baja altitud», o sea que la figura afirmaba dos plataformas y dibujaba una.

---

## 2026-08-03 (bis) — `seccion_eficaz`: la última biblioteca sin cliente, y un bug de ámbito

`examples/seccion_eficaz.mg` entró al corpus: `ok=90 → **ok=93**`, 31 ejemplos, ocho
compuertas en cero. Es la figura estándar de la sección eficaz diferencial dσ/dΩ —haz por el
eje z, blanco, detector cilíndrico y el cono que subtiende dΩ— y es la cuarta pseudo-3D.

**Por qué entra:** es el **único usuario de `lib/pseudo3d.mg`**, la última biblioteca de `lib/`
que ningún ejemplo incluía. Con ella, las ocho tienen cliente y se recompilan en cada `check`.
Es la misma regla que metió a `multietapa` dos commits antes, aplicada al hueco que quedaba.

**No lleva número de figura**, y es deliberado. Se escribió primero **sin original**: el que el
plan llama `fig18-5` vivía en `local/`, que no está en git y no sobrevivió al re-clon del
sábado. Alejandro lo repuso después —`fig19-5.mg` (V1, 1998) y el EPS de la edición de
Cambridge— y entonces sí hubo con qué comparar. Resultó ser la **Fig. 20.5 de IMQ 3ª ed.**,
«Significado geométrico de la seccion eficaz»; el `target` en inglés del EPS es la edición de
Cambridge, y la 3ª española lleva los rótulos en español, que es lo que usa el port.

Aun con el original delante **sigue sin número**, y por otra razón: la figura se reconstruyó
tomando la **composición** y no las coordenadas. Un número de figura promete fidelidad y una
reconstrucción no puede hacer esa promesa.

📌 **Lo que la comparación cambió de verdad.** Escrita a ciegas, la figura ilustraba «un
detector en (θ, φ)» — una figura legítima que NO era la del título. Le faltaban las tres piezas
que hacen al *significado geométrico*: el **parámetro de impacto `b`**, el **área efectiva `A`**
y el **`a`** del blanco. Se añadieron, y con ellas dos decisiones de composición que el original
resuelve y yo no había visto:

- **El haz es ASIMÉTRICO** (más rayos por encima del eje que por debajo) y **los rayos se
  detienen antes de que empiece el eje `y`**. No es estética: es cómo se evita que los rayos
  bajos crucen el eje que se va hacia el observador. Con el haz simétrico se cruzaban.
- **El canal estrecho sí llega hasta el blanco** aunque los rayos no. Ése es el punto de `A`:
  el tubo de sección A muere exactamente sobre el disco de área A, que es la misma área vista
  de canto y de frente. Sin el canal, `A` es un circulito sin sentido.
- **El blanco va sin relleno.** Con relleno se tragaba el punto donde convergen los rayos —el
  suceso que la figura cuenta— y escondía la `A` que va justo encima.

⚠️ Y una diferencia que se conserva a sabiendas: el original dibuja **arcos planos**, así que
sus ángulos se leen más abiertos (43.7° y 39.9° en la página) que los de aquí, que miden de
verdad en su propio plano y se proyectan a 33° y 24°. Medido y anotado en el `.mg`: si hicieran
falta más abiertos se suben θ y φ o se abre la cámara; lo que no se hace es aplanar el arco.

**La estrategia E no era geometría nueva.** El plan la daba por diferida, pero `irradiancia`
la había cerrado el 08-01, y ahí estaba escrito que el cilindro es el hermano fácil: dos
círculos iguales en planos paralelos, tangentes comunes en `atan2(s) ± 90°`, sin `acos`. La
figura solo tuvo que invocar `cono` y `cilindro`. 📌 El plan estaba **desactualizado en la
dirección buena**: decía que faltaba trabajo que ya se había hecho.

### 🐞 El hallazgo que vale más que la figura

Escribiéndola, el rótulo de φ caía a 58° cuando la cuenta daba 102°, y el de θ salía exacto
(11.3° medidos contra 11.85° calculados). La diferencia entre los dos: φ depende de `q`, que se
calcula **antes** de invocar `cono`/`cilindro` y se lee **después**.

**Las asignaciones del CUERPO de una struct escriben en el ámbito del LLAMADOR.** Medido con un
repro mínimo: los **parámetros** sí están aislados (un `w` de fuera sobrevive a un `w` de
dentro), el cuerpo **lee** las variables del llamador, y sus asignaciones **las pisan**. Una
struct es hoy «parámetros locales + resto global», y esa asimetría es lo traicionero: quien lee
la firma concluye, razonablemente, que el interior no le toca nada.

⚠️ **Lo que lo vuelve grave es `lib/`.** Las bibliotecas usan nombres cortos —`pseudo3d.mg`
asigna `qx qy ux uy vx vy cx cy cz dx dy dz aa bb dd g k…`— y el `.mg` que las incluye también.
La colisión no da error ni aviso: la figura sale mal y ya.

📌 **Y ninguna de las ocho compuertas puede cazarlo**, que es lo que lo emparenta con la Lección
6: la salida es determinista y byte-estable, así que el golden **bendice la figura equivocada**.
Salió midiendo la posición del rótulo en el SVG, no mirando el render — a ojo, un φ a 58° es
perfectamente plausible.

La decisión de semántica queda **abierta y no la tomé**: hacer local toda asignación del cuerpo
es lo obvio, pero rompe cualquier struct que hoy exporte un resultado por esa vía, y hay que
decidir antes si `include` y el cuerpo de una struct comparten ámbito. Está en `PENDIENTES.md`
con el repro. Mitigación aplicada mientras tanto: prefijar las variables en el `.mg` (lo que
hace esta figura) y un ⚠️ en el encabezado de `lib/pseudo3d.mg` listando los nombres que asigna.

### Lo demás

**Verificador incorporado:** la base del cono y la cara delantera del cilindro son el mismo
círculo, calculado por dos caminos distintos dentro de la biblioteca —el cono retro-proyecta el
ápice y resuelve un `acos`; el cilindro retro-proyecta el otro centro y gira 90°—. El cono va
con `base=false`, así que lo comprobable es que sus generatrices mueran **tangentes** sobre el
círculo que dibuja el cilindro. Mueren donde deben.

**Los ejes rotulados `x`/`y`/`z` son contenido, no el marco de la escena**, que es la trampa que
el plan traía marcada para esta figura. Se resuelve escribiendo los tres versores de la física
en coordenadas de la escena **una vez, arriba**; el resto se deriva de ellos y reorientar la
figura es cambiar tres líneas.

**Encuadre medido, no a ojo** (`gs -sDEVICE=bbox` sobre el EPS, convertido a unidades de mundo):
la tinta cae en x −5.98..6.43, y −1.42..3.32.

**El cilindro se leía como dos platos**, y lo hizo notar Alejandro. `lib/pseudo3d.mg` trazaba
los dos bordes enteros. Ahora la tapa que mira al observador va entera y de la otra solo la
media luna que asoma más allá de las generatrices. 🔑 **Cuál mira al observador lo dice el
SIGNO del determinante `dd`** que la retro-proyección ya calculaba: `(e1, e2, eje)` es un
triedro derecho, así que su proyección conserva la orientación exactamente cuando el eje apunta
hacia acá. Es la información de un back-face culling, gratis, sin profundidad y sin z-buffer.
📌 Y no contradice la regla de `prisma` («qué cara queda detrás es MODELADO»): allí hay tres
caras planas y depende de cuál se quiera creer opaca; aquí el cuerpo se tapa a sí mismo.
Verificado describiendo el mismo cilindro al revés (`pos` y `axis` intercambiados): **2 px de
590×354**, el redondeo de los extremos del arco. El original ya lo resolvía así en 1998 —su
struct `detector` usa `ARCO2` (medio arco) en la tapa oculta y `ARCO4` (entero) en la visible—.

**Ángulos que morían en el aire.** Los dos arcos caían geométricamente exactos, pero θ terminaba
en el vacío entre las generatrices porque **no estaba dibujado el eje del haz dispersado**, y φ
moría sobre una cateta en gris claro, que a la vista es nada. Se añadió el eje (discontinuo,
como el original) y las líneas de construcción pasaron a negro. 📌 La regla que deja: un arco
que mide un ángulo tiene que **nacer sobre una línea dibujada y morir sobre otra**; si no, mide
en la cuenta y no en la página.

### ✅ Y la advertencia de 1998, contestada

`plan_pseudo3d.md` pedía mirar, ANTES de rehacerla, qué le fallaba al original — abre con
`%% OJO Las matrices de transformacion trabajan mal`. El fuente trae su propio control:

| colocación | transformación | ¿se queja? |
|---|---|---|
| `disco` = dΩ | `SCST .44 .44` — isótropa, sin giro | no |
| `disco` = blanco | `SCST 2.3 3` + `RTST -40` — anisótropa + giro | **«TRABAJA MAL»** |
| `detector` | `SCST .9 1` + `RTST 44` | (aviso de archivo) |

Es exactamente la familia de `plan_anisotropia.md`: escala anisótropa compuesta con rotación,
cerrada en V3 el 2026-07-27 con los semidiámetros conjugados. **El bug con el que topó esa
figura en 1998 ya no existe**, y hoy ni siquiera hay que componer matrices: `plane3d` da la
elipse exacta. La pregunta llevaba abierta desde julio y queda cerrada.

---

## 2026-08-03 (ter) — El cuerpo de una struct deja de escribir en el ámbito de quien la llama

Decisión de Alejandro, el mismo día que salió el hallazgo: **es un bug, y todo lo asignado
dentro de una struct debe ser local**. Con la predicción incluida —«como los parámetros y las
variables son nuevos, dudo que eso arruine el golden»—, que resultó exacta.

**El arreglo, en tres puntos.** `Scope` gana una bandera `barrier`; la pone `execStructBody`,
que ya era el único sitio por el que pasan los cinco lugares que expanden un cuerpo (invoke,
repeat, fit, buildStructure y el volcado del plot-log) — la misma razón por la que ahí vive la
guarda de profundidad. Y `AssignStmt` pasa de `find` a `findAssignable`, que sube por la cadena
igual que una lectura pero **se detiene al salir del cuerpo de una struct**.

Lo que se conserva a propósito:

- **Las lecturas siguen cruzando la frontera.** Una struct ve las variables del archivo (§8), y
  cerrarlo del todo habría roto cualquier struct que las use como configuración ambiente.
  Verificado: `config = 3.7` fuera, `config*2` dentro da 7.400.
- **Dentro de un `if`/`for` la asignación sigue subiendo.** Es lo que hace que
  `if … { w = 3 }` altere el `w` de fuera del if, que está documentado y es deliberado. La
  frontera es la struct, no el bloque.

**Cero churn: `ok=93 fail=0` sin re-bendecir nada**, y traductor `ok=14`. Ninguno de los 31
ejemplos dependía de la fuga.

### 🔒 Y de ahí sale la parte que importa

Ese cero es una buena noticia y una mala a la vez: **si arreglarlo no movió un golden, perderlo
tampoco lo movería.** La regresión de este arreglo es invisible para las ocho compuertas — misma
familia que la Lección 6.

La red que se construyó no cuesta nada: **`examples/seccion_eficaz.mg` devuelve sus variables a
los nombres que COLISIONAN con `lib/pseudo3d.mg`** (`qx`, `qy`, `qz`, `cx`, `cy`, `cz`), que era
justo lo que la mitigación había prefijado. Con el bug arreglado el renombre es **puro** —salida
byte-idéntica al golden, comprobado— así que la guardia sale gratis; y si la fuga vuelve, el
rótulo de φ se mueve y el golden falla.

**Verificada como se verifican aquí las compuertas: reintroduciendo el bug a propósito.** Con
`find` en vez de `findAssignable`, `seccion_eficaz` falla en **los tres backends**. Restaurado,
vuelve a `ok=93`.

📌 Queda anotado en tres sitios —el encabezado del ejemplo, el de `lib/pseudo3d.mg` y
`CLAUDE.md`— que **esas variables no se renombran**. Un nombre «mejor» ahí desarma la única red
que hay.

## 2026-08-04 — MetaGráfica 3.1.0-beta: dos preguntas destaparon más que la red de pruebas

Sesión de release. Salió publicada la **3.1.0-beta** —binarios para los tres sistemas, con
`comparados 93 archivos, difieren 0` en macOS y en Windows— pero lo que vale registrar no es el
release, sino que **tres de los cuatro hallazgos del día los destapó una pregunta y no una
compuerta**.

**El número es 3.1 y no 3.0.1** porque desde `v3.0.0-beta` entró SINTAXIS nueva (`view3d`,
`plane3d`, `xyz()`, degradados, `asin`/`acos`/`atan`/`deg`/`rad`, `\hat`, `\vec`). Un `.0.1`
diría «solo arreglos» y sería falso.

### 1. La versión estaba en 16 archivos y cuatro convenciones

Salió de preguntar por qué el bump tocaba tantos `include/*.h` si solo `main.cpp` lee
`MG_VERSION`. La línea `Version:` del banner la llevaban **16 de 28 archivos**, ya derivada en
cuatro convenciones a la vez: doce headers al día, `src/Display.cpp` una versión atrás, tres
`.cpp` todavía en «2024» y `main.cpp` en prosa. Los otros doce nunca la tuvieron —`parserv3.cpp`
entre ellos— ni `version.h`, que es el único que de verdad la define.

⚠️ **La prueba de que era insostenible la dio la propia sesión:** la primera barrida se dejó
`src/Display.cpp` porque el `grep` filtraba por extensión y no incluía `*.cpp`. Nada la lee,
nada la comprueba, y quien la mantiene se deja una copia. Se fueron las 16. Se quedan el
copyright y el bloque `Antecedents`: eso es historia, y la historia no se pudre.

Y **la galería la llevaba hardcodeada**, anunciando `3.0.0-beta` en las dos páginas que sirve
GitHub Pages. ⚠️ `galfail` **no puede cazar eso**: compara el HTML publicado contra lo que
`galeria.py` regenera, y los dos lados coincidían en la versión equivocada — es una compuerta de
**consistencia, no de verdad**. Por eso no se parcheó la cadena: `galeria.py` ahora **deriva** la
versión de `include/version.h` y aborta si no la encuentra.

### 2. El `%%Title` del EPS: la premisa era falsa y por eso importaba

La pregunta fue si convenía eliminarlo, «que en realidad nadie usa». Medido con `ps2pdf`:
**Ghostscript lo propaga a los metadatos `/Title` del PDF**. O sea que la **ruta absoluta del
disco de quien compilaba viajaba dentro de la figura publicada**, en un proyecto que existe para
producir figuras de libro. No era decoración inerte: su contenido estaba mal.

Ahora `%%Title` lleva el `.mg` de origen y `%%Creator` la versión. Verificado compilando los 31
ejemplos a dos rutas y dos nombres distintos: **31 comparados, 0 difieren**.

📌 Y con eso caen **dos rodeos construidos para tolerarlo**: `normalize()` en `test/run.sh`
reescribía la línea para poder comparar goldens —se RETIRA, no se deja como no-op: mientras
estuviera, bendeciría a quien devolviera la ruta, que era justo la única línea que el golden no
podía ver— y `release.yml` exigía rutas relativas idénticas entre plataformas.

Consecuencia asumida: al llevar `MG_VERSION`, **cada subida de versión mueve los 31 goldens
EPS**. SVG y PDF no lo emiten.

### 3. El ángulo de 4.77e-15 que paró el release

El tag disparó el workflow y **falló en macOS**: `IMGFAIL docs/img/angulo_solido.svg`. Linux y
Windows compilaban bien.

⚠️ **No lo causó ningún cambio de la sesión.** El workflow no corría desde el 2026-07-28 y
`angulo_solido` entró el 2026-08-01: macOS **nunca la había visto**, ni a ella ni a las otras
cuatro figuras nuevas. La divergencia llevaba tres días publicada.

Y la compuerta dijo solo «rancio», con el archivo en una máquina que nadie del proyecto tiene:
**diagnóstico cero**. Se arregló eso primero —es la regla que `release.yml` ya enuncia, «una
compuerta que falla sin decir por qué es una mala compuerta»— y la corrida siguiente dio el dato:

    Linux:  A 56.0207 19.1602 4.77083e-15 1 0 …
    macOS:  A 56.0207 19.1602 0           1 0 …

Los paralelos de la esfera son elipses **alineadas con los ejes**: `uy` y `vx` valen cero en
teoría y ~1e-17 tras la proyección 3-D, los dos `atan2` del SVD no se cancelan del todo y el
ángulo sale en 1e-15 grados. **Quien estaba mal era Linux**, que es donde se generó el archivo
committeado.

Lo que lo vuelve visible es el formateador: el `<<` de `SVGDisplay` usa 6 cifras significativas,
que **colapsan un `90.0000000000001` a `90` pero no colapsan un diminuto a `0`**. Por eso solo se
delata el caso que debía valer cero — y por eso conviene sospechar de esa asimetría en cualquier
número que una fórmula deba dar exacto.

Arreglado en `Matrix::ellipse_axes` redondeando **acerca** del valor exacto, nunca alejándose,
igual que `PDFDisplay::deviceRotate` con el `cos(90°)` del 2026-07-27: **misma familia**. Umbral
1e-9 grados; a un radio de 10⁴ pt desplaza 2e-7 pt. Cambian cuatro líneas de `docs/img` y ninguna
más de los 33 renders.

### 🔒 Lo que esto dice de la red, y que no se arregló hoy

**Ningún golden puede cazar esta familia, porque el golden se genera en UNA plataforma.** La
única red son `smoke-macos` y `smoke-windows`, que comparan byte a byte… y **ni se ejecutaron**:
dependen de `build`, y `build` corre antes las ocho compuertas locales. Lo cazó `imgfail` al
correr por primera vez en macOS, o sea **la compuerta equivocada por accidente**.

⚠️ Peor de lo que parece: si el fallo local hubiera estado en Linux, `build` habría muerto ahí y
**la divergencia habría seguido invisible**. Anotado en `PENDIENTES.md` con el arreglo probable
—que los smoke dependan solo de que el binario ENLACE—, sin presión hasta el próximo release.

### 4. Vitrina y plan de promoción

Se contrastó `plan_promocion.md` contra una lista genérica de crecimiento open source. De ~13
consejos: **cinco ya hechos**, **cuatro descartados con su razón** (Product Hunt, AlternativeTo,
Dev.to, y la FAQ escrita antes de tener preguntas reales) y **cuatro incorporados**. ⚠️ La lista
optimizaba **adopción** —descargas, votos, alcance—, que es exactamente la métrica que §0 declara
equivocada; lo que sobrevivió lo hizo por servir a la condición 4, no por venir recomendado.

Medido contra la API pública: los *topics* estaban **vacíos** y el campo *Website* también,
mientras las dos galerías se servían con HTTP 200 desde julio. Los dos aplicados y verificados
—**contra la API, no contra la respuesta de `gh`**: la herramienta que hace el cambio no es buen
testigo de que el cambio se hizo—. Y generada la vista previa social
(`tools/social_preview.sh` → `docs/img/social-preview.png`), con `seccion_eficaz` porque su
lienzo 13×5.98 = **2.17:1** es casi el 2:1 del formato.

⚠️ Los tres son **configuración del repositorio y no del árbol**: no hay commit que los haga y
**ninguna compuerta puede vigilarlos**. Queda escrito el `curl` que los comprueba.

### Las notas de release, versionadas

Pasan a `docs/notas_release.md`, que `release.yml` publica arriba de su cuerpo genérico. Van en
el repo y no en el workflow porque **ese cuerpo es el mismo para todos los tags**: lo que dijera
de una versión concreta quedaría mintiendo en la siguiente. El archivo viaja CON el tag, así que
describe la versión que lo publica y no puede describir otra. Estrenado en producción sin
incidencias.

📌 De paso, «72 archivos idénticos byte a byte» pasa a **93**: era la cifra de cuando el corpus
tenía 24 ejemplos, y es el argumento central del §3 del plan de promoción.

## 2026-08-04 (bis) — El contexto del agente entra al repo, y traía una regla falsa

Segunda mitad de la sesión del release. Salió de un comentario de Alejandro: **los usuarios
humanos van a querer la asistencia de un agente**, y quizá eso tiene que estar en el taller. La
respuesta corta es que sí; la larga cambió el diseño del instrumento y destapó dos defectos de
documentación.

### El instrumento del taller

`docs/plans/taller_material.md`: anuncio, boleto de entrada, tres encargos de reserva, hoja de
conteo y disciplina del facilitador. Tres decisiones que lo gobiernan:

- **DOS sesiones separadas por dos semanas.** La condición 4 pide literalmente *«un periodo de
  figuras escritas por otras personas»*, así que las dos semanas de en medio **son parte del
  instrumento**: ahí se mide qué se rompe sin el autor delante. La sesión 1 da fricción de primer
  contacto; la 2 dice **quién volvió**, que es lo que predice el periodo.
- **Los encargos no nombran un solo comando.** Si el encargo dice «usa `xaxis`», ya no se puede
  medir si alguien habría dado con `xaxis`. ⚠️ Al verificarlo se vio que las notas de cada encargo
  **sí** los nombran y están pegadas al texto entregable: se añadió una convención explícita —lo
  que va en cita se entrega, lo demás se queda con el facilitador—. Es el tipo de detalle que
  arruina el instrumento en silencio.
- **Se mide DESCUBRIBILIDAD, no memoria.** La referencia va abierta, porque un usuario real
  siempre la tiene. De paso eso prueba `docs/referencia.md` con humanos, que no lo hace ninguna
  compuerta: `docfail` verifica que sus ejemplos compilen, **no que alguien encuentre lo que
  busca**.

### El bloque de agente, y por qué va DESPUÉS

No es una concesión a la realidad: **es el instrumento que más ha rendido.** Los dos únicos datos
que ha dado la condición 4 salieron de ahí (ver 2026-07-28): `marker_end` indescubrible en la
documentación, y la ausencia de degradados — que se publicó como novedad en la 3.1.0 esta misma
mañana.

⚠️ **El orden no es negociable:** un agente entrega el nombre en tres segundos, y una vez visto
no se puede des-ver. Todo el conteo de fricción se hace antes o no se hace.

Lo que el taller añade a los experimentos de julio: que **promptee alguien que no es el autor**
(quien prompteaba ya sabía qué pedir); un **lazo cerrado**, porque tienen el binario y el modelo
itera contra errores REALES del compilador —y nadie ha medido nunca si a un modelo le sirven,
siendo que `docblocks.py` existe porque *un humano desconfía y un modelo obedece*—; y diez
contextos distintos en paralelo, cuando el accidente de julio (pegarle la bitácora en vez de la
referencia) quedó registrado como el más informativo de los dos.

📌 **El dato que más se olvida registrar: qué comando INVENTÓ el modelo.** Un modelo escribe el
nombre que le dicta *todo* lenguaje que ha visto, así que es un candidato a renombre con un prior
mucho mayor que la corazonada de una persona. Cruzarlo con lo que buscaron los humanos da
renombres sin discusión.

### El skill estaba fuera del repo, y traía una regla FALSA

Existía `~/Dropbox/cursos/…/.claude/skills/figuras-mg/`, bien construido y **con conocimiento del
lenguaje que el repo no tenía**. Al traerlo se midió su regla 11 antes de copiarla, y decía lo
contrario de lo que hace el compilador:

| forma | ancla | rebasa el vértice |
|---|---|---|
| `arrow` | **la punta** | +0.000 pt (medido a 6 y 14 pt) |
| `circle`, `square`, `diamond`, `triangle`, `cross` | **el centro** | `marker_size` pt |

O sea: **una flecha NO invade lo que señala**; los simétricos sí, y solo se ve ampliando. La
regla llevaba semanas siendo el contexto de un agente en un curso, mientras el anclaje **no
estaba documentado en ninguna parte del repo** —ni en `docs/referencia.md` ni en el
`modelfile_llm.txt`—: el único sitio donde existía era el skill, y ahí estaba mal.

✍️ **Corrección (misma sesión).** Esta entrada afirmó primero que `modelfile_llm.txt` «la repetía
cinco veces». Es **falso** y salió de comparar los dos archivos con patrones de `grep` distintos:
el del Modelfile incluía la palabra suelta `punta`, que casa con «apunta» y «punta de línea» en
los comentarios de los ejemplos embebidos. Ninguna de las cinco coincidencias era la regla. Se
deja escrito porque el error es instructivo y del mismo tipo que la sesión estuvo cazando: **una
medición mal hecha sostuvo una conclusión cómoda** —«el agente estaba mejor informado que el
humano»— que sonaba a hallazgo y no lo era.

🔎 **Segundo hueco, de propina:** `marker_start_shift`/`marker_end_shift` estaban documentados
como «correr el marcador a lo largo de la línea», sin unidad. Confirmado **en el código**
(`parserv3.cpp:2278`, `lerp(adj → anchor, shift)`) y no por inferencia, que es lo que salvó el
dato: con líneas de dos puntos las mediciones hacían parecer que era *fracción del recorrido*,
cuando es **fracción del SEGMENTO DEL EXTREMO**, con default 1. Con tres o más puntos solo actúa
sobre el último segmento.

Ambos a la referencia en los dos idiomas, con el ejemplo de retiro verificado: el borde del
marcador cae en el de la caja **al centésimo de punto**.

### 🔒 Lo que el traslado enseña sobre las compuertas

El skill se partió **por pertenencia**: al repo las reglas del lenguaje y la lista de
comprobación de `revisar-figura.md` —que es la respuesta a la pregunta que `tools/ver.sh` declara
sin respuesta, *«¿se ve bien?»*—; al curso la bibliografía, los assets y las convenciones. Se
reparte con `make install` bajo `share/metagrafica/skills`, viaja en el paquete del release y se
anuncia en los dos README.

Lo que lo distingue de copiar y pegar es que **sus bloques pasan por `docblocks.py`**. Verificada
metiéndole un `#` de comentario: `docfail=1`, con línea y columna.

⚠️ **Y verificado su LÍMITE, que importa más:** con `\text{}` —que el propio skill declara
inexistente— la compuerta **NO falla**, porque eso produce un aviso y no un error. La compuerta
vigila que lo que el skill enseña **compile**, no que sea **buen consejo**: no habría cazado la
regla 11. Eso lo cazó medir, y no hay compuerta que lo sustituya.

📌 Queda abierto: el skill del curso todavía apunta a su propia copia y debería referenciar la
instalada —es lo que él mismo advierte sobre la referencia—, y `docs/modelfile_llm.txt` pasa a
ser el menos completo de los dos artefactos de contexto; lo natural sería que
`tools/generar_modelfile.py` derive del skill.

## 2026-08-04 (ter) — El Modelfile deja de repetir al skill, y resulta que estaba rancio

Cierre del hilo del agente. Las **reglas duras estaban duplicadas a mano**: el mismo
conocimiento del lenguaje en `tools/generar_modelfile.py` y en `skills/figuras-mg/SKILL.md`, dos
archivos que nadie cotejaba. Ahora se derivan del skill.

**El skill es la fuente por un criterio, no por gusto:** es el único de los dos que una compuerta
compila (`docfail`), así que sus ejemplos no pueden quedarse mintiendo cuando la gramática se
mueva.

**El reparto es por NATURALEZA:**

- **del skill** → lo que es verdad sobre el LENGUAJE: reglas duras, geometría calculada.
- **del script** → lo propio de ESTE agente y este runtime: el papel que se le pide, el formato
  de respuesta y los parámetros de ollama. Nada de eso es conocimiento del lenguaje y no tiene
  por qué viajar en el skill.

📌 Se quitó de `ESTILO` el punto de «no inventes mobiliario»: ahora viene del skill, donde está
con su medición al lado. Dejarlo habría reabierto la duplicación que el cambio cierra.

**Verificado que no se pierde nada:** los **once** conceptos del preámbulo anterior sobreviven
—se comprobaron uno por uno— y entran **cuatro** que no estaban: el bloque de coordenadas en la
misma línea, `to` inclusivo, el anclaje del marcador y geometría calculada. Y si alguien renombra
una sección del skill, el script **aborta con código 1** en vez de emitir un Modelfile mutilado
en silencio; verificado renombrando «Reglas duras».

### 🔎 Regenerarlo destapó que estaba RANCIO, y la cuenta importa

Creció **10.2k bytes**, y la tentación era atribuirlo al cambio. Midiendo:

| origen del crecimiento | bytes |
|---|---|
| derivar las reglas del skill | **+2.8k** |
| la §15 de la referencia y los ejemplos, cambiados desde la última generación | **+7.4k** |

O sea que **el 73 % del crecimiento era atraso acumulado**, no el cambio de hoy. Resultó ser el
asset derivado de **más fuentes del repo** —la §15 de `docs/referencia.md`, los ocho ejemplos de
su lista, y desde hoy el skill— y **el único generado sin compuerta**, a diferencia de `docs/img`
y la galería, que sí la tienen desde julio.

Lo cierra **`generar_modelfile.py --check`**, que regenera en memoria y compara, mismo patrón que
`galeria.py`. **Cuenta en `galfail`** en vez de estrenar contador: es la misma clase de fallo
—salida generada que se pudre— y ocho compuertas con nueve contadores se leen peor.

**Verificada por las DOS vías**, que es lo que importa en un derivado de varias fuentes:
ensuciando el propio Modelfile (un `temperature` cambiado a mano) y tocando **el skill**, que es
la fuente nueva. Las dos dan `galfail=1` con las otras siete en cero.

### La lección, que no es sobre el Modelfile

Las tres cosas que se arreglaron hoy en este hilo —la regla falsa del skill, el Modelfile rancio
y la duplicación entre ambos— **son la misma**: conocimiento derivado sin nadie que lo coteje
contra su fuente. El proyecto ya tenía el patrón resuelto para `docs/img`, la galería y la
traducción; lo que faltaba era **darse cuenta de que el contexto de un agente es salida
publicada igual que un `.svg`**, y se pudre igual. Con la diferencia de que un `.svg` rancio se
ve, y un contexto rancio hace que un modelo escriba con confianza algo que ya no es cierto.

## 2026-08-04 (quater) — Enlazar el skill, no copiarlo: los README decían lo contrario

Nota corta, y **el motivo por el que existe importa más que el cambio**: salió de trabajo hecho
FUERA del repo —reestructurar el skill de un curso— que no tiene por qué estar en esta bitácora.
Pero produjo una consecuencia que sí es del repo, y era una contradicción.

Los dos README, escritos esta misma mañana, decían **«cópialo al `.claude/skills/` de tu
proyecto»**. Es exactamente la operación que la sesión entera estuvo desmontando: una copia de
material derivado que nadie coteja contra su fuente. El proyecto acababa de arreglar tres
instancias de ese fallo y su propia portada recomendaba una cuarta.

Ahora recomiendan **enlazar** contra la copia instalada, y a **nivel de usuario**
(`~/.claude/skills/`), no de proyecto. Tres razones, en orden de peso:

1. **Un enlace se actualiza solo** con cada `make install`; una copia se queda atrás sin que nada
   avise. Es la misma razón por la que el skill le dice al usuario que no copie la referencia.
2. **Fuera de cualquier carpeta sincronizada.** Un enlace dentro de Dropbox suele acabar resuelto
   y aplanado a copia en la siguiente máquina —el fallo reaparece sin que nadie lo pida—.
3. Un skill del **lenguaje** no es de un proyecto: a nivel de usuario sirve en todos.

Se mantiene la instrucción de copiar para quien use el paquete del release sin instalar, dicho
con lo que es: **una foto fija de esa versión**.

📌 La lección se repite por tercera vez hoy y ya conviene enunciarla sola: **cada copia de algo
derivado es una compuerta que no existe.** El repo lo tenía resuelto para `docs/img`, la galería,
la traducción y —desde hoy— el Modelfile; lo que faltaba era no recomendarle al usuario la
práctica que el propio proyecto evita.

## 2026-08-06 — Un agente leyó el compilador y no miró la figura

Sesión de revisión, no de desarrollo: Sonnet reconstruyó la Fig. 1.7 de Lillesand
(reflectancia de caducifolias contra coníferas) para el curso ENCiT y dejó un informe
—`reflectancia_vegetacion.md`— contestando **una pregunta que se hizo solo**: si le sirvió
de algo meterse al código fuente de `mg`, más allá de la referencia y los ejemplos
instalados. La figura vive fuera del repo; lo que sigue es lo que la revisión destapó.

**El informe es honesto y el `.mg` es idiomático.** Encabezado con título, descripción y
`% NOTAS`; procedencia con edición y página; la distinción «no es facsímil»; el aviso de que
los valores son leídos a ojo y dónde tocarlos; el commit del compilador que consultó,
fechado. Eso es cultura del corpus llegando por el skill sin que nadie la dicte. Y el
informe se autodesmiente en uno de sus dos episodios en vez de venderlo.

**La figura estaba mal, y con un error que ninguna compuerta podría haber visto.** La banda
de caducifolias llevaba su borde inferior **+5 puntos porcentuales** de más. Medido
decodificando el `<path>` del SVG a coordenadas de dato: donde `Db_s` dice 0.4 (λ=0.40) el
archivo dibujaba **5.40**; donde dice ≈2.7 (λ=0.525), **7.69**; en λ=0.90, exacto.

La causa es `concat(&Dt, reverse(&Db))`. **`concat` SUELDA** —§9 de la referencia lo dice con
todas sus letras: traslada cada operando para que su primer punto continúe desde el último
del acumulado—, así que la curva inferior subió por la diferencia entre los dos extremos que
unía, `42.5 − 37.5 = 5.0`, y el punto duplicado dejó 119 vértices en vez de 120. Verificado
aparte con un caso mínimo: el corrimiento es constante y sale exacto.

📌 **Lo que hace este defecto interesante no es la aritmética, es que el dibujo CONTRADECÍA
la descripción de su propio encabezado** («en todo el visible las dos bandas se traslapan
casi por completo») y aun así compilaba limpio, sin un aviso. Es la clase de fallo que la
bitácora del 2026-07-20 y del 2026-07-28 ya había nombrado: lo caza **mirar**, no compilar.

⚠️ **Y ahí está la lección del experimento.** Los dos episodios del informe investigan **el
compilador**; ninguno compara el resultado contra el original. El agente leyó
`parserv3.cpp` y `primitives.cpp` con cuidado y no abrió la figura al lado del escaneo, que
es el único paso que habría cazado el error real. Es exactamente el procedimiento de
`skills/figuras-mg/references/revisar-figura.md`, y **no se ejecutó**. Leer el fuente no
fue un mérito ni una carencia de la documentación: fue el síntoma de haber abandonado la
referencia demasiado pronto —§9 documenta la soldadura, y no se leyó—.

**Arreglo de la figura, sin tocar el motor.** `concat` se comporta bien en cuanto las piezas
**ya se tocan**: interponiendo el segmento de cierre del extremo derecho
(`{ 0.90 42.5   0.90 37.5 }`) cada soldadura es la identidad y el trayecto queda absoluto.
Es el idioma que hay que enseñar, y por eso entró al skill (regla 13).

### `polygon(fill="none")` deja de ser un manchón negro y pasa a ser un error

El segundo episodio del informe sí encontró algo real, y el diagnóstico es correcto:

1. `emitStyleAttr` (`parserv3.cpp`), para `fill="none"`, emite `GS_NOFILL` y **retorna sin
   fijar `AT_FCOLOR`**: no hay color de relleno guardado para ese camino.
2. `Polyline::draw()` (`primitives.cpp:20-23`) hace
   `if (type==GI_POLYGON && !filled) g.setFilled(true)` **sin mirar de dónde vino ese
   `!filled`** —si de no haberse activado nunca, o de un `fill="none"` deliberado—.
3. La reactivación cae al color por default: **negro**. Y al terminar restaura, así que el
   efecto es local a esa primitiva: por eso nadie lo notó en una figura con más elementos.

Lo que el informe no midió y resultó peor: **sin `color=`**, el SVG sale además con
`stroke="none"`. O sea un manchón negro sólido **sin contorno**, compilando limpio, donde se
pidió el vacío.

**Pero no es código roto, y por eso el arreglo no es tocar `Polyline::draw()`.** `polygon`
rellena **por definición** —es justo lo que lo distingue de una polilínea cerrada, y la
referencia lo contrasta así desde siempre—, de modo que `fill="none"` no es una opción sino
una **contradicción**. Ahora se rechaza en `PrimStmt::exec`, antes de construir nada, con un
mensaje que **nombra la salida**: `polyline(closed=true)`.

📌 Y ésa es la otra mitad de la lección del día: **la construcción que el agente concluyó
que no existía estaba una línea más arriba en la referencia que él mismo citó.** Su informe
transcribe el contraste `polygon % relleno` / `polyline(closed=true) % contorno cerrado`
para explicar la definición, y no lo reconoce como la respuesta. Verificado: emite
`fill="none"` limpio.

**Dos pruebas negativas, y la segunda importa tanto como la primera.**
`test/errors/polygon_fill_none.mg` (`% EXPECT:`) fija el error; y
`test/errors/polygon_contorno_cerrado.mg` (`% EXPECT_NO_WARN:`, o sea los **tres** backends)
fija que `polyline(closed=true)` siga compilando limpio. Sin la segunda, la manera fácil de
callar un falso positivo del error nuevo sería endurecerlo hasta que alcance a la
construcción que el propio mensaje recomienda, y entonces el diagnóstico se quedaría sin
salida que ofrecer. `err_ok` pasa de 53 a **55**; todo lo demás en cero.

Documentado en `docs/referencia.md` §5 y en `docs/reference.md` (sello de traducción
re-emitido), y en `skills/figuras-mg/SKILL.md` como **regla dura 12**, con la 13 para la
soldadura de `concat`. Modelfile regenerado. **Ningún golden se movió.**

### La llave que no se pudo dibujar: `plan_llaves.md`

La figura de Lillesand lleva una llave en el margen derecho abarcando el rango de valores
espectrales; el agente la sustituyó por una cota de doble flecha porque MG no tiene con qué.
Al preguntarse Alejandro si bastaría con poner una llave **de texto** —el tamaño es
calculable, porque `font_size` es una cantidad física en pt— salieron tres medidas que
cambian la respuesta:

- **No hay manera de escribir una llave.** `{`/`}` son agrupadores y se consumen mudos
  (`text("{")` no emite ni un `<text>`); `\{` se come los dos caracteres (el escaneo tras
  `\` es alfabético y no encuentra nombre); `\lbrace` y `\left` avisan «symbol name unknown».
- ⚠️ **El agujero no es de las llaves, es del lenguaje de marcación: no tiene ESCAPE.** Y
  tiene una víctima que nadie había visto: **`text("5 m/s")` sale `5 m`**, porque `/s` es un
  cambio de cara (`font_style_codes = "beigrsct$"`). Con él caen `J/g`, `cal/g`, `1/r`,
  `1/e`, `W/cm`… todas en silencio. `W/m2` sobrevive por casualidad, porque `m` no está en
  la tabla.
- **El subset de LM Math no sirve para lo extensible.** Medido parseando su `cmap`: 30 228
  bytes, **237 codepoints** (su cabecera dice 186: rancia), y las tablas son
  `GDEF OS/2 cmap gasp glyf head hhea hmtx loca maxp name post` — **sin `MATH`, `GSUB` ni
  `GPOS`**. `(` `[` `√` `⟨` están; **`{` y `}` no**; **ninguna pieza extensible**
  (U+23A7…23AB) tampoco. Y sin la tabla `MATH` el ensamblado hay que escribirlo igual: la
  fuente daría el **arte**, no el **comportamiento**.

El plan queda abierto para discutir, con la recomendación de **dibujarla** —que es la
doctrina ya escrita de la casa: `include/text.h` explica por qué `\hat`/`\vec` no salen de
la fuente y cierra con «es el mismo criterio con el que la raya de `\frac` es un trazo y no
un glifo»— y con el argumento que decide: **una llave alta y delgada no es una llave
escalada**, es una llave con el vástago más largo y **los ganchos del mismo tamaño**.
Estirar un glifo, o estirar una struct de `lib/` con `fit(stretch=true)`, deforma los
ganchos: es literalmente la familia de `plan_anisotropia.md`.

Y una distinción que el plan pone primero porque es donde está la trampa: **son dos objetos**.
El delimitador de fórmula (tamaño derivado del contenido, lo que LaTeX resuelve) y el
mobiliario de página (tamaño derivado de la geometría del dibujo, que es el caso de
Lillesand). **LaTeX solo tiene el primero**, y en las 31 figuras del corpus no hay una sola
que lo necesite, mientras que el segundo apareció a la primera figura de curso que se
intentó.

### Nota de mantenimiento

⚠️ **La sesión del 2026-08-05 no dejó entrada aquí** —las dos compuertas nuevas (`citafail`,
`humofail`) y el arreglo de `franck_condon` están en `CLAUDE.md` y en los mensajes de commit,
pero no en la bitácora—. No se rellena a posteriori: quien la vivió sabe el porqué y esto
solo lo anota. `PENDIENTES.md` sí se puso al día (iba por «ocho compuertas» y 53 negativas).

---

## 2026-08-06 — El escape que le faltaba al marcado (paso 1 de `plan_llaves.md`)

`plan_llaves.md` se abrió ayer con tres entregas separables. Ésta es la primera, y se
eligió antes que la llave misma porque **no depende de ella y arregla un bug vivo**:
`text("5 m/s")` dibujaba `5 m`. `/s` es el código de cara «sans-serif» y se llevaba la `s`
por delante, sin una queja, con salida byte-estable y plausible. Caían igual `J/g`,
`cal/g`, `1/e` — casi toda unidad con barra —, mientras que `W/m2` sobrevivía de
casualidad, porque `m` no está en la tabla de caras.

**E1 — la regla.** `\` seguido de un carácter **no alfabético** es ese carácter, literal.
Cierra `\{`, `\}`, `\$`, `\\` y `\/` de un golpe. Va después de los overrides de espaciado
math (`\,` `\;` `\!`), que son el mismo patrón —mirar el siguiente carácter antes del
escaneo alfabético— y tienen esos tres signos tomados. En math el literal **sigue siendo un
átomo** y toma su clase: `\{` abre y `\}` cierra, como `(` y `[`; con la clase equivocada el
espaciado no desaparecería, saldría *mal poco*, que es lo difícil de ver.

**E2b — el aviso.** El escape solo sirve si sabes que lo necesitas. Se avisa cuando el
cambio de cara queda **al final de la cadena**, que es donde no puede ser intencional.
⚠️ **La heurística amplia que proponía el plan —sospechar de la barra pegada a una letra— se
midió y NO sirve:** el `$\mu/rm$` de `fig2-5` lleva la `/r` pegada a la `u` de `\mu` y es
legítima. El `m/s` en MEDIO de una cadena (`v (m/s)`) queda fuera del aviso a propósito: es
indistinguible de un cambio de cara querido, y su defensa es documental. Cero avisos sobre
los 31 ejemplos.

### Lo que se midió, y que cambia el plan

**El paso 2 dejó de ser prerrequisito.** El plan daba por inevitable meter U+007B/007D al
subset de LM Math para que `\{` funcionara en math, y eso arrastraba reconstruir un paso de
build que no existe (`plan_lmmath.md` dice «re-subsetear es 1 comando», pero ese comando no
está en el árbol). Medido antes de escribir una línea: los tres backends **ya** caen a
Times-Italic ante un byte ausente de `cmmiUnicode()` —SVG lo deja como Latin-1, EPS y PDF
parten el run— y `text_width` lo mide con `serifitalic_metrics_map`, la **misma** partición,
así que la llave sale y el centrado cuadra. El paso 2 baja a mejora tipográfica: hoy la
llave de `$\{x\}$` es de Times junto a paréntesis de LM Math, y eso se nota si conviven.

### Dos cosas que E1 rompía y no eran obvias

1. **`extractGroup` contaba llaves crudas.** Es quien halla los dos grupos balanceados de
   `\frac`, así que `\frac{a\{}{b}` cortaba en el sitio equivocado — y sin una queja, porque
   las llaves *parecen* balanceadas. Ahora salta el par escapado entero.

2. ⚠️ **`tools/arcparity.py` tenía un bug PREEXISTENTE que E1 destapó**, y es el hallazgo
   más útil de la sesión. Barría el PDF entero con una regex de operadores **sin saltar los
   literales de cadena**, así que el rótulo `(5 m/s) Tj` se leía como `5` + `m` (moveto) y
   reventaba con `IndexError`. Cualquier figura con un rótulo tipo «5 m» lo habría tumbado;
   ninguna del corpus lo tenía. Con dos operandos en vez de uno no habría reventado: habría
   **inyectado geometría falsa**, que es peor. Arreglado con `strip_pdf_strings`, que respeta
   anidamiento y `\`, y que **acota** el literal sin cerrar a 8192 bytes: en el stream binario
   de la fuente embebida hay bytes 0x28 sueltos, y sin la cota una fuente se tragaría toda la
   geometría — dejando la compuerta en verde permanente, que es el modo de fallo que estas
   compuertas tienen prohibido. Verificado que **sigue cazando** un arco deformado.

   Los otros dos parsers no comparten el fallo, y por razones distintas: el de EPS ancla con
   `.match` al principio de cada línea, y una línea de texto empieza por `(`; el de SVG solo
   mira atributos `d=`.

### Pruebas

Cuatro fixtures nuevos (`err_ok` 55 → 59) y, sobre todo, **cobertura de glifos en
`examples/texto.mg`**: dos rótulos con los escapes, uno de ellos en math. Sin ellos, perder
E1 volvería al silencio sin mover un golden.

⚠️ **Y ahí está la lección de método de esta sesión.** El primer fixture se escribió vigilando
`symbol name unknown`, que es el aviso que *parecía* pertinente. Se corrió contra un binario
sin el escape y **salía limpio**: el fixture habría pasado con la característica rota. Es la
consecuencia directa de que el fallo de E1 sea silencioso — no hay diagnóstico cuya ausencia
lo delate—. Se cambió al aviso del `\frac`, que con un binario sin E1 **sí** sale, porque la
llave escapada desbalancea el conteo de grupos. **Un fixture no vale por parecerse al bug:
vale si se ha comprobado que FALLA sin el arreglo**, y aquí eso hubo que medirlo, no
suponerlo.

### Nota aparte: un golden rancio de la sesión anterior

Al arrancar, `check` daba `fail=2` (`franck_condon` EPS y PDF) **antes de tocar nada**. No era
E1: el commit `84d466f` metió `if v < vmax1 { … }` dentro del lazo de niveles, y en MG un
bloque `{ }` apila y restaura estado gráfico — de ahí `gsave`/`grestore` de más, con el dibujo
idéntico. Se re-bendijo esa base **antes** de empezar, para no mezclar dos causas en el mismo
diff. Los goldens no van en git, así que esto reaparece cada vez que un commit toca un `.mg`
sin re-capturar.

## 2026-08-06 (bis) — La llave extensible: se dibuja, y se arma en dispositivo

Pasos 4 y 5 de `plan_llaves.md`. La entrega es una primitiva, `brace(depth=, tip=)`, cuyo
vano va en coordenadas de MUNDO y cuya profundidad va en PUNTOS. Esa mezcla no es un
descuido de diseño: es la tesis. Una llave que abarca de 24.5 % a 44 % de reflectancia tiene
que crecer con la ventana, y su gancho no.

### Lo que se decidió, y lo que se midió

**La geometría se dibuja, no sale de la fuente.** El subset de LM Math no trae las piezas
extensibles ni la tabla `MATH` que declara su ensamblado, así que la fuente daría el arte y
no el comportamiento. Es la doctrina que `include/text.h` ya tenía escrita para `\hat`/`\vec`
y la raya de `\frac`. Vive en `include/brace.h`, con el papel de `markers.h`: una fuente de
verdad, tres backends.

**Y se ARMA EN DISPOSITIVO**, que es lo que hace que la ruta B gane. ⚠️ Por eso
`Display::brace` es una virtual nueva y **no** se compone con `moveto`/`lineto`/`curveto`:
esas tres transforman sus argumentos por el marco, así que el gancho se estiraría con la
ventana. Es el mismo trato que `marker` le da a su ancla, y por la misma razón.

⚠️ **Medido, no argumentado:** bajo `scale 4 1` —un transform genuinamente anisótropo— la
llave sale **idéntica**, 10.00 pt de ancho y 113.39 pt de alto, en vez de estirarse cuatro
veces. Ésa es exactamente la familia de `plan_anisotropia.md`, y es lo que descarta tanto
estirar un glifo como estirar una struct de `lib/` con `fit(stretch=true)`.

**El trazo se diseñó antes de escribir C++**, dibujándolo en MetaGráfica: cuatro cuartos de
círculo de radio R = profundidad/2 y dos rectas. Iterar la forma sin recompilar es lo que
hacía valioso el banco de pruebas, y de paso destapó que **negar la profundidad no voltea la
llave**: un radio negativo curva los ganchos al revés en vez de espejar. El costado acabó
saliendo del ORDEN de los dos puntos, que es una sola forma de decirlo y no dos que se puedan
contradecir.

⚠️ **Y la primera versión de la forma estaba MAL, con los cuatro cuartos curvando en el mismo
sentido.** Lo cazó el ojo humano, no una compuerta —las diez estaban en verde: la salida era
byte-estable, los tres backends coincidían y la Capa 3 no tiene nada que decir sobre si una
llave parece una llave—. Cotejada contra la llave de LaTeX: **cada brazo es una S, el gancho
del extremo curva al REVÉS que el arco de la cúspide.** La versión ingenua, además de no
parecer una llave, dejaba un **codo de 90° en cada unión con el vástago**, porque el gancho
llegaba con tangente horizontal a un vástago vertical. Con la curvatura invertida las cuatro
uniones son tangentes y el único quiebre de toda la llave es la cúspide, que es donde debe
estar. Consecuencia útil que confirma la corrección: los dos extremos quedan con tangente
HORIZONTAL, o sea apuntando a lo que la llave abarca — que es exactamente lo que hace el
original de Lillesand, cuyos extremos rematan en trazos horizontales que van a tocar las dos
bandas. Es otra entrada para la lista de «lo que ninguna compuerta contesta es *¿se ve
bien?*» (bitácora 2026-07-20 y 2026-07-28).

En el motor eso pasó a ser un error explícito, y de la clase que este proyecto persigue: sin
la guardia, `depth=-8` dibujaba **exactamente lo mismo** que `depth=8` —`braceRadius` toma el
valor absoluto— y quien lo escribiera esperando el espejo se quedaba mirando una llave que no
se mueve, con salida válida y sin una pista.

**Se saltó el paso 3 del plan** (`lib/llave.mg` como puente). El banco de pruebas fue un `.mg`
de usar y tirar, no una biblioteca: una `lib/` es interfaz que hay que sostener después de que
aterrice la primitiva, y además habría entrado sin cliente en el corpus, que es la cuenta que
`seccion_eficaz.mg` vino a cerrar. Con la primitiva lista el mismo día, el puente nunca hizo
falta.

### Las Béziers, y por qué no arcos

La llave viaja como cúbicas. No es cosmético: **una cúbica es cerrada bajo afinidad y un arco
no**, así que SVG no tiene aquí nada que resolver aparte —a diferencia de los arcos, donde su
comando `A` no admite matriz y hay que sacar los ejes con un SVD—. Es media razón de que los
tres backends salgan idénticos sin un solo caso especial, y la Capa 3 lo confirma en verde.

### El ejemplo, y por qué es el correcto

`examples/reflectancia_vegetacion.mg` (Lillesand fig. 1.7) entra al corpus el mismo día. Es
**la figura que motivó el plan**: su llave del margen derecho había que sustituirla por una
cota de doble flecha. Trae los tres usos del original —uno de la primitiva y **dos literales
dentro del rótulo**, que en el original dice «{Note range of spectral values}» con llaves de
imprenta—, así que ejercita de una vez las dos entregas del día. El rótulo llevaba paréntesis
hasta hoy, y llevaba paréntesis porque las llaves eran inalcanzables.

⚠️ **Y esa segunda cobertura no la puede dar ninguna otra compuerta.** Las negativas de
`test/errors` solo miran stderr y el código de salida: no ven si `\{` DIBUJA una llave o no
dibuja nada. Sin este ejemplo, perder el escape volvería al silencio sin mover un golden.

El vano de la llave no está puesto a ojo: 44.0 y 24.5 son los nodos extremos de `Dt_s` y
`Cb_s`, o sea que la llave abarca lo que abarcan las bandas, y las sigue si se editan.

`ok=96`, diez compuertas en cero, `err_ok` 62.

### Dos remates de la figura, y una conducta de `extend` que no estaba escrita

Revisando el render contra el original salieron dos cosas, ninguna del motor:

**El eje y rebasaba el horizontal.** La caja de datos baja hasta `ymin = -22` solo para
alojar el renglón de bandas espectrales y el nombre del eje x —el mismo recurso de
`fig4-4`—, pero la línea del eje y se dibujaba en todo ese rango, o sea que asomaba por
debajo del cero anunciando una escala que ahí no significa nada.

⚠️ **Lo cierra `extend` en NEGATIVO, que ACORTA — y eso no estaba documentado.** La
referencia decía solo «alarga la línea del eje», y el código lo confirma sin quererlo:
`a1 = p1 − extLo·u`, así que un `extLo` negativo corre el arranque hacia adentro. Va además
en unidades de la **caja**, no de datos, que es lo que hizo fallar el primer intento
(`extend=(-22,0)` sobre una caja de 8.6 unidades se pasó de largo y alargó la línea 453 pt
en vez de acortarla). El recorte se calcula en el `.mg` con el mismo mapeo lineal que usa el
`plot` por dentro. Queda escrito en la referencia es/en: la figura depende de esa conducta,
y sin documentarla el día que alguien acote `extend` a positivos la rompe sin saberlo.

**La banda salía con TAPA.** El polígono de caducifolias se cerraba con un segmento vertical
en 0.90 µm y se contorneaba entero, así que el extremo derecho lucía una vertical que no
significa nada: el dato acaba ahí porque ahí acaba la medición, no porque la banda se cierre.
Se separó el relleno del contorno —`polygon(&Dring, fill=…)` **sin `color=`**, que rellena sin
contornear, y las dos envolventes trazadas aparte como polilíneas abiertas—. El segmento de
cierre sigue existiendo para el relleno; simplemente no se dibuja.

---

## 2026-08-19 — `dspstate.fontFace` hacía dos trabajos, y el segundo pisaba al primero

`PENDIENTES.md` traía desde el 2026-08-01 un ítem con mala fama: **`font "italic"` como
sentencia es un no-op mudo**, con el arreglo obvio ya probado y revertido porque daba
`fail=30 c3fail=2 imgfail=9` — «que rompa la PARIDAD ENTRE BACKENDS es lo que más pesa».
Resultó que ese churn no lo **causaba** el arreglo: lo **destapaba**. Y lo que destapaba era
un defecto que nadie sabía que existía y que llevaba tiempo saliendo publicado.

### El defecto de fondo

`Display::dspstate.fontFace` hacía **dos trabajos a la vez**: la cara **ambiente** del
documento —estado lógico, el que fija la sentencia `font` y el que salvan y restauran
`gsave`/`grestore`— y la cara que **selecciona cada trozo de texto** al dibujarse. Como
`Text::draw` escribía ahí la cara del trozo y nadie la devolvía, **un run `$…$` dejaba LM
Math puesta para el resto del documento**.

No hacía falta nada exótico para verlo. Cinco líneas, con el binario de `ad77078` sin tocar:

```octave
display_size 10 6
world_window 0 10 0 10
text("$x$") { 1 9 }
plot(x=(0,10), y=(0,100), box=(0,0, 9,4.5)) {
  xaxis(step=5, label="tiempo")
}
```

El eje entero —las marcas `0`, `5`, `10` **y** el rótulo— sale en LM Math itálica. En EPS son
ocho `/LMMath findfont` y ni un solo Times-Roman.

Lo sufría el corpus, no solo un repro de laboratorio: la leyenda de **`quickstart`** —la
figura de portada— llevaba «Theoretical» y «Experimental» en itálica, heredadas del
`$y = x^2$` del eje y; la marca **«1»** del eje log de `fig6-4` salía itálica mientras
`.30 .35 .40` iban rectas en el mismo dibujo; y en `fill_styles` los rótulos de `numbers`
salían a cuerpo 9 con el ambiente en 6 —el **tamaño**, no la cara: saltarse `setFontFace` se
salta también el refresco de tamaño, que es lo que ya avisaba el comentario de `Text::draw`—.

⚠️ **Y hacía DISCREPAR a los backends: SVG bien, EPS y PDF mal.** SVG se salvaba **por
accidente**, no por diseño: no tiene `dev_face`, así que leía el `FN_NOFACE` con que
`setRelFontSize` invalida la cara, y su `svgFontAttrs` mapea `FN_NOFACE` al `default:` =
serif recto. La Capa 3 no podía verlo: su invariante (a) cuenta `<tspan>`, **no compara
caras**. Es un hueco real de esa invariante y conviene tenerlo presente.

### El arreglo, en dos piezas y en este orden

1. **La cara del trozo no sobrevive al trozo.** `Display::restoreAmbientFace` (logical-only,
   a propósito: el dispositivo ya quedó con la cara correcta y re-emitirla sería una
   selección de fuente por cada texto sin nada que dibujar) y `Text::draw` la devuelve
   después de `g.text()` — **después**, porque `SVGDisplay::text` lee `dspstate.fontFace`
   para decidir familia, estilo y tabla de codepoints del run. Además `FN_NOFACE` se resuelve
   por una cadena explícita **trozo → línea → documento → Times-Roman**; los dos últimos
   eslabones son nuevos, y sin ellos un trozo heredado *fuera* de una `TextLine` —un rótulo
   de eje sin marcado, que `parse_text` devuelve como `Text` pelón— se saltaba `setFontFace`
   y salía con la fuente que hubiera dejado el texto anterior.
2. **Recién entonces**, `TextStmt` hornea `FN_NOFACE` en vez de `FN_DEFAULT`. Eso es lo que
   hace que `font` alcance a `text()`, que era el ítem original.

### Lo que esto deja como método

📌 **El churn que asustaba era todo el bug de abajo.** Arreglada la pieza (1), la pieza (2)
—la que el tablero daba por peligrosa— sale con **cero churn**. El churn real de (1) fueron
7 goldens en 5 ejemplos, y los cuatro que movieron dibujo se verificaron uno por uno con
`tools/ver.sh --diff`: los cuatro son **correcciones**. Los otros tres dieron **0 px** —
reordenamiento de `findfont/setfont` respecto a un `rmoveto`, que no dependen entre sí.

Es exactamente la forma de los arcos del 2026-07-27: varios síntomas, una causa raíz, y el
síntoma anotado en el tablero no era el bug. Cuando un arreglo de una línea produce un churn
desproporcionado, la hipótesis por defecto debería ser **«está destapando algo»** y no «es
peligroso»; la diferencia entre las dos son veinte minutos de mirar un diff.

💡 **La referencia ya documentaba lo correcto.** §7.5 lista `font` entre las sentencias de
estado, junto a `color` y `line_width`, cuya semántica el bloque de código de esa misma
sección enseña sin ambigüedad. No hubo que corregir documentación ni re-sellar
`reference.md`: el arreglo puso al **compilador** de acuerdo con su propia documentación, que
llevaba razón desde antes.

### La red

🔒 **`examples/texto.mg`, tres líneas al final.** Es la ÚNICA red de la pieza (2), por la
razón de siempre en este proyecto: cerrarla no movió un golden, así que perderla tampoco lo
movería —misma situación que el bug de ámbito que guarda `seccion_eficaz`—. Las tres fijan
cosas distintas y hay que conservar las tres: la ambiente llegando a un `text()` sin marcado,
la ambiente **sobreviviendo** a un run math, y `font=` por-primitiva ganándole a la ambiente.

Verificado reintroduciendo los dos bugs por separado: la pieza (2) da `fail=3` en los tres
backends; la pieza (1), `fail=21 c3fail=2 imgfail=11`.

---

## 2026-08-19 (bis) — El lazo de las ondas nunca recibió las cotas de sus propias NOTAS

`franck_condon.mg` abortaba con `xe1 ≳ 0.052`. Venía arrastrándose desde el 2026-08-05: el
barrido paramétrico de aquel día lo destapó, se arregló **el lazo de los niveles no
resueltos** (`84d466f`, cotas `vmax` y `smax`) y este otro quedó anotado y sin hacer, viviendo
solo en la conversación. Al abrirlo resultó que no era un fallo sino **tres**, y que el
diagnóstico guardado —«la colocación del rótulo»— era solo el primero.

### Los tres, y por qué son el mismo

El lazo de las funciones de onda (`for v = 0 to 6`) es el hermano del que se arregló en
agosto, y **nunca recibió la guarda que aquél sí tiene**. Sus NOTAS ya traían las fórmulas
(`vmax = 1/(2·xe) − ½`); lo que faltaba era aplicarlas aquí.

1. 🐞 **El aborto reportado.** `xl = re − ln(1 − sqrt((E+elab)/D))/a` sitúa el rótulo en el
   retorno externo de una energía **ficticia** `E + elab`. Ese punto **deja de existir**
   cuando `E + elab ≥ D`: pasada la disociación la curva de Morse ya no vuelve. Cuadra al
   dígito con lo que imprimía — en `0.052` falla v=6 (`1 − sqrt = −0.00322`, y el mensaje
   decía `-0.003221`); en `0.060` falla antes v=5, con `−0.006465`, que es exactamente lo que
   salía. **No era «el rótulo es frágil»: su construcción entera suponía un retorno que ahí
   no hay.**
2. 🐞 **Un segundo aborto, latente y en otra línea.** Con `xe1 = 1/13` **exacto** (`0.0769231`)
   revienta `rp = re − ln(1−s)/a` con `ln: argumento no positivo: 0.000000`, o sea `s = 1`
   clavado: un `v` que cae **justo** en `vmax`. Es la misma coincidencia que las NOTAS ya
   describían para el lazo vecino (el caso `xe1 = 0.040`), en un sitio donde nadie la había
   buscado. ⚠️ Y no es medida nula en la práctica: los dos valores que la disparan —`0.040`,
   `1/13`— son de los que uno teclea.
3. 🐞 **Niveles que NO EXISTEN, en silencio.** Pasado `xe ≈ 0.077` el lazo dibuja la rama
   **descendente** de la parábola: en `xe1 = 0.090` el nivel v=6 sale **por debajo** de v=5.
   Compila, se ve plausible y es falso — exactamente lo que motivó `84d466f`, aquí intacto.

### Los arreglos

(1) es el idioma que el propio archivo ya usa treinta líneas más arriba (`rext = rfin` y
después `if s < smax1 { rext = … }`): se asigna primero la salida segura y el `if` la mejora.
La cota lejana **no es un número inventado** — es la misma a la que lo acotan las dos líneas
siguientes, que ya estaban ahí. (2) y (3) los cierra una sola guarda, `if v < vmaxp` con
`vmaxp = 1/(2·xe) − ½` del pozo en curso; estricta a propósito, que es lo que excluye el `v`
que cae justo en `vmax`.

📌 **Se descartó una alternativa de diff más barato**, y conviene no re-litigarla: acotar el
`for` con `vmaxp` en vez de envolver el cuerpo. MG **trunca** una cota fraccionaria (medido:
`to 6.64` da v=0..6, `to 5.06` da v=0..5), así que funcionaría para (3) — pero **no para
(2)**: con `vmax = 6.000` exacto el v=6 sigue entrando. El reindentado del cuerpo es el precio
de cubrir el caso exacto.

### Churn: ninguno, y medido

**SVG byte-idéntico**, EPS y PDF movidos solo por los `gsave`/`grestore` de los dos `if`
nuevos, y `ver.sh --diff` da **0 px en los dos**. `docs/img/franck_condon.svg` no cambió ni un
byte. Es la misma firma que dejó `84d466f`, y por la misma razón: las guardas no recortan nada
con los parámetros publicados (`xe1 = 0.028`) ni con los de la variante del README (`0.045`) —
están para el que mueva `xe`, que es de lo que presume la figura.

⚠️ **`citafail` en cero, y esta vez importaba**: la compuerta nació el 2026-08-05 justo porque
el arreglo *anterior* de este mismo archivo pudrió una línea que los dos README citaban
textualmente. Editarlo otra vez sin tocar una cita es lo que ella verifica.

### Lo que deja como método

**El barrido paramétrico volvió a pagar, y esta vez encontró lo que la sesión anterior no
buscó.** Aquel barrido paró en el primer aborto y arregló el lazo que lo produjo; los otros
dos defectos estaban a un par de valores de distancia. La lección no es «barre», que ya
estaba: es **barre hasta que deje de fallar, no hasta que compile el valor que te importaba**.
Aquí eso son cuatro valores más (`1/13`, `0.080`, `0.090`, `0.100`) y encontró dos bugs.

## 2026-08-30 — Dos piezas de mobiliario que nadie ejercitaba

Dos reportes de una sesión que **usa** el compilador —está construyendo un termodiagrama— y
no lo desarrolla. Los dos resultaron de la misma familia: **cosas que se emiten fuera del
flujo normal y que ninguna figura del corpus ejercita**, así que podían estar mal sin mover
un byte de ningún golden.

### 1. Un símbolo desconocido dentro de `$…$` dejaba basura en la figura

`text("($^\circ$C)")` imprimía `Error: Unrecognized variable <circ>`, **salía con código 0** y
dibujaba `(irc C)`. Fuera de math el mismo símbolo hace lo que documenta §6: avisa y
descarta. La rama de `_`/`^` es una **segunda implementación, más pobre**, del escaneo de
`\comando` —vive 240 líneas más arriba que la buena— y había divergido en las tres cosas a la
vez: el nombre del diagnóstico, la severidad y el avance del índice. Sin `it = v_end - 1` los
caracteres restantes del nombre se escupían como texto literal.

Arreglado igualando la rama principal: `Warning: symbol name unknown circ`, y descartar de
verdad. Ni el mensaje ni la conducta son nuevos — son los que `docs/referencia.md` §6 ya
prometía, o sea que el código contradecía al documento y no al revés. Verificado en las siete
variantes de la familia (`$^\circ$`, `$_\circ$`, `$^{\circ}$`, `$x^\circ y$`, con y sin
texto después).

📌 Lo que el reporte señalaba y conviene no perder: **«Error» + código 0 es el peor modo de
fallo para una cadena automática** — el guion de arriba no puede ni fallar ni confiar.

Red: `test/errors/simbolo_desconocido_en_indice.mg` (`EXPECT_WARN`), verificada
reconstruyendo `bin/mg` desde `HEAD:src/text_parser.cpp` — con el bug dentro, falla.
⚠️ Y lo que esa red **no** puede ver está escrito en su encabezado: la compuerta solo mira
stderr y el código de salida, así que la mitad que de verdad dolía —los glifos sobrantes—
le es invisible. Fijarla pediría una línea en el golden de `examples/texto.mg`, y el precio
sería un aviso permanente en cada compilación del corpus: la única salida donde un aviso
significa «revisa esto». La afirmación se partió a propósito.

#### Y al revisarlo apareció que era una de CINCO, no una

El símbolo desconocido era la única de las cinco divergencias **que hablaba**. Medidas una
por una en la rama de `_`/`^` sin llaves, con el arreglo de arriba ya puesto:

| entrada | salía | debía |
|---|---|---|
| `$x^\{$Z` | nada, **y la `Z` en itálica math** | `{` (escape E1) |
| `$x^\,y$` | una **coma literal** | espacio fino |
| `$x^\quad y$` | «unknown quad» | espacio de 1 em |
| `$x^\sin$` | «unknown sin» | «sin» en redonda |
| `$x^\frac{p}{q}$` | «unknown frac» + «pq» derramados | la fracción |

📌 **El diagnóstico, que es lo que hay que retener:** la forma CON llaves (`$x^{\frac…}$`)
funciona porque **no reimplementa nada** — cae en el `case '{'`, hace `tspush()` y **vuelve al
bucle principal**, así que la atiende el escáner bueno. La forma sin llaves funciona solo
hasta donde llega su copia. No son cinco bugs: es una duplicación, y **cada cosa nueva que se
le añada al marcado va a nacer rota ahí, en silencio**, como nació el escape E1 el 2026-08-06
sin que nadie lo notara en 24 días.

Las cinco quedan cerradas a mano: barra colgante, espaciado explícito, E1 y las seis
funciones de `math_functions` (que se **acumulan** en vez de llamar a `add_word` — add_word
descarga con su propio `tspush`/`tspop` y se llevaría por delante el tamaño y el nivel del
índice). Las tres que piden grupo (`\frac`, `\hat`, `\vec`) no se implementan sino que se
**diagnostican**: ahí no hay dónde ponerlas —el índice se descarga por `textflush` con el
estado del texto, mientras que `Fraction` y `Accent` son ítems 2-D que van a `text_line` y no
saben del índice—, así que el aviso dice qué escribir (`x^{\frac{…}}`) en vez de mentir con
«unknown», y **consume los grupos**, que si no derraman «pq» — el mismo defecto que este
archivo acababa de cerrar para el nombre. ⚠️ Un mensaje que miente sobre la causa cuesta más
que no decir nada: manda a buscar el símbolo que falta en vez de a poner las llaves.

**La duplicación sigue en pie y está anotada en `PENDIENTES.md`.** El arreglo de fondo es que
`^`/`_` sin llaves no escanee: que consuma *un átomo* delegando en el bucle principal, que es
lo que hace TeX y lo que la forma con llaves ya hace; los tres comandos con grupo saldrían
gratis. Toca la máquina de `tspush`/`tspop`, de lo menos cubierto del archivo, y hoy no hay
figura que lo pida.

Red, en dos capas porque una sola no alcanza: `test/errors/indice_grupo_sin_llaves.mg`
(`EXPECT_WARN`) e `indice_escape_y_funcion.mg` (`EXPECT_NO_WARN`) fijan **stderr** —las dos
verificadas contra el binario anterior—, y una línea nueva en `examples/texto.mg` fija los
**glifos**, que es lo que ninguna prueba de `test/errors` puede ver: que la llave se dibuje a
tamaño de índice y elevada, que `sin` salga en redonda y que `\,` **no** dibuje una coma. Va
justo debajo de las dos líneas de escapes que ya estaban, por la misma razón que aquéllas
existen. Mirada, además de medida: `tools/ver.sh` y la imagen ampliada.

### 2. Un `rule` no obedecía al estilo de su bloque

`plot { color "blue"  rule(y=2) }` salía negro. El cuerpo del plot se ejecuta dentro de un
`GS_PUSHSTATE`/`GS_POPSTATE` —el que impide que un `fill` del contenido se fugue a los ejes—
y los `rule` se emiten **después** de ese pop, para quedar encima del contenido; el estado
que les llegaba era el de **fuera** del plot. Dos `rule` del mismo bloque salían idénticos
aunque hubiera un `color` entre ellos.

Ahora un `rule` hereda el estilo vigente **en el punto del bloque donde está escrito** (§5:
una sentencia de estado vale desde donde aparece), y sus `color=`/`dash=`/`line_width=` siguen
ganando sobre lo heredado. `RuleStmt::bodyIndex` guarda su sitio en el cuerpo —se pierde si
no, porque los rule se sacan a su propio vector— y `PlotStmt` **reproduce** las sentencias que
lo preceden. Replay y no captura porque el parser no lleva una máquina de estado: emite
Attributes, así que «el estado en este punto» no existe como valor que copiar.

**El filtro no es cosmético: son los TRES que `rule` acepta como argumento.** Reproducir todo
`StateStmt` —que es lo que pedía el diseño original— hunde el cambio, porque `fill` es uno de
ellos:

```
plot { fill "black"  …  polyline { 0 5  10 5 } }
→ <path d="M 28.3 85.0 L 198.4 85.0" fill="#000000" stroke="none" />
```

Una polilínea con `fill` vigente sale **rellena y sin trazo**: un path de un solo segmento,
área nula, **invisible en SVG y PDF** (EPS lo tolera). Un `rule` emite exactamente ese ítem.
Es la Lección 6 literal, reintroducida por la puerta de atrás — y la invariante (b) de la
Capa 3 está afinada para cazarla, pero mira el corpus, y en el corpus no hay ni un `rule`.
Con el filtro la regla además se explica sola: **hereda lo mismo que puede recibir**. Fuera
quedan `font_size` (para eso está `label_size=`) y `hatch`/`gradient`, que no pintan nada
sobre una línea trazada pero replicarían sus definiciones.

📌 **Una duda que se resolvió midiendo, y que cambió el juicio sobre el diseño.** Un replay
del nivel superior del cuerpo parecía una aproximación —«funciona si el `color` está suelto,
y en silencio no si está dentro de un `if`»—, que es la clase de regla a medias que aquí se
paga cara. Medido: los cuerpos de `if`, `for` y `{ }` **acotan el estado** (un `color` dentro
de ellos no alcanza a la sentencia siguiente), y una struct invocada también. O sea que el
replay **no aproxima el alcance léxico: lo reproduce**.

⚠️ Con **una** excepción, que hay que conocer antes de tocar esto: `IncludeStmt::exec`
empalma las sentencias del archivo incluido **sin** push/pop, así que un `color` en la cabeza
de un `.mg` incluido sí alcanza a lo que sigue —medido—. Por eso el replay lo atraviesa
recursando en `prog`; es el único `Stmt` que lo necesita.

⚠️ **Y una propiedad que el cambio estuvo a punto de romper por la espalda:** la muestra de
la leyenda automática (§13.9) se dibuja con `RuleStmt::emitStyle`, o sea con los argumentos
del rule y nada más. Con la herencia dentro, un `rule` que tomara su color del bloque habría
dibujado la línea azul y su muestra negra — y esa leyenda existe justamente porque *muestra y
línea no pueden divergir*, que es el defecto que la explícita acepta a cambio de control. Por
eso lo heredado se emite desde **un solo sitio** (`RuleStmt::emitInherited`), al que llaman
los dos. Verificado: con `color "blue"` en el cuerpo, línea y muestra salen las dos
`0.6 #0000FF dotted`, y el rule con `color="green"` las dos verdes.

**La asimetría con `xaxis`/`yaxis`/`legend`/`table` es deliberada** y está documentada en §11:
un `rule` es **contenido** —una línea dibujada, de la misma naturaleza que la curva—, mientras
que ejes y leyenda son el **cromo** del plot, con sus defaults y sus estilos propios. Sin ese
criterio el cambio dejaría una excepción sin razón, que es peor que la regla vieja.

### Lo que este par deja como pendiente

**`rule` no tiene ni una golden.** Sus únicas apariciones en el árbol son
`test/errors/rule_suelto.mg` (negativa) y los dos bloques de la referencia, que `docfail`
solo compila. Por eso este cambio no movió un solo byte (`ok=96 … fail=0` antes y después),
y por eso el bug pudo vivir ahí. La cobertura llega con el termodiagrama que motivó el
reporte; cuando entre, su cuerpo tiene que llevar, además de los notables: un `color` o
`line_width` **antes** de un `rule` (la herencia posicional), un `rule` con `color=` propio
(la precedencia) y un `fill` **antes** de un `rule` (el filtro; si alguien lo ensancha, es la
invariante (b) de la Capa 3 la que tiene que sonar, y para sonar necesita esta figura).

## 2026-08-30 (bis) — `rule` estrena golden, y `table` estrena el suyo

El termodiagrama que motivó los dos reportes de la mañana entró al corpus, y con él se cerró
el hueco que aquéllos habían dejado a la vista: **`rule` (§13.8) no tenía ni una figura, y
`table`/`row` (§13.10) tampoco** — una sección entera de la referencia que no compilaba nadie.
Las dos podían estar rotas sin mover un byte de ningún golden, que es exactamente por qué el
bug del estilo pudo vivir ahí.

### `skewt_golfo.mg` — sondeo NUCAPS del Golfo de México

Es **generado** (`skewt.py`, fuera de este repo, a partir de un granule NUCAPS que tampoco
está aquí), como los mapas de `lib/`. Antes de entrar se le corrió todo lo que se le puede
correr a una figura que aún no es corpus: los tres backends en 25 ms, `gs` limpio sobre el
EPS, y la Capa 3 a mano —texto `34/34/34`, cero líneas rellenas sin trazo, cero degradados—.

📌 **Y tenía una sentencia muerta**, que es lo que se gana mirando y no solo compilando:

```
color "black"  line_width 0.4  dash "solid"
xaxis(...)   yaxis(...)
```

En la salida no había **ni un trazo negro de 0.4**: los ejes y el marco salían al ancho
ambiente. Es la asimetría que documentamos esta misma mañana —un `rule` es contenido y hereda
del bloque; ejes, leyenda y tabla son el cromo del plot y no—, y aquí estaba en libertad, con
los dos casos a quince líneas de distancia **en el mismo archivo**: el `color "gray"` de
encima de las isobaras SÍ llega, el `line_width 0.4` de encima de los ejes NO.

⚠️ Antes de arreglarlo se midió si convenía extender la herencia a los ejes, y el corpus dice
que no: de las siete figuras con estado antes de un eje, **tres ya lo estilan por argumento**
(`fig1`, `fig4-4`, `fig6-4`) —el idioma establecido— y extenderla movería `quickstart` y
`reflectancia_vegetacion`, las dos publicadas. El arreglo es mover el ancho del cromo **fuera**
del `plot`, que es donde el cromo lo lee, y borrar la sentencia muerta.

### `franck_condon` ya dibujaba dos `rule` a mano

```
line_width 0.15   dash "dashed"
polyline { 0.66 D1  rfin D1 }
polyline { 0.66 (Te+D2)  rfin (Te+D2) }
```

De `0.66` a `rfin` es exactamente el rango `x=` del plot, o sea la caja entera, y lo que
señalan son los **límites de disociación**: el valor notable de manual. Sustituidas por
`rule(y=D1)` y `rule(y=(Te+D2))`, con la misma guardia que tuvo el renombre `fig4-5`→`fig4-4`
—que el cambio sea PURO—: `ver.sh --diff` da **0 px** en la figura y **0 px** en su variante
`franck_condon_anarm`, con piso de ruido 0. Los goldens sí se mueven, porque los notables se
emiten después del contenido y cambia el ORDEN de los operadores; el dibujo no.

Las dos figuras cubren mitades distintas de `rule` y hacen falta las dos: en `skewt_golfo` los
diez notables son **literales y rotulados** (`label_at="axis"`), en `franck_condon` son
**expresiones evaluadas** y sin rótulo. Y las dos son clientes de la herencia nueva: las
isobaras salen grises 0.25 y las líneas de disociación punteadas 0.15 **por el estado del
bloque**, no por argumento propio — con el binario de ayer saldrían negras de 1 pt.

⚠️ **Lo que sigue sin cubrir es el FILTRO**: ninguna de las dos tiene un `fill` de nivel
superior en el cuerpo del plot antes de un `rule`, así que si alguien ensancha el filtro y
deja que `fill` se reproduzca, el notable saldría relleno e invisible y la invariante (b) de la
Capa 3 no tendría dónde verlo. Se barrió el corpus: el único con un `fill` así es `fig6-4`, y
ahí un `rule` sería decorativo —y lleva número de figura, que es promesa de fidelidad—. Queda
pedido al generador del Skew-T, donde sale natural: **sombrear el área de CAPE**, que es la
anotación estándar del diagrama y cuyo valor ya aparece en el `table`.

`ok=96` → **`ok=99`**, y con eso se actualizaron los conteos de `CLAUDE.md` y `PENDIENTES.md`,
que traían 32 ejemplos y 96 goldens; la galería, de paso, decía «27 tarjetas» y son **32**.

## 2026-08-30 (ter) — Cambiar el tamaño de la letra borraba la cara del documento

Lo encontró alguien haciendo un logo, no una compuerta. En `lanot_logo.mg` quedó escrito el
síntoma tal cual: «`font "sanserif"` no lo heredó text, será un bug?», con el arreglo a mano
—`font=` como argumento— al lado. Sí era un bug, y **no era de `text`**.

### El diagnóstico

`EPSDisplay::setFontSize` y `PDFDisplay::setFontSize` hacían esto:

```cpp
  Display::setFontSize(fz);
  dspstate.fontFace = FN_NOFACE;   // force to set font
```

O sea que usaban la cara **AMBIENTE** —el estado lógico, el que fija `font` y salvan
`gsave`/`grestore`— como **bandera de dispositivo sucio**. Cambiar el tamaño **borraba la cara
del documento**, y todo texto que la heredara (cualquier `text()` sin `font=`, más los rótulos
de axis y legend) caía a Times-Roman. `Display::setRelFontSize` tenía la tercera copia del
mismo patrón, inofensiva sólo porque su único llamador fija la cara acto seguido.

Medido con `font "sanserif"` + `font_size 20` + dos `text()`:

| backend | antes | ahora |
|---|---|---|
| SVG | Helvetica, Helvetica ✅ | igual |
| EPS | `/Helvetica findfont 10` … `/Times-Roman findfont 20` ❌ | `/Helvetica findfont 20` |
| PDF | referencia `/Helvetica` **y** `/Times-Roman` ❌ | sólo `/Helvetica` |

📌 **Es la tercera instancia de la confusión del 2026-08-19**, con su firma completa: **EPS y
PDF mal, SVG bien** —porque no tiene `dev_face` y resuelve la cara por elemento—, las tres
salidas byte-estables, el golden bendiciendo y la invariante (a) de la Capa 3 sin poder verlo,
porque cuenta operaciones de texto y **no compara caras**.

⚠️ **Y peor que el caso reportado:** en el logo el tamaño iba en el propio `text(size=60)`, o
sea dentro de su push/pop, así que el estropicio moría con él. Un `font_size` **como
sentencia** no tiene quien lo restaure: deja la cara rota **para el resto del documento**.

### El arreglo, que es borrar

Las tres líneas. No hacía falta forzar nada: el guard de `EPSDisplay::setFontFace` ya compara
contra `dev_face` **y** `dev_size` —con `relfontsize` dentro—, así que un cambio de tamaño
re-emite solo; PDF fija fuente y tamaño en **cada** dibujo (`HPDF_Page_SetFontAndSize`); SVG
resuelve por elemento. La invalidación correcta ya existía y va contra el estado de
DISPOSITIVO, que es donde debe ir.

### Por qué el corpus estaba ciego, y cómo deja de estarlo

Los cuatro ejemplos con sentencia `font` —`fig4-4`, `reflectancia_vegetacion`, `symbols`,
`turning_points`— piden **`"roman"`**, que es la cara por defecto: borrarla y caer a
Times-Roman da exactamente el mismo resultado. Ninguna figura combinaba una cara ambiente
distinta de la default con un cambio de tamaño. Por eso el arreglo **no movió un solo golden**
(`ok=99 fail=0` antes y después), que es la prueba de que ninguna compuerta podía cazarlo.

La red va donde ya vivía la de `font` como sentencia: el bloque final de `examples/texto.mg`,
que pasa de tres líneas a **cinco** —la nueva pareja fija que la ambiente sobreviva al cambio
de tamaño por ATRIBUTO y por SENTENCIA—. Verificada como se verifica aquí: con el bug
reintroducido, esas dos líneas salen en `/ISOTimes-Roman` en vez de `/ISOTimes-Italic`.

📌 **Y esto le da a la compuerta PROPUESTA de paridad de CARA su segundo caso real** en once
días (`PENDIENTES.md`). El primero se descubrió publicado en la portada; éste, en un logo de
alguien. Ninguno lo encontró una compuerta.

Cerrado en la sesión del 2026-08-31 — **los mapas de `lib/` adelgazan a la mitad, y la
decimación se integra en `geo2mg.py`**. Salió de una pregunta de uso: `lib/fulldisk_map.mg`
se estaba usando como logo en otro proyecto, y a 2 cm de diámetro pesaba 51 KB de PDF por
un dibujo donde la mitad de sus vértices cae bajo el píxel de la impresora.

- **La medida que decidió todo fue EL PEOR PÍXEL, no cuántos cambian.** Contar píxeles
  distintos no sirve aquí: una costa de miles de vértices mueve miles de píxeles de
  antialiasing sin que se mueva un contorno, y el número depende además del rasterizador
  (a `--eps 0.001` Chrome daba 0 píxeles «visibles» donde `pdftoppm` daba 1230). El peor
  píxel sí es interpretable, porque tiene una unidad natural: un píxel que voltea de
  tierra (`#e6d3a3`) a océano (`steelblue`) vale **93/255** en gris. Con eso, sobre
  `elevacion_solar` a su tamaño publicado (disco de 7.37 cm, 300 dpi):

  | `--simplify` | vértices (3 mapas) | peor píxel | lectura |
  |---|---|---|---|
  | 0 | 92 % | 4 % de un volteo | colineales y duplicados: sin pérdida |
  | 0.0002 | 69 % | 12 % | |
  | **0.001** | **50 %** | **27 %** | ningún contorno se mueve |
  | 0.002 | — | 42 % | |
  | 0.004 | — | **81 %** | la silueta SÍ se movió |

  Por debajo de ~0.002 ningún píxel se acerca a voltear: todo el cambio es sombreado de
  borde. En 0.004 el peor píxel recorre el 81 % de un volteo, y mirándolo se ve por qué —
  se aplana Baja California y Centroamérica se vuelve angulosa. **Los dos métodos, la
  métrica y el ojo, coincidieron**, que es la única razón para confiar en la métrica.

- **Los tres mapas se regeneran con `--simplify 0.001`**: 12582 → 6260 vértices, y la
  salida de sus tres figuras baja ~30 % (el SVG de `elevacion_solar`, de 128 a 86 KB).
  ⚠️ **0.004 es para un LOGO de 2 cm y no para `lib/`.** Un mapa decimado sirve al tamaño
  para el que se decimó; la variante de logo se saca con `tools/simplifica_mg.py` donde se
  use y **no se committea**, porque committearla invitaría a usarla grande.

- **Por qué la decimación acabó DENTRO de `geo2mg.py` y no solo en un tool aparte.** La
  primera versión era `tools/simplifica_mg.py`, que decima un `.mg` ya generado. Funciona,
  pero deja los mapas de `lib/` con una receta de **dos pasos** en su encabezado, y la
  lección de `skewt_golfo.mg` (2026-08-30) es exactamente que un archivo generado cuyo
  encabezado no reproduce el archivo se repone denso en la siguiente corrida, en silencio.
  Con `--simplify` el encabezado vuelve a registrar **un** comando. El tool aparte se queda
  para el caso que sí lo necesita —sacar la variante de logo sin geopandas ni los datos de
  Natural Earth, que no están en el repo— y **`geo2mg.py` importa de él** el
  Douglas-Peucker en vez de recopiarlo: dos mapas «al mismo eps» con distinta geometría
  sería la peor forma de que esto se pudra.

- ⚠️ **`--simplify` NO es la `--tolerance` que `geo2mg.py` ya tenía**, y conviene no
  confundirlas nunca: aquélla va en **grados** y **antes** de proyectar. Lo que decide si
  un vértice se ve es su error **después**, en fracciones del radio del disco — un grado
  vale un tramo distinto en el centro que junto al limbo, donde ortho comprime
  radialmente. Las dos puertas a la operación correcta difieren solo en el momento:
  `--simplify` decima en plena precisión antes de redondear a 4 decimales (el orden
  correcto), `--eps` sobre las ya redondeadas. Al mismo 0.001 dan 1715 y 1722 vértices.

- **Dos defectos que salieron al intentar reproducir un mapa desde su propia receta**, y
  que son la razón por la que vale la pena intentarlo: el comando registrado **no incluía
  `--nombre`**, así que bautizaba el struct por el nombre de salida (`struct Repro_fulldisk`)
  y ningún `include` lo encontraba; y emitía `--color-tierra #e6d3a3` **sin comillas**, o
  sea que al pegarlo en una terminal el `#` abría un comentario y se comía el resto de la
  línea. Los dos arreglados. Ahora los tres mapas se reproducen **verbatim** desde su
  encabezado — verificado ejecutándolo tal cual y comparando.

- **Un anillo que se decima a menos de 3 vértices se descarta con aviso.** No es un
  polígono chico: es un relleno de **área cero**, justo lo que caza la invariante (b) de
  la Capa 3. A 0.001 no ocurre; la guarda existe para que subir el eps no meta callado un
  path invisible.

- **`--simplify 0` no es un no-op, y por eso corre siempre**: quita colineales exactos y
  duplicados consecutivos —13 de estos últimos traía `fulldisk_map`, o sea segmentos
  degenerados—. Saneo sin pérdida.

- **Undécima entrada de la compuerta de humo** (`humofail`): `simplifica_mg.py` no la corre
  ninguna figura del corpus —su usuario vive fuera del repo— y depende del **formato** en
  que `geo2mg.py` emite los bloques, que no es contrato de nadie. La compuerta decima el
  mapa, exige que `bin/mg` compile el resultado y que de verdad haya **quitado** puntos.
  ⚠️ Esa tercera afirmación es la que caza el fallo callado: si el regex deja de reconocer
  los bloques, el tool copia el archivo intacto, **termina con éxito y compila igual de
  bien**. Verificada por las dos vías (rompiendo el regex y volviendo la decimación un
  no-op), `humofail=1` con las otras nueve en cero. El eps de la compuerta es 0.02, no el
  0.004 de un logo, para que su margen no dependa de lo decimado que esté `lib/`.

- **Aparte, un segfault del backend SVG** que apareció de paso: `bin/mg fig.mg
  /ruta/inexistente/x.svg` salía con **rc=139** mientras EPS y PDF salían con 1 y un
  mensaje. `SVGDisplay::start` hacía `return` tras un `fopen` fallido y seguía adelante con
  `file` en nulo hasta el primer `fprintf`. Es la asimetría de siempre —un backend que se
  porta distinto donde los otros dos aciertan— y **ninguna compuerta puede verla**: las
  negativas de `test/errors` compilan a una ruta que sí existe, así que este camino no
  tiene forma de declararse ahí.

Cerrado en la sesión del 2026-09-30 — **la compuerta de paridad de CARA tipográfica**
(invariante (e) de la Capa 3, `tools/fontparity.py`, cuenta en `c3fail`). Estaba propuesta
desde el 2026-08-19 y juntó su segundo caso real el 2026-08-30; las dos veces la firma fue la
misma —EPS y PDF mal, SVG bien, las diez compuertas verdes— y a ninguna la encontró una
compuerta.

- **Cómo:** la invariante (a) ya garantiza que los tres emiten el mismo número de trozos de
  texto y en el mismo orden, así que se alinean por posición y se compara la cara de cada
  uno. El trabajo es la normalización: EPS nombra `/ISOTimes-Italic`, `/LMMath`,
  `/LMMathSym`; PDF `/Fn` → `/BaseFont` (con el prefijo de subset `HPDFAA+`); SVG pone familia,
  estilo y peso en atributos del `<tspan>`. Todo se reduce a `math` o `roman|sans|mono` ±
  bold/italic. La fuente se sigue a través de `gsave`/`grestore` y `q`/`Q`, porque en los dos
  formatos es parte del estado que se restaura. El `Symbol` base-14 del PDF queda como cara
  propia: es el respaldo degradado, y verlo en un `Tj` ya es un desacuerdo.
- **El tamaño NO entra**, a propósito: tiene otra semántica en cada backend y no es la clase
  de fallo que la motivó.
- **Cero falsos positivos** en el corpus: 1164 trozos roman, 888 math, 129 italic, 30 bold, 3
  mono, en cada uno de los tres formatos.
- **Verificada reintroduciendo los dos bugs.** La pieza (1) del arreglo del 2026-08-19
  (`if (face != FN_NOFACE) setFontFace`, sin `restoreAmbientFace`) da C3FAIL en `fig6-4`,
  `franck_condon`, `gravitacion_orbita`, `line_patterns` y `quickstart`. El del 2026-08-30
  (`setFontSize` poniendo `FN_NOFACE`) da C3FAIL en `texto`, y por `run.sh` completo
  `c3fail=1`. El golden también se pone rojo ahí (`fail=2`), pero ése se apaga con
  `capture`; esta no tiene nada que bendecir.
- ⚠️ **El primer intento de verificación salió VERDE, y es la lección:** quitar SOLO
  `restoreAmbientFace` no reproduce el bug original, porque SVG también lee
  `dspstate.fontFace` y se estropea igual que los otros dos. Tres backends que se equivocan
  a la par no son un problema de paridad. La compuerta ve lo que un backend hace DISTINTO;
  un error del estado lógico, aguas arriba de los tres, sigue siendo cosa del golden y de
  `ver.sh`.

## 2026-10-19 — El PDF se comprime

Lo destapó la Fig. 3 del artículo de ceniza (Journal of Applied Volcanology): el PDF de `mg`
pesaba **183 KB** y pasado por Ghostscript quedaba en 16 KB, visualmente idéntico. Ningún flujo
iba con `FlateDecode`; el 72 % del archivo era el `CIDToGIDMap` de LM Math —2 bytes × 65 535
CID, casi todo ceros—, presente en cada figura con un solo símbolo matemático.

### El arreglo es una línea, y su posición importa

`HPDF_SetCompressionMode(pdf, HPDF_COMP_ALL)` en `PDFDisplay::start`, **antes** de
`HPDF_AddPage`: libharu le pone el filtro a la página al crearla (`hpdf_doc.c`), así que puesto
después comprimiría la fuente y no el contenido. El `CIDToGIDMap` hereda el filtro de la fuente
(`hpdf_font_cid.c`). libharu ya venía compilado con zlib (`LIBHPDF_HAVE_ZLIB`, `-lz`); no hubo
que tocar el vendor. Corpus: **3.2 MB → 388 KB**. Sigue siendo byte-determinista (dos corridas,
`cmp`) y Ghostscript lo interpreta.

### Lo que costó: la Capa 3 leía el PDF en claro

Las invariantes (a) y (d) cuentan `Tj` y `/ShN sh` con grep, y `arcparity.py`/`fontparity.py`
parsean operadores: todas dependían de que libharu no comprimiera. Se descartó una variable de
entorno que apagara la compresión para las pruebas —sería probar un archivo distinto del que se
entrega— y se escribió **`tools/pdfinflate.py`**: quita `/Filter [ /FlateDecode ]` e infla cada
flujo, usando el `unused_data` de zlib para saber dónde termina (las `/Length` de libharu son
referencias indirectas, y buscar `endstream` puede dar con esos bytes dentro del comprimido). El
golden compara el comprimido; la Capa 3, la copia inflada.

- **Verificación de que no se perdió nada:** los 33 PDF inflados son **byte-idénticos** a los de
  antes del cambio, salvo los valores de `/Length` y la tabla xref. O sea que el contenido no se
  movió; solo cambió el empaque.
- **Verificación de que la compuerta sigue viendo:** con `HPDF_Page_ShowText` anulado, C3FAIL
  en (a) (`8/8/0` en `angulo_solido`) y en (e). Si el inflador no reconoce el formato, **falla**
  en vez de devolver el binario: contar sobre comprimido daría cero de todo y saldría verde.
- **Página en blanco** (`curvas3`): libharu declara el filtro y no escribe ni la cabecera zlib.
  Ningún lector protesta (`gs` lo abre); el inflador lo deja vacío.
- **Linux ↔ Windows:** 33/33 idénticos con el `.exe` bajo wine. Ahora eso depende también de que
  las dos zlib (sistema y `libz-mingw-w64-dev`, 1.3.1 ambas aquí) compriman igual; el workflow
  de release lo seguirá vigilando.

Movió los 33 goldens PDF y nada más (`ok=99`, traductor `ok=14`). Queda la otra mitad del
reporte —Times sin incrustar—, en `PENDIENTES.md`.

## 2026-10-19 (bis) — El PDF incrusta las Times

La otra mitad del reporte de la revista: el texto nombraba las base-14 `Times-*`, que libharu
**no puede** incrustar (no trae sus programas), y `pdffonts` las daba `emb no`.

### Por qué Nimbus Roman y no Liberation

Se midieron los anchos de avance de las dos candidatas libres contra las tablas de
`src/text.cpp` (las AFM de Adobe con que `mg` mide, centra y ajusta el texto). **Nimbus Roman
coincide en todos los glifos**; Liberation Serif difiere en cinco, y justo en los de una figura
científica: ±, µ, ·, ÷ y ¯. Con Liberation, un rótulo con ± saldría descentrado en el PDF y bien
en el EPS. Nimbus solo viene como OTF (CFF) o Type 1, y libharu solo hace subset de TrueType:
por la vía Type 1 nativa incrustaría la fuente entera, ~130 KB por cara y casi incompresible.

### Cómo

`tools/fuentes_texto.py` toma los cuatro OTF de `fonts-urw-base35`, los recorta al repertorio
de CP1252 —todo lo que el PDF de `mg` puede pedir, porque el texto viaja en WinAnsi— y convierte
los contornos cúbicos a cuadráticos (cu2qu, tolerancia 1/1000 em). Emite
`include/font_nimbus_ttf.h`, ~31 KB por cara, determinista. `PDFDisplay::getFont` sustituye
cada `Times-*` por su Nimbus, cargada al primer uso con `HPDF_LoadTTFontFromMemory`; libharu
vuelve a recortar al guardar, así que a la figura llegan 3-6 KB por cara usada. Licencia:
AGPL-3 con excepción explícita para incrustar en PDF/PostScript, copiada en el header.

De paso se volvió **perezosa** la petición de fuente: `setFontFace` solo anota el nombre y
`textFont()` la resuelve al armar el primer trozo. Antes `HPDF_GetFont` corría al seleccionar, y
el prototipo lo destapó: `turning_points` llevaba un subset vacío de ~2 KB de una cara que
nunca dibujó. Con base-14 eso costaba unos bytes y nadie lo vio; `irradiancia` y
`turning_points` ahora pesan **menos** que antes.

### Verificación

- **Render:** los 33 PDF rasterizados a 150 dpi contra los del commit anterior: **0 píxeles**
  distintos con tolerancia de 25 % de gris; el peor píxel del corpus cambia 34/255. Es
  suavizado de borde (TrueType contra el Type 1 que poppler sustituía); no se movió un glifo.
- **Ningún `Times-*` sin incrustar** en el corpus; solo queda Courier en `line_patterns`.
- **Capa 3:** `fontparity.py` normalizaba por nombre y vio `?HPDFAB+NimbusRoman-Regular` —la
  compuerta haciendo su trabajo—; se le enseñaron las familias Nimbus y vuelve a `c3fail=0`.
- **Texto extraíble** (`pdftotext`) igual que antes, acentos incluidos.
- **Linux ↔ Windows:** 33/33 idénticos bajo wine.
- **La figura que lo pidió** (Fig. 3 de ceniza): tres fuentes, todas `emb yes`; 15 → 23 KB; `gs
  -dPDFSTOPONERROR` y `qpdf --check` limpios; 0 píxeles distintos.
- Corpus: 324 → 462 KB. Movió 29 goldens PDF (27 por la fuente, y los otros por la petición
  perezosa).

libharu nombra la negrita `NimbusRoman-Bold,Bold`: añade la subfamilia al nombre PostScript.
Es su convención para TrueType y los visores solo la miran cuando la fuente NO va incrustada;
se dejó así. Queda: el EPS (Type42, como LM Math) y Helvetica/Courier.

## 2026-10-19 (ter) — `-`, `'` y `` ` `` significan lo mismo en los tres backends

Lo destapó medir los anchos de Nimbus para el «bis»: `text.cpp` medía el byte 0x2D con el
ancho de un SIGNO MENOS y el 0x27 como comilla curva. Verificado en codificación (preguntado a
`gs`) y en render: el EPS partía de `ISOLatin1Encoding`, que en 45, 39 y 96 pone `/minus`,
`/quoteright` y `/quoteleft`; PDF (WinAnsi) y SVG (Unicode) dibujaban guion, apóstrofo recto y
acento grave. Y el `-` forzaba esa recodificación A PROPÓSITO —«Best - in Latin1», herencia de
V1—, para sacar un menos en los números. Efecto en lo publicado: «NOAA-20» (`skewt_golfo`) y
«por-primitiva» (`sines`) llevaban un signo menos dentro de la palabra en el EPS, y los
negativos de los ejes llevaban menos en EPS y guion en PDF/SVG. Ningún comportamiento era
correcto en todos los casos: guion y menos son caracteres distintos y `mg` no los distinguía.

**Arreglo** (paso 1 de 2): el texto sigue el sentido Unicode en los tres. `MGTextEncoding` fija
45/39/96 a `hyphen`/`quotesingle`/`grave`; `'` y `` ` `` fuerzan también la recodificación
—sin ella el EPS usa StandardEncoding, donde son comillas curvas—, y las ocho tablas de
`text.cpp` llevan los anchos de esos glifos (sacados de Nimbus, = AFM de Adobe).

**Movió:** los EPS que recodifican, solo por las tres líneas nuevas del prólogo (verificado: ni
un byte más), y `fig6-4` en los tres formatos: el rótulo `E^{-1/2}(MeV)^{-1/2}` se corre 1.29 pt
= 5.6 pt × (564 − 333)/1000, porque en PDF/SVG estaba mal centrado por medir un menos donde se
dibujaba un guion. Ahora EPS y PDF salen idénticos; el EPS pierde su menos en ese exponente.
`docs/img/fig6-4.svg` regenerado.

**Queda el paso 2** (`PENDIENTES.md`): un menos de verdad en lo que rotulan los generadores. El
usuario ya tiene el suyo: `$-5$` dibuja el menos de LM Math en los tres (verificado), aunque con
dígitos Computer Modern. De paso se vio que `EPSDisplay::setFontFace` pide nombres que el
prólogo no define (`ISOTimes-Italic-Bold`, `ISOHelvetica-Italic`, `ISOCourier`…) y otros que no
existen en PostScript (`Courier-bold`); ninguno lo usa el corpus, y Ghostscript los
sustituye sin dar error (solo un aviso, que `-q` calla). Anotado para cuando se incrusten las fuentes del EPS.


## 2026-11-24 — Signo menos de verdad en los números que rotula `mg`

El paso 2 del «ter». Opción elegida: **(b)**, el glifo `minus` de la propia fuente de texto, no
el de LM Math (dígitos Computer Modern junto a un menos de otra cara) ni la raya corta (otro
ancho —500 contra 564— y otra altura de trazo).

- **Ranura 28** = U+2212 `minus` en `kExtraTextGlyphs`, sin byte CP1252. Anchos de las AFM
  (Times 564/675/570/606, Helvetica 584), verificados contra Nimbus glifo por glifo.
- **Quién la emite:** `conMenos()` en `parserv3.cpp`, sobre el signo inicial de lo que
  FORMATEA `mg` —`numbers`, marcas de `axis`/`plot`, celdas numéricas de `table`, un número
  pasado a `text()` o a una entrada de `legend`—. El `-` de una cadena del usuario sigue
  siendo guion. Las tres últimas vías pasan además por `formatLabel`, así que también pierden
  el «-0».
- **EPS:** gratis — el prólogo genera `MGTextEncoding 28 /minus put` desde la tabla, y la
  Times residente trae el glifo. **SVG:** gratis, emite el codepoint.
- **PDF:** WinAnsi no tiene menos. Con las Times, un run que lleve una ranura sin byte CP1252
  va **entero** por la ruta UTF-8 de la misma Nimbus (`nimbusUTF8()`, Type0/Identity-H con su
  propio subset). Entero y no partido: el primer intento lo partía en trozos y la Capa 3 lo
  cazó en el acto (`skewt_golfo`: Tj 34/34/38). `tools/fuentes_texto.py` mete en el subset los
  cinco glifos que CP1252 no tiene. Con Helvetica/Courier, sin incrustar, el menos cae a la
  raya corta (556 dibujado contra 584 medido: 0.03 em de descuadre, aceptado hasta que se
  incrusten).
- **De paso, en PDF con Times:** `⁄`, `ı`, `Ł`, `ł` dejaban un ESPACIO (el límite «24 de 27» de
  §14.4); ahora salen. Y un U+2212 escrito por el usuario ya no se descarta con aviso.

**Movió:** los EPS que recodifican, solo por la línea nueva del prólogo (y el comentario
1..27→1..28; verificado: ni un byte más salvo en `skewt_golfo`); los PDF por el subset nuevo
de Nimbus —con los operadores de texto idénticos en los 33 salvo `skewt_golfo`, verificado
inflando—; y `skewt_golfo` en los tres formatos, único del corpus con rótulos negativos.
Rasterizado con `ver.sh`, los tres iguales. `pdftotext` devuelve `−40` (U+2212): la extracción
funciona pese al aviso de poppler `begincidrange`, que ya salía con LM Math y sigue sin
investigar.

## 2026-11-24 (bis) — Las doce caras de texto, con nombre correcto y recodificadas, en EPS y PDF

`EPSDisplay::setFontFace` armaba el nombre a mano y pedía caras que no existían:
`Times-Italic-Bold`, `Helvetica-Italic`, `Helvetica-Italic-Bold`, `Courier-Italic`,
`Courier-bold` (los de PostScript son `Times-BoldItalic`, `Helvetica-Oblique`,
`Helvetica-BoldOblique`, `Courier-Oblique`, `Courier-Bold`), y el prólogo solo recodificaba
cinco caras. Ghostscript no da error: sustituye la más parecida, **pero sin recodificar**, así
que todo lo que no es ASCII sale con StandardEncoding. Medido: `font "bold italic"` +
`text("Negrita itálica á")` → pasado por `gs` a PDF, «Negrita itÆlica Æ». Además EPS y PDF
olvidaban `FN_COURIER_ITALIC_BOLD` (alcanzable con `font "courier bold italic"`) y la sacaban
en Times-Roman, y `text.cpp` medía con ancho fijo solo la Courier redonda (las otras tres, con
la tabla de Times).

**Arreglo:** tabla única `kPSTextFaces` (`text_parser.cpp`, accesor `psFontName`) con las doce
caras de texto y su nombre base-14, que usan el `setFontFace` de EPS y el de PDF. El prólogo
del EPS genera desde ella las doce recodificaciones, con el prefijo **`/MG`** en vez de
`/ISO` (decisión de Alejandro: el prefijo venía de cuando la codificación era ISO Latin-1; lo
que la cara lleva hoy es `MGTextEncoding`). `fontparity.py` normaliza el prefijo nuevo.

**Verificado:** las doce caras con `á ñ — “x”` en EPS (vía `gs`, sin una sola sustitución) y
en PDF, texto extraído correcto y render de las doce a la vista. **Movió** los 17 EPS que
recodifican: solo el prólogo (siete líneas más) y `/ISO…`→`/MG…` en sus `findfont`; verificado
que, deshaciendo el renombre, no queda ni un byte distinto. SVG y PDF, intactos.

**Cobertura:** ningún ejemplo usaba esas caras, y por eso el bug vivió hasta hoy. Se añadió
un bloque al final de `examples/texto.mg` con las siete que estaban rotas, cada una con un
acento. Va con `font=` por-primitiva porque, escribiéndolo, apareció otro bug: el marcado `/b`
y `/e` sobre la cara AMBIENTE cae a Times, en los tres backends (en `PENDIENTES.md`).

## 2026-11-28 — La puerta de entrada, pensada para quien no conoce MG

**Decisión de Alejandro:** la prioridad es la usabilidad para el usuario NUEVO, y
`plan_verbose.md` (`--verbose`/`--debug`, una posible sentencia `print`) se aplaza. El
argumento: quien llega no sabe que existe un flag; lo que lo ayuda es lo que el compilador
dice **sin que lo pida**. Por la misma razón se conserva `render -> archivo`: con el default
nuevo es la única confirmación de qué formato salió y dónde.

**La CLI** (`86c290b`, `34c4884`, `89355ad`, `4936cf5`):
- Una extensión de salida desconocida (`out.sgv`) escribía en silencio un EPS con ese
  nombre, y `fig.SVG` también: se comparaban los últimos 4 caracteres. Ahora es error fatal
  ANTES de compilar; las mayúsculas valen (no hay ambigüedad ni en Linux ni en macOS) y un
  nombre sin extensión recibe la del default. El harness de `test/errors/` estrenó
  `% OUTPUT:` (opcional) para poder probar la línea de comandos.
- **El default pasa de EPS a PDF.** EPS lo era solo porque fue la única salida. Se descartó
  una variable de entorno para elegirlo: haría que el mismo `.mg` diera salidas distintas
  según la máquina, la misma clase de fallo que se cerró con `%%Title`. ⚠️ Es un cambio
  INCOMPATIBLE y tiene que ir en las notas del próximo release (anotado en `PENDIENTES.md`).
- Fuera el `Closing %s` de EPS y PDF: una corrida limpia ya no escribe nada en stderr, así
  que todo lo que sale ahí es un aviso.
- Un directorio de salida inexistente daba en PDF `Error de libharu 0x1017 (detalle
  0x0002)`, y **después** de dibujar la figura entera (libharu abre en `HPDF_SaveToFile`).
  Ahora `main` revisa el directorio antes de compilar, y `abortOutputOpen` da el mismo
  mensaje en los tres backends; en PDF, vía `HPDF_FILE_OPEN_ERROR`, cuyo detalle es el
  `errno` (verificado en `hpdf_streams.c`). La capa de permisos no tiene prueba automática:
  se verificó a mano con `chmod 555` y con el `.exe` bajo wine.

**Mensajes que orientan** (`7253f53`, `e9c4d03`):
- `#`, `//`, `/*` y `;` —los comentarios de Python, C y Lisp— nombran ya el `%`. Los tres
  primeros en el lexer (fuera de una cadena ninguno es válido en MG); `;` en el parser,
  porque es token válido y el mensaje explica también para qué sirve.
- **Aviso de `world_window` desproporcionada**, el tropiezo nº 1. El criterio salió de MEDIR
  el corpus: qué fracción del lienzo puede ocupar la ventana bajo el motor isométrico. El
  mínimo legítimo es `fig2-5` (33 %); el error típico en unidades de datos da 1.4 %. 📌 **Se
  empezó en 10 % y se subió a 20 %** porque el ejemplo con que la propia referencia cuenta
  este tropiezo (`world_window 0 1 0 6` en 12 × 8, «el eje x entero en 1.3 cm») ocupa el
  11 % y se quedaba sin aviso. Lección: **antes de fijar el umbral de un aviso, pásale el
  ejemplo que la documentación ya usa para ese error.** Contraprueba hecha: sin la llamada,
  `errfail=1`.

**Tablero:** `exit` estaba marcado como NO implementado desde el 2026-07-22, y entró ese mismo
día (`3df411f`). Cuatro meses de ítem falso.

Cadena al cerrar: `ok=99 … humofail=0 (err_ok=83)`, traductor `ok=14`.

## 2026-11-29 — Los errores de evaluación dicen dónde

`variable no definida: zz` salía sin línea ni archivo. Los de sintaxis tienen al lexer
delante; éstos ocurren al ejecutar, cuando ya no existe, así que la posición viaja en el AST.

- **Por sentencia, no por expresión.** `Stmt::pos` la llena un envoltorio de `parseStatement`
  y `Stmt::run` anota cuál está en curso: `evalError` la lee y ninguna de sus llamadas al
  ejecutar cambió. ⚠️ **Ejecutar siempre por `run()`/`replay()`**, no por `exec()`: una
  llamada directa deja la posición de quien llamó, y eso no falla, MIENTE. La excepción es
  la retícula que `plot` sintetiza, que no tiene posición y toma la de su eje.
- **`plot` evalúa por sus hijos** (`base=`, los valores de `rule`, los args de la retícula)
  antes o fuera de su `exec`: ahí la posición en curso se cambia a mano.
- 🐞 **El nombre del incluido no duraba:** `yyarchivo` apuntaba a la cadena de `parseFile`.
  Bastaba mientras solo se leía al parsear; guardado en el AST habría quedado colgando.
- **Dos posiciones cuando hacen falta dos:** `execStructBody` y `PathAlias` apilan un marco.
  El `path` es diferido, así que el error es de su declaración y el uso es el marco. Los
  marcos iguales y seguidos se resumen (una recursión sin paro apilaba 32).
- El argumento desconocido de `fit` llamaba a `evalError` AL PARSEAR, sin sentencia en
  curso; es ahora un error de sintaxis.
- 📌 `docfail` falló al cambiar el mensaje: `tools/docblocks.py` reconoce los bloques
  fragmento por el prefijo «Error de evaluación: ». **El texto de ese mensaje tiene un
  lector que no es humano.**

Cadena al cerrar: `ok=99 … humofail=0 (err_ok=92)`, traductor `ok=14`. Ningún golden se movió.

## 2026-12-08 — La figura de ceniza, publicada, entra al corpus

El artículo salió: Jiménez-Escudero et al., *J. Appl. Volcanol.* 15:21 (2026),
doi:10.1186/s13617-026-00176-5. Con eso cae la confidencialidad de la Fig. 3 y su fuente
entra como `examples/ceniza_volcanica.mg` + `examples/ceniza_datos.mg` (la salida de
`hist2mg.py`, byte-idéntica a la de agosto). Se partió de la copia ENTREGADA (la de Dropbox,
2026-10-19), no de `local/figure_02.mg`, que tenía las desigualdades al revés. El dibujo sale
byte-idéntico al de la entrega; solo cambió el encabezado.

- 📌 **No entró por cobertura, pero resultó tenerla:** es el único `rule` con
  `label_at="legend"`. Se supuso cubierto por `skewt_golfo` + `franck_condon` y no lo estaba
  (uno rotula al eje, el otro no rotula). Y con ella `skewt_golfo` deja de ser «el único
  usuario de `table`»: se corrigió esa afirmación en su encabezado y en `test/run.sh`.
- ⚠️ **La figura impresa no es byte a byte la de `mg`.** La pág. 9 del PDF lleva
  TimesNewRomanPSMT y ninguna LM Math, las letras de panel arriba y otras líneas de umbral:
  la retocó la edición de la revista sobre el PDF entregado. Que es la nuestra y no el
  matplotlib previo se ve en tres huellas: «Frequency» (el original decía «Frecuency»), las
  desigualdades corregidas y la leyenda sin marco con la muestra a la DERECHA, que es un
  rasgo de MG. Va anotado en el encabezado porque es lo primero que preguntaría un revisor
  de JOSS que compare.
- El artículo es CC BY-NC-ND; el fuente es del autor de la figura y va bajo la licencia del
  repo. Los conteos son datos agregados que ya publica la figura; los 159 `.xlsx` no entran.

Cadena al cerrar: `ok=102 … humofail=0 (err_ok=92)`, traductor `ok=14`. Ningún golden previo
se movió.

## 2026-12-08 (bis) — Ensayo de revisor: lo que se rompe en un clon limpio

Clon nuevo, README al pie de la letra, primero SIN `flex`, `pandoc` ni `gs`, como haría un
revisor de JOSS o un usuario nuevo. `make`, el *Quick start* y `mg -h`/`-v` salieron bien.
Se rompían cinco cosas, ninguna visible desde el árbol de trabajo de siempre:

1. **`test/run.sh check` daba `ok=0 fail=102`**, porque los goldens no van en git; y era
   justo lo que decía `CONTRIBUTING.md`, que además seguía en «cinco compuertas, `ok=66`».
   Ahora `check` sin goldens se detiene (exit 2) y manda a `capture`; CONTRIBUTING y los
   dos README dicen que la primera corrida es `capture`.
2. **`make install` sin `pandoc` fallaba** (Error 127) aunque `make` trata el man como
   opcional. Ahora instala todo lo demás y avisa.
3. **`make install PREFIX=~/.local` instalaba un binario que buscaba `lib/` en
   `/usr/local`**: la ruta se hornea con `-DMG_LIBDIR` y `install` no recompilaba. Aquí no
   se veía porque hay una instalación vieja en `/usr/local`, que enmascaraba el fallo.
   Ahora un sello (`obj/libdir.stamp`) guarda la ruta y el binario depende de él; solo se
   reescribe si cambia, así que dos `make` seguidos no relinkan (medido con el mtime).
   📌 El sello tiene que DEFINIRSE antes de la regla de `bin/mg`: make expande los
   prerequisitos al leer la regla, y en el primer intento la variable llegaba vacía.
4. **`make clean` borraba `src/lexv3.cpp`, que está en git**: árbol sucio, y sin `flex` ya
   no había forma de recompilar. Ya no lo borra, y sin `flex` la regla del lexer usa el
   generado con un aviso en vez de abortar (un clon puede dejar `lexer.l` con hora más nueva).
5. Los README decían «24 figuras, 90 ms»: hoy son 34 y unos 0.15 s (SVG 0.13, EPS 0.12,
   PDF 0.21 s, medido).

📌 **Por qué ninguna compuerta lo veía:** todas corren en un árbol que ya tiene goldens,
`flex`, `pandoc` y una instalación previa. El CI nuevo cubre ahora el clon limpio con
`capture`, pero no `make install`; eso solo lo vio el ensayo.

Cadena al cerrar: `ok=102 … humofail=0 (err_ok=92)`, traductor `ok=14`, `.exe` cruzado
compila. Ningún golden se movió.

## 2026-12-08 (ter) — Dos mensajes que no orientaban, y el archivo principal con nombre

Siguiendo la línea de noviembre (un usuario nuevo no recibe silencio ni un mensaje que no
diga cómo arreglarlo), dos de `PENDIENTES.md`:

1. **`&trayecto` fuera de su sitio.** `dot(2, &p)` —lo natural es poner el radio primero—,
   `polyline { 0 0  &p }` y `polyline(color="red", &p)` daban «se esperaba una expresión
   (número, variable, '(' o '['), pero se encontró '&'», que no dice que basta con mover el
   trayecto. Ahora `parseAtom` tiene un caso para `&` con la regla de la referencia: va
   como PRIMER argumento, con el resto nombrado detrás. Y `q = &p`, donde esa pista no
   encaja (no hay argumentos), dice que un trayecto se nombra con `path`.
2. **`[10,20,30][1]`** caía como sentencia nueva con «se esperaba un comando, asignación,
   struct o '{'», sin nombrar las listas. Ahora, si tras el `]` de un literal viene un `[`
   PEGADO, el error lo dice y da la forma con variable. 📌 Solo el pegado: separados por un
   espacio son dos términos —dos puntos `[x,y]` seguidos en un bloque de coordenadas— y
   eso lo fija un `EXPECT_NO_WARN` (`lista_seguida_legitima.mg`).

Y uno más: **el archivo principal se nombra en los mensajes** (`fig.mg:4:8`), como ya hacía
un include. Era la forma que pide un editor para saltar a la línea, y ahora los dos casos se
leen igual. El nombre entra por `buildFromSource(src, archivo)` y no tocando el global del
lexer desde `main`. `EXPECT_AT` se exige ahora como `caso.mg:l:c:`, así que la compuerta
`errfail` vigila también esto: con el binario anterior, 25 fixtures fallaban.

Las cuatro pruebas nuevas fallan con el binario anterior y pasan con el nuevo (verificado con
`git stash` del parser). §14 de la referencia, en los dos idiomas, describía el formato
viejo; se actualizó y se re-selló la inglesa. Cadena al cerrar: `ok=102 … humofail=0
(err_ok=97)`, traductor `ok=14`. Ningún golden se movió: los mensajes van a stderr.

## 2026-12-15 — Mosaicos de Penrose: la recursión ya alcanzaba

Alejandro preguntó si, con la recursión que ya hay, MG puede generar mosaicos como los de la
biblioteca TikZ `loopspace/tilings`, los del libro de D'Andrea (*A Guide to Penrose Tilings*,
Springer 2023) o el *hat* de Smith, Myers, Kaplan y Goodman-Strauss (arXiv 2303.10798).

**Los del libro, sí, sin tocar el motor.** `examples/mosaico_penrose.mg` es la descomposición
de Robinson del cap. 3: una struct `Robinson(c, ax, ay, bx, by, cx, cy, n)` que se llama a sí
misma con los puntos de corte en razón áurea, 2 o 3 veces según el triángulo. Seis niveles
desde una rueda de diez dan 1165 rombos en ~35 ms. Lo que no se ve venir es que **no hace
falta ninguna transformación**: los vértices viajan como parámetros y la reflexión es solo el
orden en que se pasan.

📌 **Primera versión descartada por peso:** dibujar cada triángulo por separado, rellenándolo y
trazando dos de sus tres lados (para que no se vea la diagonal del rombo), da un SVG de 549 KB.
Ahora cada rombo lo dibuja **una** de sus dos mitades —la antihoraria, porque las gemelas son
especulares— con cuarto vértice `B + C − A`: 160 KB, la misma figura, y de paso un
verificador (rombos = triángulos / 2, medido 1165/2330). El precio es un borde dentado, que es
el borde honesto de un parche de rombos enteros.

**El *hat*, no.** Su sustitución (metatiles H, T, P, F) no es una semejanza fija por hijo: los
supertiles cambian de forma de nivel en nivel hasta converger, y el nivel n+1 se construye con
los puntos clave del n. Haría falta guardar resultados intermedios —una struct que devuelva
valores, o listas mutables—. Dos caminos, sin decidir: un generador en `tools/` (como
`geo2mg.py`) o ampliar el lenguaje. La biblioteca TikZ tampoco lo resuelve por sustitución: lo
arma pegando aristas a mano.

Cadena al cerrar: `ok=105 … humofail=0 (err_ok=97)`, traductor `ok=14`. Ningún golden previo
se movió.

## 2026-12-22 — `smooth(&nodos)` también como expresión de trayecto

`smooth(&nodos)` dibujaba, pero `path s = smooth(&nodos)` fallaba: como expresión, `smooth`
solo aceptaba un bloque literal. Ahora toma cualquier expresión de trayecto entre paréntesis
(`PathSmooth::arg`), así que se anida con el resto del álgebra. Verificado: dibujar
`smooth(&n)`, guardarlo y pasarlo por `bezier`, y escribir los nodos en el bloque dan el mismo
SVG byte a byte.

📌 **La referencia se había pasado de corrección.** El 2026-07-29 se quitó de ella la
forma-expresión, que no compilaba, y el texto nuevo negaba `smooth(&nodos)` en general, cuando
la forma que dibuja sí funcionaba. `docfail` no podía verlo: compila los ejemplos, no lo que la
prosa dice que NO se puede. Ahora hay un ejemplo con las dos formas, en los dos idiomas, y
la explicación de qué devuelve `smooth` (3(*n*−1)+1 puntos de control). `sine` sigue
aceptando solo su bloque. Fixture nuevo: `test/errors/smooth_de_path.mg`.

**Addendum, el mismo día: el trayecto circular ya no tumba el compilador.** Lo encontró la
revisión del cambio: `path n = smooth(&n)` agotaba la pila (exit 139, sin mensaje), porque `path`
guarda la expresión y `&n` se resuelve a la declaración nueva. `reverse` y las demás ya caían
igual, también dando la vuelta por otro path. Ahora es un error con línea y consejo. La guarda
(`PathAlias::evalPath`) compara la declaración **y el ámbito**: una struct recursiva que pasa
`path q = reverse(&p)` a sí misma reentra en `q` legítimamente, y compararla solo por nombre
la habría roto. Que funcionara tomando el valor anterior de `n` se descartó por ahora: exige
evaluar al declarar, y el error se puede volver válido más adelante. Fixtures:
`path_circular`, `path_circular_indirecto`, `path_circular_legitimo`.

## 2026-12-22 (bis) — `polygon` y `polyline` avisan cuando les llega una curva generada

`polygon(&p)` con un `p` de `sine` o `smooth` une con rectas los puntos de control y sale una
cometa; `polyline(&p)`, una quebrada. La idea del aviso se había aparcado el 2026-08-01 por sus falsos positivos: contar 3k+1
puntos acusa a cualquier cuadrilátero. **La salida fue no contar, sino preguntar de dónde
viene el trayecto:** `PathExpr::isBezier` es verdadero en `sine` y `smooth` y se propaga por
referencias, parámetros de struct, `reverse`/`flip`/`transpose`, `concat` y `+=`; `sample` lo
corta, porque devuelve puntos sobre la curva.

No es fatal y no cambia el dibujo. Sale una vez por sentencia, aunque esté en un lazo. Queda
fuera a propósito una Bézier con los controles escritos a mano en un literal, que no se
distingue de unos vértices. Costo aceptado: quien dibuje adrede el polígono de control de una
curva verá el aviso. Fixtures: `polygon_curva_generada`, `polyline_curva_generada` y
`polygon_path_legitimo`.

## 2026-12-22 (ter) — `/b` e `/i` sobre la cara que puso `font`

Con `font "sanserif"`, `text("sans {/bnegrita}")` sacaba «negrita» en Times-Bold, en los tres
backends. El marcado se resuelve al compilar, cuando la ambiente aún no se conoce, y caía a la
serif. Ahora el trozo guarda el estilo **relativo**: `FN_NOFACE` pasó de -1 a -4, que deja
libres los dos bits bajos, de modo que `FN_NOFACE|FN_BOLD` es «la ambiente, en negrita». Con -1
el bit se perdía, porque -1 ya los tiene todos prendidos. `resolve_face` la vuelve concreta en
`Text::draw`; los backends no cambiaron.

📌 **La medición tenía el mismo defecto y nadie lo había visto.** `TextLine::width()` no conocía
la ambiente y medía como Times: con `font "courier"`, un texto de 14 letras con marcado y
alineado a la derecha se pasaba 33 pt de su sitio. Arreglar solo la cara habría dejado la
negrita en Helvetica y centrada con anchos de Times. Ahora `width`, `childWidth` e `itemWidth`
reciben la ambiente y usan la misma `resolve_face`: quien mide y quien dibuja comparten regla.

Ningún golden se movió con el cambio del motor, porque las figuras del corpus que usan `font`
piden romana. Por eso la red es un bloque nuevo de `texto.mg`, con sans, mono y cursiva alineadas a la
derecha.

**Y la Times negrita itálica se medía como redonda**, con cualquier forma de pedirla: su tabla
de anchos estaba en `text.cpp`, pero el `switch` de `text_width` no la usaba y caía al `default`.
La de Helvetica negrita oblicua tampoco se usaba, aunque ahí no se notaba porque sus anchos son
los de la negrita. Conectadas las dos, tras comprobar las ocho tablas contra las AFM de Adobe
(216 caracteres por cara, todos iguales).

## 2026-12-22 (quater) — `a-1` pegado es una resta: el espacio separa de verdad

`{ a-1 b-1 }` eran cuatro valores, y con dos coordenadas así la cuenta salía par: dibujaba otra
línea sin avisar. Por eso toda expresión llevaba paréntesis.

**De dónde venía.** La regla del espacio es de V0, y ahí no había conflicto: sin expresiones, un `-`
solo podía ser signo (en V1 el lexer lo metía en el número). Al llegar las expresiones, la §4 razonó
con `{ -0.2 -0.5 }` —que sí son dos valores— y concluyó que un `-` inicia **siempre** otra
coordenada. El ejemplo lleva espacio; `a-1` no, y ese caso no se consideró. El 2026-07-24 la
adyacencia resolvió la llamada (`f(x)` frente a `f (x)`) y se dejó fuera el `+`/`-` por «inherente
al modelo de "el espacio separa"». Era al revés: si el espacio separa, `a-1` no está separado.

**La regla.** Pegado por los dos lados, opera. `-` pegado solo a lo que sigue, signo. Con espacio
detrás (`a - 1`, `a- 1`), error: antes eran dos valores en silencio, y MATLAB, que tiene la misma
regla en sus matrices, ahí adivina «resta». Preferimos preguntar. `+` no es signo, así que `a +1`
también es error.

**Cómo.** `Tok::glued` lo calcula `tokenize`, y `parseSpaced` sustituye a `parseTerm` en **todos** los
sitios cuyos valores van separados por espacio: bloques, `path`, `world_window`, `translate`,
sentencias de estado. Entre paréntesis manda `parseExpression`, sin cambio.

Es un cambio incompatible, hecho antes de congelar la gramática porque después no se podría: un
archivo que ya compilaba cambia de significado. En `examples/` y `lib/` no había ningún caso.
Doce ejemplos, `lib/sun.mg` y `lib/pseudo3d.mg` perdieron
los paréntesis que ya sobraban, con las 108 salidas idénticas; se conservan en las fórmulas de más
de dos operadores, que pegadas se leen peor. Fixtures: `menos_con_espacios`, `mas_separado`,
`menos_en_sentencia` y `resta_pegada_legitima`, que comprueba los valores y no solo que compile.

De paso, la §9 de la referencia enseñaba `polyline(transform=…)`, que no existe. `docfail` no lo
veía porque iba en línea y no en un bloque.

## 2026-12-22 (quinquies) — `color = "red"` avisa, solo si nadie lee la variable

Los atributos llevan `=` y las sentencias de estado no, así que `color = "red"` es el desliz
natural: creaba una variable y la figura salía en negro, en silencio. Se pensó como error y
Alejandro propuso el aviso, porque el nombre es legítimo: `color = "red"` seguido de
`polyline(color=color)` funciona y es razonable.

La condición que separa los dos casos es **que alguien la lea**. El parser anota los nombres usados
como valor y las asignaciones a nombres de sentencia, configuración o transformación, y los cruza al
final, con los `include` ya leídos: la lectura puede venir después o en otro archivo. Se escapa
quien asigna esperando fijar el estado y además lee ese nombre en otro sitio; se prefiere a las
falsas alarmas. Fixtures: `estado_asignado` y `estado_asignado_legitimo`.

## 2026-12-22 (sexies) — Un valor fuera de su lista es error, y `color c` con una cadena

`yscale="lgo"` sacaba un eje lineal; `align="centre"`, texto a la izquierda. Cada sitio comparaba
por su cuenta y lo desconocido caía al default. Ahora pasan por `valorDeLista`, que aborta y dice
cuáles valen: `align`, `valign`, `dash`, `hatch`, `ticks`, `scale`, `xscale`, `yscale`,
`tick_label_align`, `tick_label_valign` y el `align` de `table`. Los que ya eran error (`label_at`,
`marker_orient`, `dir`, `type`, `at`) no se tocaron. Se retira el alias `"dash-dot"`, que no estaba
documentado ni en uso.

Color y fuente desconocidos **siguen siendo aviso**, que es lo que promete la §14 de la referencia.
Se añade ahí el `#` que no lleva seis dígitos: `strtol` leía `#f00` como 0x000f00, casi negro.

📌 **Lo que apareció al probarlo.** `StateStmt` convertía a número todo valor que no fuera un
literal, así que `c = "red"` y luego `color c` dibujaba en negro. Con el error nuevo, `align a`
habría abortado acusando a un valor correcto. `gradient` ya se había topado con esto y lo resolvió
solo para él. Ahora todas reciben el valor completo.

⚠️ **Y ya estaba publicado.** Los tres mapas de `lib/` hacen `color grid_color` con `"gray"` por
default, y la retícula salía negra en `elevacion_solar` y `gravitacion_orbita`. Al corregirlo, ese
gris casi no se distingue del océano y la retícula desaparecía. Como las figuras se aprobaron
viéndola negra, el default pasa a `"black"`, también en `tools/geo2mg.py`: la salida no se mueve, y
`grid_color=` funciona por primera vez.

## 2026-12-22 (septies) — Cada primitiva con su lista de argumentos

La lista de nombres válidos era común a todas, así que un argumento de otra primitiva pasaba mudo:
`dot(r=2)` dibujaba con radio 1 y `circle(1, from=0, to=90)`, el círculo entero. Ahora hay una tabla
por primitiva (`primArgs`), y el error distingue un nombre que no existe de uno que es de otra, donde
casi siempre se sabe qué se quería: «el radio, en puntos, va en `size=`».

Entraron las otras formas de perder un argumento: posicionales de más (`grid(1, 1)` no dibujaba
retícula, `rectangle(2, 1)`), un valor dado con nombre y sin él, un nombre repetido, y `compound`,
que no validaba ninguno.

📌 **El hallazgo fue de la documentación.** `bezier`, `smooth`, `sine` y `polygon` aceptaban
`marker_end="arrow"` y no dibujaban la flecha, mientras la referencia prometía que «cualquier
primitiva de trayecto» la lleva. La implementación siempre fue solo de `polyline` y los arcos. No se
construyó —ninguna figura lo pide—: el error da la salida, una polilínea sobre `sample`, y la
referencia ya dice la verdad. Fixtures: nueve `arg_*` que deben fallar y
`arg_por_primitiva_legitimo`, con cada primitiva y todos los suyos.

## 2026-12-22 (octies) — Un texto ya no vale 0

`Value` guarda número, texto y lista en campos separados, y todo el compilador leía `.num` sin mirar
el tipo: un texto o una lista valían 0. `circle("3")` tenía radio 0 y, lo peor, `"red" == "blue"` era
**verdadero**, porque comparaba 0 con 0. Ahora se lee con `Value::numero()`, que aborta diciendo qué
llegó. `==` y `!=` comparan textos; mezclar tipos es error. También abortan las cuentas sin resultado
(`1/0`, `mod(a, 0)`, `(-8)^(1/3)`), que dejaban `nan` en la salida con código 0.

**Cómo se midió antes de prohibir.** Una copia temporal del compilador anotaba cada lectura de `.num`
sobre algo que no fuera número: cero en el corpus, los fixtures, V1 traducido y los bloques de la
documentación. Como un cero es sospechoso, se comprobó con un caso malo que el instrumento sí detecta.

📌 **La medición cubría las conversiones y no los `nan`**, y ahí sí había un uso: `turning_points`
evaluaba `((xq-xm)/wr)^qr` también a la izquierda del mínimo, donde la base es negativa, y pisaba el
resultado en la línea siguiente. El `nan` nunca llegaba al dibujo. Se corrigió el ejemplo con `abs`,
sin mover su salida, y no se relajó la regla: es la misma que ya tenía `sqrt`.

La comparación de textos la guarda `test/errors/tipo_legitimo.mg`: si vuelve a ser siempre verdadera,
la rama equivocada pide un índice que no existe y deja de compilar.

## 2026-12-22 (nonies) — Un punto vale en cualquier bloque de coordenadas

`polyline { (1,1) (2,2) }` dibujaba la línea y `path p = { (1,1) (2,2) }` daba un punto en el origen.
Había seis lecturas distintas de un bloque de coordenadas y solo dos (`PrimStmt` y `text`) admitían
puntos. Ahora hay una, `puntosDe`, y la usan todos. Importa por los puntos calculados: `point_at` y
`xyz` no se podían guardar en un `path`. `bezier` sigue aparte, porque cuenta sus controles al leer.

La paridad se comprobaba al leer, con línea y columna, y un punto en una variable no se distingue de un
número hasta evaluar. Para no perder esa precisión, cada expresión dice si podría ser un punto
(`puedeSerPunto`): si ninguna puede, se sigue comprobando al leer. De paso, `polyline { 1 1 2 }` señala
ahora el sitio exacto, cosa que antes no hacía.

`grid` y `axis` sin sus dos puntos no dibujaban nada, en silencio; ahora son error, como los puntos de
más en `sine` y `fit`.

## 2026-12-22 (decies) — `path +=`: decide el tipo de pieza, no el número de puntos

`+= { 3 4 }` añadía el punto (3, 4), pero en `+= { 3 4  5 6 }` el 3 4 se descartaba y quedaba un
desplazamiento de (2, 2): escribir un segundo punto cambiaba el significado del primero. La regla nació
de parchear `concat_paths` para que un punto suelto no se perdiera. Ahora un bloque `{ … }` se añade tal
cual y una curva (`sine`, `smooth`, `&otra`) se suelda, que es para lo que sirve soldar. `concat` no
cambia: soldar es su definición.

⚠️ **Es un cambio que no da error** en un `.mg` escrito con la regla anterior; por eso se hizo antes de
congelar y va marcado en las notas del release. En el árbol solo lo usaban así `turning_points` y su
variante de `docs/img`, que quedaron más simples: acumulan `{ xv Vv }` y ya no llevan la resta con el
valor previo ni el `translate` final. Lo guarda `test/errors/path_acumula_bloque.mg`, que mide el ancho
de los trayectos y falla si vuelve la regla anterior.

## 2026-12-22 (undecies) — `path =` se evalúa donde se escribe, y con ámbito de variable

`path p = { 0 0  a 1 }` guardaba la expresión y la evaluaba al dibujar: con `a = 5` en medio, usaba el 5.
Las variables y `path +=` evaluaban en el acto; solo `path =` esperaba, y de ahí salían la regla de «la
semilla tiene que ser un literal» y el círculo de `path n = smooth(&n)`. Se midió antes con una copia
que evaluaba en el acto: 538 `.mg` y ningún dibujo distinto; un caso hecho a propósito sí cambiaba.

⚠️ **La medición no bastaba.** Los trayectos vivían en un registro global, `g_paths`, y la espera
disimulaba el defecto: en una struct recursiva cada nivel volvía a evaluar su `path q` en su ámbito.
Evaluando en el acto, el nivel de abajo se lo cambiaba al de arriba, sin error; ninguna figura lo hacía.
Y una struct que declaraba `path w` ya pisaba el `w` del documento, la misma fuga que se cerró para las
variables el 2026-08-03. Ahora los trayectos viven en `Scope`, y los parámetros `&p` también, ya evaluados.

La diferencia con una variable es deliberada: un `path` creado dentro de un `for` o un `if` se ve fuera
(`Scope::setPath` sube hasta la struct o el documento), porque `path p += …` puede sembrar en el lazo.
Lo que se perdió es que un `path` del documento use los parámetros de la struct que lo dibuja; da
«variable no definida». Lo guardan `path_ambito_legitimo` y `path_ambito_param`.

## 2026-12-22 (duodecies) — Los últimos silencios antes de congelar

El criterio fue qué se puede decidir después: un error se convierte en función sin romper archivos, y al
revés no. Pasan a error los ajustes de marcador sin su marcador (`marker_size=` sin `marker=`, o
`marker_start_orient=` sin marcador en ese extremo), `color "none"`, que avisaba y dibujaba el trazo, y
los nombres de `font`, que se reconocían por subcadenas y dejaban pasar `"sanserif bolt"` sin negrita.
`"Times-Roman"` y `"helvetica"` siguen valiendo. `dash=[10, 2]` ya era error y se queda así.

📌 En `polyline`, `marker=` a secas estampa todos los vértices de una vez y no mira los ajustes por
extremo; en los arcos sí los mira. Por eso `marker_start_orient=` con solo `marker=` es error en la
primera y válido en los segundos.

## 2026-12-22 (terdecies) — Aviso de figura vacía, y `--verbose` en espera

Definir una `struct` o un `path` y olvidar dibujarlos daba una figura en blanco sin una palabra. Era a
propósito: el aviso de lienzo en blanco callaba cuando no había tinta, porque `curvas3.mg` y las
bibliotecas compilan así. Pero una biblioteca no fija su lienzo y una figura sí, de modo que
`display_size` las distingue: cero avisos en el corpus, `lib/` y `docs/img`, en los tres formatos. El
aviso nombra lo definido sin usar y cómo se dibuja; solo mira el archivo principal, no los `include`.

Salió de discutir si `--verbose` ayudaría a quien empieza. Casi no: hay que saber que existe,
sospechar que algo va mal e interpretar lo que imprime. Lo que necesita debe salir solo.

## 2026-12-22 (quaterdecies) — Dos silencios de `plot`

Un dato ≤ 0 en escala logarítmica dejaba `nan` en la salida: se validaba el rango del eje, no los
datos. Ahora es error y señala la sentencia del contenido que lo trae, no el `plot` entero. Y un segundo
`xaxis`, `yaxis` o `legend` en el mismo `plot` reemplazaba al primero; ahora pide juntar los argumentos.

El mismo día `PENDIENTES.md` se redujo a lo que falta. Lo cerrado se cuenta aquí y se borra de allá.

## 2026-12-22 (quindecies) — Un `for` dentro de las coordenadas

Salió al escribir los ejercicios del taller: lo más natural al dibujar una curva calculada es meter el
lazo en las coordenadas, y el mensaje solo decía que esperaba una expresión. Ahora da la receta, para
`for` y para `if`: armar antes el trayecto con `+=` y dibujarlo después.

De los mismos ejercicios: `dot(5, color="red")` sale hueco. Es a propósito (`color` es la línea, `fill` el
relleno) y se queda así, pero la referencia no lo decía; ahora sí.

## 2026-12-23 — `\omega` se dibujaba como «!», y `$°$` como γ

Salió revisando el skill del agente: `$µ$` dibujaba θ, sin aviso y en los tres formatos. El texto viaja
como un byte más una cara, y en la cara matemática el byte Latin-1 de `°`, `µ`, `±`, `·` o `²` es el de una
letra griega. Ahora `addTecladoMath` los traduce antes: a su símbolo, a superíndice (`¹²³`) o a la itálica
de texto.

Al mirar la lámina de símbolos apareció el mismo choque en algo peor. **`\omega` salía como «!» desde el
2026-07-20**: su byte era el 33, y al entrar los signos ASCII en la tabla ganó el de admiración. Además
**ω nunca estuvo en el subset de la fuente**. Estaba publicado en `docs/img/symbols.svg`, con las diez
compuertas en verde: los tres formatos se equivocaban igual, y el golden lo había bendecido. ω pasa al byte
171, y `tools/fuente_math.py` agrega glifos a los dos headers sin rehacerlos y comprueba que todo nombre
tenga el suyo. **La lección es que una lámina de referencia hay que leerla, no solo tenerla.**

De paso entran `\degree`, otro nombre de `\textdegree`, y `\circ`, el anillo de verdad (U+2218), con lo que
`$f \circ g$` y `$25^\circ$` salen bien sin ninguna regla especial. El aviso de un símbolo desconocido pasa a
español, cita el texto y da la salida para `\text{}`: el anterior lo recibió un modelo tres veces seguidas
sin poder corregirse.

El generador del Modelfile cortaba la referencia por el número de sección, y desde que se renumeró llevaba
«Errores comunes» en vez de la «Referencia rápida». Ahora busca el título y aborta si no está.

## 2026-12-23 (bis) — `/n` baja lo que pida una fracción

`/n` bajaba siempre 1.2 veces la letra. Una fracción sube 1.24 y baja 0.64, así que se encimaba con el
renglón vecino; el ejemplo de la regla 2 del skill lo hacía, y ninguna figura del corpus juntaba las dos
cosas. Ahora la distancia es el máximo entre el interlineado y las alturas medidas de los dos renglones
más 0.1, y el centrado vertical usa la suma real. **Solo cuenta si hay una fracción**: un superíndice
también roza el límite, y medirlo movería bloques ya publicados. Tampoco cuenta junto a un renglón vacío,
para no mover a quien ya lo separaba con `/n/n`.

## 2026-12-23 (ter) — ¿Había otro como `\omega`? `$50%$`

Barrido de los 112 nombres (en `$…$`, sueltos y en subíndice), las letras, los signos ASCII y todo Latin-1,
comparando el carácter que sale en el SVG, el contorno que nombra cada byte en el EPS y los anchos con que
se mide. Los 112 nombres están bien. Fallaban los signos ASCII 34 a 39, por el mismo choque de bytes:
dentro de una fórmula `%` salía ϱ, `#` ϑ, `&` ς, `\$` ϖ y `\'` φ. Van ahora en redonda de texto.

El barrido se queda como compuerta (`simfail`, `tools/simbolos.py`), porque la causa de fondo es que
ninguna prueba sabía qué símbolo debía salir. Contra el árbol de ayer da 110 fallos.

## 2026-12-23 (quáter) — `prisma` elige sus caras

`prisma` dibujaba siempre techo, costado derecho y frente. Con `azimuth=35`, el primer ejemplo de
`view3d` en la referencia, eso son dos caras traseras y una caja abierta. La biblioteca lo advertía como
«modelado» que no podía adivinar sin z-buffer, y era falso: en un cuerpo convexo las caras visibles no se
tapan entre sí, y cuáles son lo dice el signo del giro de sus aristas ya proyectadas con `xyz()`. Entre
dos piezas sí sigue mandando el orden de escritura. `examples/camaras.mg` lo vigila.

En la misma revisión: el PDF cambiaba `Ł`, `ł` e `ı` por un espacio en Helvetica y Courier, que no van
incrustadas, sin decirlo. Ahora avisa. El arreglo de fondo es incrustarlas (`PENDIENTES.md`).

## 2026-12-23 (quinquies) — El SVG lleva fuente matemática de respaldo

`20°` se veía encimado en `camaras.svg` con `rsvg-convert`, y parecía un defecto de `\degree`. No lo es: con LM
Math el hueco del 0 al ° es mayor que el del 7. El visor ignora el `@font-face` y ponía una sans de dígitos
más anchos. El respaldo es ahora LM Math del sistema y luego Times, cuyos dígitos miden 500 como los
nuestros. Los navegadores no cambian en un píxel. Sigue valiendo juzgar un SVG con un navegador: el respaldo
hace legible la figura, no fiel.

## 2026-12-29 — El índice sin llaves toma un átomo, como TeX

La rama de `_`/`^` sin llaves tenía su propio escáner, copia pobre del principal, y tomaba todo hasta el
siguiente delimitador: `$x^2+1$` subía «2+1», `$x^2, y$` subía la coma y `$x^ 2$` no subía nada. La
referencia decía «UN carácter o UN símbolo», y era falso. Ahora solo se calcula dónde acaba el átomo
(`finDeAtomo`) y lo lee el bucle principal, así que la forma corta y la de llaves dan los mismos bytes.

Alejandro eligió la regla de TeX sobre la de «un número con signo o una palabra», que rompía menos pero era
más larga de explicar. A cambio `$x^10$` sube solo el 1, y eso se avisa. `$x^2y$` no avisa, porque es
una potencia por otra variable; `$a_nx$` sí, y un espacio lo calla. El traductor de V1 pone las llaves.

De paso se vio que las llaves no arreglan `\frac`, `\hat` ni `\vec` en un índice, aunque el aviso anterior las
recomendaba. Ahora el aviso dice lo que pasa, con llaves o sin ellas. Lo que falta está en `PENDIENTES.md`.

## 2026-12-29 (bis) — Índices anidados, y fracciones dentro de un índice

`TextState::script` guardaba un signo, así que en `x_{n^2}` bajar y subir se cancelaban y el 2 caía a la línea
base; `\frac`, `\hat` y `\vec` ni lo miraban. Ahora `script` es la profundidad y `rise` la elevación acumulada,
en em. `Fraction` y `Accent` heredan de `InlineItem`, que lleva la entradilla, la escala y la elevación; se
dibujan bajando el tamaño del dispositivo, y así escalan solos la raya y lo anidado.

Con el corrimiento fijo, una fracción en subíndice taparía su base. Al cerrar un índice que lleva algo más alto
que el texto, `TextLine::ajustaIndice` lo separa hasta librarla, como hace TeX. A los índices de solo texto no se
les aplica: con nuestro superíndice, más alto que el de TeX, `x_{n^2}` bajaría de más.

El corpus no se movió. En el traductor cambió `fig6-10`, por `E_{F_A}`, y para bien.

## 2026-12-29 (ter) — `min` y `max`

La referencia convertía de pt a mundo dividiendo entre la escala de x, y la que vale es la menor de las dos.
Medido: con ventana de 8 × 4 y lienzo de 8 × 2 cm, un retiro de 5 pt quedaba en 2.5, sin aviso. La forma correcta
pedía un `if`, así que entran `min` y `max`, de dos argumentos o más. Una función `pt(5)` sería más cómoda, pero
habría que decidir qué vale dentro de una `struct`, de un `plot` o bajo `scale`: espera una figura que la pida.

## 2026-12-29 (quáter) — Los mensajes que cita la referencia, y la línea de órdenes

`citas.py` comprueba ahora también los mensajes del compilador que citan §14 y §15: el documento los declara con
`<!-- mg-mensaje: … -->` y alguna prueba de `test/errors/` tiene que afirmarlos. Cuenta en `citafail`. Al escribirla
aparecieron dos huecos: ninguna prueba exigía «la figura sale VACÍA», y la referencia inglesa citaba
`ln: non-positive argument`, que `mg` nunca dice. `humofail` comprueba `-h`, `-v` y la salida sin extensión.

## 2026-12-29 (quinquies) — `&p` dentro de las llaves

Lo pidió Alejandro: un punto es un trayecto elemental, así que un trayecto, tenga uno o más puntos, debe poder ir
donde va un punto. `{ &p }` pone los puntos de `p` (`TrayectoExpr`, resuelto en `puntosDe`). No es una lista dentro
de otra: un bloque es un recorrido y no tiene niveles.

Se discutió que se confundiera con soldar. Quedó una regla: entre llaves nada se traslada; sueldan `concat` y
`path q += &p`. Una curva con puntos de control es error fuera de `bezier`, porque como vértices daría una cometa.
Un punto con nombre sigue siendo `A = (1, 1)`, sin `&`; confundir las dos formas, o escribir `A = { 1 1 }`, da
un error que dice cómo va.

## 2026-12-29 (sexies) — Transformar un trayecto

Estaba en las notas de Alejandro desde 2024: armar curvas con segmentos y aplicarle a cada uno su transformación
(10 de febrero y 11 de abril), y el tropiezo de V2, donde la escala caía sobre toda la curva acumulada (17 de
diciembre). `rotate(&p, 30)`, `scale(&p, 2, 1)`, `translate(&p, 1, 0)` y `shear(&p, 0.4, 0)` devuelven otro trayecto
(`PathTransform`), con los nombres y el significado de las sentencias y el trayecto como primer argumento. Afectan
solo a su operando. Sobre puntos de control dan la curva exacta, porque una Bézier es invariante afín.

`rotate(30)` sigue siendo el valor de `transform=`: lo que distingue los dos es que el primer argumento sea un
trayecto. Las operaciones valen también dentro de las llaves, `{ &a  reverse(&b) }`; ahí el paréntesis va pegado,
porque `scale (2)` son dos valores. El ejemplo es `path_transform.mg`.

De paso: la referencia decía que una struct acepta `transform=` al invocarla, y nunca lo aceptó; solo `repeat`.

## 2026-12-29 (septies) — Las cursivas que no se copiaban del PDF

Al preparar `franck_condon` para TUGboat, «energy *E*» se copiaba del PDF como «energy». Dos causas juntas: las itálicas
matemáticas se piden por su alias U+E000…E033, porque libharu no pasa de U+FFFF, y la tabla ToUnicode que escribe
libharu usa `begincidrange`, que ahí no es válido. El lector la descartaba y copiaba el alias, que no se ve. Era también
el aviso de poppler que llevaba meses sin investigar.

`PDFDisplay::getUnicodeFont` escribe una tabla propia en toda fuente pedida en UTF-8 (LM Math, y la Times cuando lleva
un signo fuera de Latin-1), sin tocar libharu. Cambian 22 PDF del corpus y ninguno se mueve un píxel. Nada lo
vigilaba: todas las compuertas miran el dibujo. Ahora `tools/simbolos.py` comprueba la tabla de cada letra y cada
símbolo y, si hay `pdftotext`, copia de verdad; sin el arreglo da 166 fallos.

## 2026-12-29 (octies) — Fondo para la leyenda

En `quickstart`, la portada del proyecto, una línea de la malla cruzaba la leyenda. `legend` se había quedado sin marco
porque el ancho de sus rótulos no se conoce al compilar. Hoy el motor mide el texto al dibujar, así que
`legend(fill=)` es una pieza suya (`TextBackdrop`) que toma ahí el ancho del rótulo más largo. Sin `fill=` nada
cambia: el único golden que se mueve es `quickstart`, que ahora lo usa.

## 2026-12-29 (nonies) — `fractal_tree` con los parámetros de 1991

El ejemplo decía reconstruir la Fig. 4 de *Ciencias* 21, pero sus ángulos (28/−28 y 15/−42) eran inventados: el listado
impreso no los da. Se midieron ajustando el árbol al escaneo (trayecto contra tinta, siete parámetros por árbol): razón
0.605, ángulos 60.0/−60.0 y 65.2/−35.1, y el ancho reducido a 0.60 en los dos, por separado. Es el único golden que se
mueve. La misma figura, en inglés y a una columna, va en el artículo de TUGboat.

## 2026-12-29 (decies) — Los exponentes, a la altura de TeX

Al poner `$\frac{m v^2}{r}$` junto a la misma fórmula compuesta por TeX, el 2 nuestro salía suelto y el de `$r^2$` en un
denominador casi tocaba la raya. `kSupShift` valía 0.56 em; TeX usa 0.413 en display, 0.363 en texto y 0.289 bajo
una raya. Queda 0.363 para todos. El subíndice (0.14, contra 0.15) no se toca. Se mueven ocho figuras del corpus,
solo en vertical. Ninguna compuerta podía verlo: las tres salidas coincidían entre sí.

## 2026-12-29 (undecies) — `rotate` y compañía, también sobre un punto

En el triángulo que compara cuatro lenguajes, nuestra peor línea era `C = (2.7*cos(rad(40)), 2.7*sin(rad(40)))`; los otros
tienen `dir(40)`. En vez de una función nueva, las cuatro transformaciones aceptan un punto y dan un punto:
`C = rotate((2.7, 0), 40)`. La cuenta es la misma que la del trayecto (`transform_points`). Si es un trayecto o un punto
lo decide el primer argumento, por dentro: `rotate(point_at(&p, 0.5), 30)` es un punto.

## 2026-12-29 (duodecies) — Sin ventana, centímetros

La ventana de omisión era el cuadrado de 0 a 1, y solo lo decía el manual. Nadie la quería: 13 figuras del corpus declaran
una del tamaño del lienzo, para trabajar en centímetros, y repetir las medidas falla de dos maneras conocidas. Quien
la olvidaba obtenía una figura en blanco (`lienzo_en_blanco.mg`, un caso real); y Alejandro, en el
ejercicio de la calle del taller, puso medidas que no concordaban y creyó que el defecto era del programa.

Ahora, si hay `display_size` y no `world_window`, la ventana es el lienzo en centímetros. Medido antes de decidir: de 37
figuras y 186 pruebas, cambian `fig2-1` y `lienzo_en_blanco`, que ahora declaran `world_window 0 1 0 1`. Sin lienzo ni ventana
(`rpstest`) sigue el cuadrado unitario. El encuadre automático se descartó: elegir el tamaño exacto es una ventaja.

Lo simétrico, pregunta de Alejandro: con ventana y sin lienzo salía un cuadrado de 10 × 10 cm con bandas en blanco. Ahora el
lienzo toma la proporción de la ventana, con el lado mayor de 10 cm. No se toma la ventana como centímetros: una de 0 a 100 eV
daría un metro.

De paso: un `plot` sin `display_size` escribía `nan` en la salida, callado, porque el documento guardaba 0 × 0 cm mientras el
backend usaba 10 × 10. Ahora el documento también empieza en 10 × 10.

## 2026-12-31 — `smooth`: los extremos y el cierre

Al rehacer en MG los ejemplos de Höppner (*TUGboat* 30:2), su primera figura salió con una S donde MetaPost da un arco. Dos
defectos, ninguno de Catmull-Rom:

- **Extremos.** El reflejo `p0′ = 2·p0 − p1` pone el primer control sobre la cuerda: la curva sale recta hacia el vecino y
  tiene que doblar al revés para llegar con su tangente. Ahora el tramo extremo es una parábola, `c1 = c2 − (p1 − p0)/3`.
- **Cierre.** `closed=true` suavizaba los nodos como curva abierta y cerraba con una recta. Se veía en el contorno de
  `irradiancia` y nadie lo había notado. Ahora los vecinos se toman dando la vuelta.

Se midieron tres reglas para el extremo contra curvas conocidas (cm): curvatura nula, parábola y reflejo de la tangente
interior. Con tres nodos de una parábola, 0.210 antes, y 0.109, 0.000 y 0.169; contra MetaPost, 0.074 antes, y 0.051, 0.028
y 0.026. El reflejo empata en los arcos, pero en una campana de tres nodos arranca hacia fuera. No todo mejora: la parábola de 5
nodos pasa de 0.040 a 0.063. El 0.000 es de tres nodos simétricos; con (−1,1), (0,0), (2,4) quedan 0.153, contra 0.645.
Quedan inflexiones de más que vienen de las tangentes **interiores** (una exponencial de 5 nodos): ver la entrada siguiente.

Se mueven siete goldens de figura: `irradiancia`, `path_sample`, `path_transform`, `reflectancia_vegetacion`, `seccion_eficaz`,
`tiro_parabolico` y `turning_points`. Los dos primeros a la vista, el resto apenas.

## 2026-12-31 (bis) — `smooth`: el recorte y la medida en la página

Al revisar lo anterior, antes del commit, salieron dos cosas:

- **La parábola destapó un defecto viejo.** En un `plot` con x de 0 a 6 y y de 0 a 1000, la curva salía del origen hacia la
  izquierda y volvía a cruzar el eje. Las distancias se medían en datos, donde y aplasta a x. Ahora un `smooth` escrito dentro
  del `plot` mide en la página (`PlotScale`, `parserv3.cpp`). En un eje log mide el logaritmo; antes un control podía caer bajo
  cero y abortar con un −8.42 que nadie había escrito. El cuerpo de una struct mide en sus propias coordenadas.
- **La S entre nodos** no venía de la dirección de las tangentes sino del largo: el control se pasaba del cruce de las dos
  tangentes. Ahora se recorta ahí (`clip_controls`), como `tension atleast 1` de MetaPost.

Tramos con una S que la función no tiene, nodos al azar, en un prototipo:

| | sin recorte | con recorte | Hobby |
|---|---|---|---|
| exponencial | 23 % | 0 % | 0 % |
| saturación | 49 % | 0 % | 13 % |
| parábola | 13 % | 0 % | 0 % |
| seno | 49 % | 7 % | 13 % |
| gaussiana | 28 % | 8 % | 5 % |

**Hobby queda descartado para datos:** con x uniforme, 2566 de 3000 curvas retrocedían en x; la nuestra, medida en la página,
ninguna. Lo que cuesta el recorte es que, en un salto brusco de pendiente, la S se vuelve una vuelta cerrada junto al nodo.
Las S que quedan son de tangentes que apuntan al lado equivocado, y eso no se arregla acortando.

Se mueven dos figuras: `irradiancia` (0.08 mm) y `reflectancia_vegetacion`, que pierde dos jorobas en la subida. En ésta subió
`n_muestra` de 60 a 200: los quiebres de la meseta eran de `sample`, que también reparte en unidades de datos. Sus `smooth` se
quedan fuera del `plot`: con el recorte, medir en la página no añade nada visible.

## 2026-12-31 (ter) — `cap` y `join`

Estaban en la especificación (§4.10) y a medias en el motor desde `plan_lineas.md`: el estado y los tres backends existían, y
faltaba la gramática. Valen como atributo y como sentencia. Los pidió `hoppner1`, cuyas esquinas agudas salían en pico.

**Los marcadores y las rayas del texto no los heredan.** En SVG ya era así, porque escriben sus atributos a mano; en EPS y PDF
el estado del dispositivo se les habría colado (`plainStroke`). La cobertura está en `line_patterns`.

## 2026-12-31 (quater) — Las esquinas agudas, iguales en SVG

PostScript y PDF sacan una esquina en punta hasta 10 veces el grosor; SVG, hasta 4. Entre unos 11° y 29° la misma esquina salía en
punta en dos formatos y cortada en el tercero. Se vio en `hoppner1`. Ahora el `<g>` raíz del SVG lleva `stroke-miterlimit="10"`;
los marcadores conservan su 5.5, también los que no son un lazo, como en EPS y PDF.

Todos los SVG cambian en esa línea, pero el dibujo solo en `path_transform`, `multietapa` y `fig4-1`, y apenas. Ninguna compuerta
podía verlo: la paridad entre backends compara geometría, no cómo se remata el trazo.

## 2026-12-31 (quinquies) — El muestreo, también en la página

`sample`, `point_at` y `angle_at` repartían por la longitud en datos: el mismo defecto que `smooth`, y la misma cura (`PlotScale`).

**El ángulo NO se pasa a la página en un plot lineal.** Parecía obvio que sí, y al probarlo un rótulo que ya salía alineado con su
curva dejaba de estarlo: `rotate` y `marker_orient` pasan por la matriz del plot, que lo convierte. En un eje log no hay matriz,
y ahí sí va el de la página (`angleFor`). Lo guarda `test/errors/muestreo_en_plot_legitimo.mg`.

`reflectancia_vegetacion` deja de usar `sample`: el contorno de la banda es todo bézier, con el cierre recto escrito con los
controles a 1/3 y 2/3. Desaparecen los quiebres de la meseta y el SVG baja de 73 a 59 KB.

## 2026-12-31 (sexies) — Aritmética de puntos y `length`

Salió de revisar si hacían falta funciones del usuario (`plan_funciones.md`): en las figuras 3-D lo que se repetía era la misma cuenta
para cada coordenada. Ahora `A+B`, `A-B`, `-A`, `2*A` y `A/2` dan un punto, y `length(A)` su longitud.

**Un punto no es cualquier lista de dos.** Por dentro eran lo mismo, y la primera idea era que toda lista de dos números se sumara.
`franck_condon` lo desaconsejó: `aa = [a1, a2]` guarda un valor por estado, y sumarla como punto sería un error callado. Lo que
distingue al punto es cómo se escribe, `(x, y)`, o que lo devuelva una función (`Value::esPunto`). `[x, y]` sigue valiendo como coordenada.

**`length` y no `norm` ni `abs`:** es el nombre de los shaders y de Asymptote, y «normalizar» ya es otra cosa aquí. Para que no se
confunda con `len`, cada una rechaza lo de la otra. `A*B` es error: no dice qué producto se quiere.

En `irradiancia` las generatrices se suman ya proyectadas, porque la proyección es lineal. La salida es idéntica en los tres formatos.

## 2026-12-31 (septies) — `circle`, `ellipse` y `rectangle` como trayectos

Es el primer paso para `clip`: había que poder guardar la forma con que se recorta, y la más común, el círculo, no se podía.
Lo pide `skewt_golfo`, cuyas líneas de fondo se cortaron a mano en el marco porque no hay recorte. `smooth(closed=true)` también
se guarda ya en un `path`.

El contorno **vuelve a su primer punto**, para que `sample` y `point_at` lo recorran entero. Por eso `polyline(&marco)` sin
`closed=true` deja la esquina de inicio sin rematar, como cualquier polilínea que repite su primer vértice. Un trayecto es un solo
contorno: dos centros son error, y también el estilo (`fill=`), que se perdería sin aviso.

## 2026-12-31 (octies) — `clip`

`clip(&p) { … }`, con llaves y no como sentencia: se ve dónde acaba el recorte. Usa el de cada formato, así que no hizo falta la
biblioteca externa de `plan_boolean_paths.md` y las curvas quedan exactas. Dentro de `compound` es error: libharu no admite tocar el
estado gráfico a mitad de un trazo.

**El aviso de lienzo en blanco** mide lo que se dibuja, y con un recorte lo de fuera no deja tinta: `noteInk` acota a la caja del
`clip`. Sin eso, una curva que se va a infinito y se corta en el marco contaría como tinta fuera de la página.

La cobertura es `lupa` y la invariante (f) de la Capa 3: si un formato omitiera un recorte, el golden lo bendeciría.

## 2026-12-31 (nonies) — Fuera la palabra `path`

`v = { }`, `v += { x y }`, `c = circle(2) { 0 0 }`. El lado derecho ya decía que era un trayecto —el compilador lo usaba para pedir
la palabra que faltaba— y el `&` lo dice en cada uso. Figuras idénticas.

- **Un nombre es variable o trayecto.** Antes convivían `n = 3` y `path n = …`; sin la palabra, `p = 3` parecería cambiar el
  trayecto. Dentro de una struct los nombres siguen aparte. Ningún archivo lo usaba.
- **`v += …` exige que `v` exista.** Crearlo ahí convertía un nombre mal escrito en otro trayecto y la curva salía incompleta.
- `path v = …` se acepta con **un** aviso por compilación, y ahí `+=` sí crea, como antes.
- Sigue igual que un trayecto creado dentro de un `for` o un `if` se ve fuera, cosa que una variable no hace.
- `n += 1` no se añadió: ninguna figura lo pide. El error dice cómo se escribe.

## 2026-12-31 (decies) — `side` en `text`

`text("$A$", side="top-right") { A }`. Unos 50 rótulos del corpus se apartaban de su punto sumando a mano unidades de la figura, y la
letra mide puntos: al cambiar la escala el rótulo caía encima o se alejaba. `side` es `align`+`valign` más `side_gap`, en pt.

Se llama `side_gap` y no `gap` porque el `gap` de `place` va en unidades de la figura. La altura es la de `valign`, estimada con el
cuerpo de la letra: una fracción grande con `side="bottom"` pide más `side_gap`. Una dirección oblicua (`irradiancia`, `seccion_eficaz`) sigue a mano.

`turning_points` lo usa en once rótulos, y es su cobertura.

## 2026-12-31 (undecies) — `lib/geometria.mg`

Cuatro structs: `AnguloRecto`, `Angulo`, `Iguales`, `Paralelas`. Última de las ideas sacadas de Asymptote; no tocó el lenguaje, porque
los puntos ya se suman, se miden y se giran. `Angulo` marca el menor de los dos ángulos sin importar el orden, y el otro con
`mayor=true`. Los tamaños van en unidades de la figura: una struct no puede dibujar en puntos.

La lámina `marcas_geometria` es su único usuario. `images` solo regenera los SVG que ya están en `docs/img`: el primero se crea a mano.

## 2026-12-31 (duodecies) — `rutherford`, y para qué era `simplify`

Las notas de julio de 2024 pedían reducir los puntos de estas curvas. Alejandro aclaró el origen: no había `for` ni fórmulas, así que
de la Peña tecleaba listas larguísimas. Los datos de la Fig. 1.3 (`F1-3DATA.MG`) son hipérbolas exactas, comprobadas por ajuste, y la
figura se calcula ahora entera. `simplify` queda en `PENDIENTES.md` solo para datos medidos.

## 2026-12-31 (terdecies) — Funciones propias

`V(x) = …`: una expresión con nombre, que recibe y da números y puntos. Reglas y choques en `plan_funciones.md`.

- **Ve las variables del documento, no las del llamador**, como el cuerpo de una struct. Dentro de una struct hay que pasarle los parámetros.
- **Trayectos no.** Construir uno pide `for`, variables propias y `return`: otra clase de función.
- **No comparte nombre con una struct ni con nada del lenguaje.** Repetirla es error, salvo que sea la misma de un archivo incluido dos veces.
- `franck_condon` sale byte-idéntico. `turning_points`, idéntico en SVG; EPS y PDF pierden las parejas vacías de estado de los `if` que
  elegían la rama.
- No acorta figuras pequeñas: el triángulo de TUGboat pasaría de 213 a 240 caracteres.
