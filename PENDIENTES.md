# PENDIENTES — MetaGráfica V3

> **Qué es esto.** Lo que falta, y nada más. Cada punto apunta a su fuente (`docs/plans/`,
> `especificacion_mg.md`); si se contradicen, gana la fuente.
>
> **Al cerrar un punto se borra de aquí** y se cuenta en `docs/bitacora.md`. El tablero anterior a la
> limpieza del 2026-12-22, con todo lo cerrado, está en `git show 714f0de:PENDIENTES.md`.
>
> **Regla del proyecto:** no se construye nada sin una figura que lo pida.

## 🎯 Para salir de beta

La lista canónica y sus razones están en `especificacion_mg.md` §22.7. Los números son estables; el
orden de ejecución es 2 → 5 (borrador) → 4 → 1 → 5 (final).

1. **Congelar la gramática.** No antes del taller. La crítica del 2026-12-22 quedó atendida; falta:
   - [ ] **Recortar `place`** a una sola forma, sobre elipse con `at=` (`plan_place.md`). Espera a que
     Alejandro revise los usos en los archivos del curso.
2. ✅ Lo aparcado de `plot`.
3. ✅ Texto fuera de Latin-1. Griego corrido, cirílico y CJK pedirían incrustar una fuente de texto
   Unicode; nadie los ha pedido.
4. **Uso real por gente que no es el autor.**
   - [ ] **El taller** (`plan_promocion.md` §2a, `taller_material.md`, `taller_temario.md`): fijar fecha.
   - Qué mirar en él: dónde tropieza la gente, y si preguntan cuánto vale una variable (faltaría un
     `print`).
5. **Referencia de usuario.** ✅ Borrador (`docs/referencia.md`, `docs/reference.md`). La versión final
   va después de congelar.

## 📰 Publicación

- [ ] **Release 3.2.0-beta.** Las notas están escritas (`docs/notas_release.md`). Falta subir la
  versión y etiquetar, que es decisión de Alejandro.
- [ ] **Artículo en TUGboat** (`plan_tugboat.md`): cierre el 2027-03-19.
- [ ] **Artículo en JOSS** (`plan_joss.md`), después de TUGboat. Faltan uso externo, la prosa y la
  declaración de IA, que ya tiene borrador.
- [ ] **Logo.** Hecho en MetaGráfica, legible a 16 px y en un solo color. Tres conceptos: el árbol
  fractal de 1991 podado a 4 o 5 niveles; una «M» de curvas de Bézier con sus puntos de control a la
  vista (la recomendada); la ℏ. Bocetar los tres y mirarlos a 16 y a 200 px.
- [ ] **Registro ante INDAUTOR.** Decisión de Alejandro; el de hpsatviews sigue sin respuesta.

## 🐞 Defectos conocidos

- [ ] **La conversión de pt a mundo que enseña la referencia es frágil**: `retiro = 5/72*2.54 / (12/10)`
  supone que el eje x fija la escala, y la real es `min(W/wdx, H/wdy)`. Ver `plan_metricas_texto.md`.
- [ ] **Dentro de un índice, lo que no es texto simple queda mal colocado.** `\frac`, `\hat` y `\vec`
  salen a tamaño completo y en la línea base (avisan). En `x_{n^2}` y `e^{a_n}` el índice interior cae a la
  línea base, y en `e^{x^2}` no sube sobre la x, los dos sin aviso: `TextState::script` guarda un signo
  (+1 −1 = 0) y no un desplazamiento acumulado. Toca la medición y el dibujo (`text.cpp`).
- [ ] **`tools/ver.sh` recorta el SVG de un lienzo muy bajo** (`display_size 6 2` con letra de 40 pt).
  El SVG está bien; apunta a la captura de Chrome (`--window-size`).
- [ ] **poppler avisa `Invalid 'begincidrange' operator in ToUnicode CMap`** en cualquier PDF con LM
  Math. Sin investigar.

Cosméticos, sin prisa:

- [ ] **Fase de la trama:** EPS y PDF la barren desde el centro de la caja y SVG desde el origen, así que
  las líneas pueden salir desfasadas media separación. Se ve en el polígono de `primitives`.
- [ ] **Fase de los guiones** de `dash`: difiere un poco entre EPS y PDF.
- [ ] **Un arco de exactamente 180° cae en la frontera de `ceil(|barrido|/90)`** y el ruido de coma
  flotante decide si lleva 2 o 3 segmentos. Si se toca `arc_bezier`, redondear ahí.

## 🔤 Fuentes y tipografía

- [ ] **Incrustar lo que falta:** Times en el EPS (como Type42, igual que LM Math), y Helvetica y Courier
  en PDF y EPS (Nimbus Sans y Nimbus Mono, con `tools/fuentes_texto.py`; unos 330 KB las once caras).
  Mientras tanto: `gs -sDEVICE=pdfwrite -dPDFSETTINGS=/prepress -dEmbedAllFonts=true`.
- [ ] **Delimitador extensible en fórmulas** (`plan_llaves.md` §4.2). El subset de LM Math tampoco trae
  `{` ni `}`, que salen en Times; se agregan con `tools/fuente_math.py`.
- [ ] **El texto viaja como un byte más una cara, no como Unicode.** `UTF8toISO8859_1` lo reduce antes de
  analizar el marcado, y cada backend reconstruye el carácter con la tabla de la cara (`map_symbol`,
  `map_tex_cmmi`). De esos choques salieron `$°$` como γ y `\omega` como «!». El arreglo de fondo es
  llevar el codepoint hasta el backend y que solo EPS lo convierta en bytes; así ρ o π tecleadas
  podrían dibujarse. Toca el analizador, la medición y los tres backends.
- [ ] **Medir texto desde el lenguaje** (`plan_metricas_texto.md`). Sin figura que lo pida.

## 🧪 Pruebas

- [ ] **Compuerta para los mensajes que cita la referencia** (§14 y §15): cada mensaje citado debe
  aparecer en algún `% EXPECT*:` de `test/errors/`. Barata.
- [ ] **El detector de «línea rellena» de la Capa 3 depende del orden de los atributos del SVG.** Si
  `SVGDisplay` los reordena, deja de cazar sin avisar.
- [ ] **Nadie prueba `mg -h`, `mg -v` ni la salida sin extensión** (`mg fig.mg salida`), que recibe `.pdf`.
- [ ] **Recortar `third_party/` no tiene compuerta.** Antes de quitar algo, comprobar que nadie lo llame.
- [ ] **Experimento: ¿puede un modelo menor escribir una figura solo con la galería y la referencia?**
  Sujeto: `push_broom` (`richards_1-7`), con `bin/mg` para ejecutar y sin bitácora ni planes. Lo que
  mide es si usa `view3d`/`plane3d`/`xyz()` o calcula la proyección a mano.

## 💤 Esperan una figura que las pida

Añadir casi todo esto después de congelar no rompe archivos. La excepción es el algoritmo de Hobby,
que cambiaría curvas ya dibujadas.

**Trayectos**

- [ ] Marcadores en `bezier`, `smooth` y `sine`. Hoy se ponen en una `polyline(sample(…))`.
- [ ] `&p` en cualquier posición (`dot(2, &p)`), no solo como primer argumento.
- [ ] **`&p` dentro de las llaves** (`polyline { &p }`). *En discusión.* Lo escribió Alejandro en el
  ejercicio 6 del taller (2026-12-26): esperaba que `{ &p }` fuera un trayecto válido. Hoy es error, y el
  mensaje manda a `polyline(&p)`. La regla propuesta: `&p` pone ahí los puntos de `p`.
  - *A favor:* es lo que se espera, si `{ … }` y `&p` son los dos trayectos; permite mezclar,
    `{ 0 0  &p  1 0 }`, que hoy pide `concat` o `path q += &p`; solo legaliza un error, así que no cambia
    ninguna figura y puede hacerse después de congelar.
  - *En contra:* dos maneras de dibujar un trayecto; la referencia dice que «un bloque `{ }` es siempre
    literal» y perdería esa regla; y si `p` viene de `smooth` o `sine` trae puntos de control, que
    mezclados con vértices dan una cometa: para cerrar el área bajo una curva solo sirve si está
    calculada punto por punto o pasada por `sample`.
  - *Costo en el parser:* bajo. Los puntos de todos los bloques se leen en una sola función
    (`puntosDe`), y la paridad ya se difiere a la evaluación cuando un término puede ser un punto. Falta
    un nodo para `&p` y que lo acepten los bloques que se quieran, que hoy repiten cada uno su lazo de
    lectura. Lo delicado son las béziers: el conteo 3k+1 se hace al parsear y pasaría a la evaluación, y
    el aviso de la cometa tendría que mirar dentro del bloque.
  - *Por decidir:* si vale en todos los bloques o solo en los de trayecto; si entran también las
    operaciones (`{ reverse(&p) }`); y `place`, cuyo locus hoy no acepta `&p` de ninguna forma y que
    espera su recorte (`plan_place.md`).
- [ ] `curve=` en `path_width` y `path_x_*_at_y`, que miden el polígono de control y no la curva.
- [ ] Tangente declarada en un nodo (`{dir 30}` de MetaPost).
- [ ] Mezclar recta y curva en un solo trayecto. Pide un tipo por segmento; los backends ya lo admiten.
  Rodeo exacto: una bézier con los controles a 1/3 y 2/3 es una recta.
- [ ] Algoritmo de Hobby para `smooth`, si se cuestiona su calidad.
- [ ] `transpose` (`plan_transpose.md`): falta un segundo ejemplo.
- [ ] Simplificar muchos puntos a pocas béziers. Candidato: SimpliPoly (Chuon, Guha, Janecek y Song,
  *Int. J. Comput. Geom. Appl.* 21(4), 2011), más bien como herramienta de `tools/`.

**Gráficas y estilo**

- [ ] `plot`, fase 3 (`plan_plot.md`): `step` y `decimals` automáticos, `format=`, `title_at=`.
- [ ] Suprimir el rótulo de una marca que choca con el de un `rule` (§13.8).
- [ ] Ventanas anidadas (§16), que traerían `axis(edge=)` y paneles.
- [ ] `alpha` (§4.11): EPS no lo tiene. Sobre fondo liso basta el color ya mezclado.
- [ ] `dash=[10, 2]` (§4.10).
- [ ] Gradiente radial (`plan_gradientes.md`): libharu no lo implementa.

**Herramientas**

- [ ] Editor web (`plan_interactivo.md`): después del taller y de congelar.
- [ ] `--verbose` y `--debug` (`plan_verbose.md`), en espera: servirían a quien mantiene, no a quien
  empieza.
- [ ] Fuente por defecto desde la línea de órdenes.
- [ ] Una biblioteca de curvas en `lib/`.

## 🚫 Decidido en contra

Para no volver a discutirlo:

- **Resolver ecuaciones como MetaPost.** Declarar relaciones es la filosofía contraria a derivar la
  fórmula (`docs/calcular_en_vez_de_medir.md`), y cambiaría todo el lenguaje.
- **Salida PNG.** Solo formatos vectoriales; rasterizar es un paso posterior.
- **`rotate=` en `marker`.** El giro se pide con `marker_orient=`.
- **Recuadro compilado con LaTeX.** El marcado matemático ya cubre lo que se quería.
- **`fig2-7b` en el corpus.** Su original mezcla dos perspectivas (anexo de `plan_pseudo3d.md`).
- **Preprocesadores externos y otro parser.** El descenso recursivo a mano se queda.
