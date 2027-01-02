# PENDIENTES — MetaGráfica V3

> **Qué es esto.** Lo que falta, y nada más. Cada punto apunta a su fuente (`docs/plans/`,
> `especificacion_mg.md`); si se contradicen, gana la fuente.
>
> **Al cerrar un punto se borra de aquí** y se cuenta en `docs/bitacora.md`. El tablero anterior a la
> limpieza del 2026-12-22, con todo lo cerrado, está en `git show 714f0de:PENDIENTES.md`.
>
> **Regla del proyecto:** no se construye nada sin una figura que lo pida.

## ⏩ Por dónde seguir (2027-01-01)

- [ ] **Ejercicios del taller** (`docs/plans/taller_ejercicios.md`). Lo que encuentren entra en la 3.2.0 y se añade a
  `docs/notas_release.md`. ⚠️ `tmp/` no va en git: las copias viajan por `~/Dropbox/metagrafica/ejercicios`.
  - [ ] **Casa, calle, polígono y reloj: revisar las de bucéfalo**, que son las buenas. Las de pegaso y las de Dropbox son
    anteriores (iguales entre sí, del 23 al 31 de diciembre): no copiarlas encima.
  - [ ] **Onda con ejes** (`ondas_plot.mg`, en pegaso): ya están las dos envolventes punteadas y el número de periodos. Falta que
    `decaimiento` y `amplitud` muevan la curva, meter la línea del cero en el `plot`, las unidades y la leyenda.
  - [ ] **Onda** (`ondas.mg`, en pegaso): el periodo cambia con `n`, porque la fase usa `i` y no `x`; faltan los parámetros arriba y
    la envolvente punteada.
  - [ ] **Árbol** (`arbol.mg`, en pegaso): la recursión está bien. El segundo debe salir de otros ángulos, no de `scale .5 1`.
  - ✅ Las cinco rotas están arregladas. Las copias de `r2` y `r5` son anteriores a la corrección de los enunciados del 2026-12-26.
  - *Por decidir:* anotar en el ejercicio 6 que, si el lazo repite el mismo punto, no se ve nada y `mg` no avisa (le pasó a
    la copia vieja de pegaso); y si `mg` debe avisar de una variable que no se usa, como `decaimiento`.
- [ ] **Corregir los años**, desde el 2027-01-01: `1988-2026` está en las cabeceras de `include/` y `src/`, los dos README y
  `man/mg.1.md`. No se tocan las fechas históricas ni los copyrights ajenos (Latin Modern, URW, libharu).
- [ ] Después, el release (abajo). No se etiqueta antes.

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

- [ ] **Release 3.2.0-beta.** Espera a que Alejandro acabe los ejercicios. Las notas (`docs/notas_release.md`) y la versión del
  código ya están. El día que se etiquete: repasar las notas, y poner versión y fecha en `CITATION.cff`, `codemeta.json` y
  `plan_promocion.md` §1, que describen lo publicado.
- [ ] **Artículo en TUGboat** (`plan_tugboat.md`): cierre el 2027-03-19.
- [ ] **Artículo en JOSS** (`plan_joss.md`), después de TUGboat. Faltan uso externo, la prosa y la
  declaración de IA, que ya tiene borrador.
- [ ] **Logo.** Hecho en MetaGráfica, legible a 16 px y en un solo color. Tres conceptos: el árbol
  fractal de 1991 podado a 4 o 5 niveles; una «M» de curvas de Bézier con sus puntos de control a la
  vista (la recomendada); la ℏ. Bocetar los tres y mirarlos a 16 y a 200 px.
- [ ] **Registro ante INDAUTOR.** Decisión de Alejandro; el de hpsatviews sigue sin respuesta.

## 🐞 Defectos conocidos

- [ ] **`tools/ver.sh` recorta el SVG de un lienzo muy bajo** (`display_size 6 2` con letra de 40 pt).
  El SVG está bien; apunta a la captura de Chrome (`--window-size`).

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

- [ ] **El detector de «línea rellena» de la Capa 3 depende del orden de los atributos del SVG.** Si
  `SVGDisplay` los reordena, deja de cazar sin avisar.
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
- [ ] `curve=` en `path_width` y `path_x_*_at_y`, que miden el polígono de control y no la curva.
- [ ] Tangente declarada en un nodo (`{dir 30}` de MetaPost).
- [ ] **Aplicar una función a los puntos de un trayecto.** Salió del ejercicio de la onda que se apaga (2027-01-01): armar la
  oscilación con `sine` y multiplicarla por su envolvente. Hoy no se puede, porque los puntos de un trayecto no se leen
  (`ps[1]`, `len(&ps)` y un `for` sobre él dan error). Aquí el lazo punto por punto lo resuelve mejor.
  - ⚠️ Aplicarla a los puntos de **control** solo aproxima: la tangente se quiebra en los nodos. Medido con amplitud 1 y 4
    oscilaciones, error máximo y quiebre: envolvente recta 0.008 y 7°; exponencial con tau = 4, 0.014 y 4°; con tau = 1,
    0.049 y 14° (`sine` sin envolvente: 0.002 y 0°). Muestrear antes con `sample` lo evita.
- [ ] Mezclar recta y curva en un solo trayecto. Pide un tipo por segmento; los backends ya lo admiten.
  Rodeo exacto: una bézier con los controles a 1/3 y 2/3 es una recta.
- [ ] `smooth`: quedan algunas inflexiones de más donde la tangente interior apunta al lado equivocado de la cuerda. Hobby **no**
  sirve para datos: se midió el 2026-12-31 y la curva retrocede en x (bitácora).
- [ ] `transpose` (`plan_transpose.md`): falta un segundo ejemplo.
- [ ] **`simplify(&p, error)`**: de muchos puntos a pocas béziers. **Solo para datos medidos**, y ninguna figura lo pide: una curva
  con fórmula se calcula con un `for` (`rutherford`, que sustituyó 349 líneas de puntos). Nombre y
  parámetros decididos por Alejandro (2026-12-29). `error` es una fracción del tamaño de la curva en cada eje
  (0.001 = una milésima), no puntos tipográficos: el trayecto se calcula sin saber a qué escala se dibujará.
  - *Algoritmo:* Schneider, «An Algorithm for Automatically Fitting Digitized Curves», *Graphics Gems*, 1990,
    pp. 612-626: mínimos cuadrados con las tangentes fijas, partiendo donde más falla. SimpliPoly no sirve para
    esto: devuelve una poligonal.
  - *Medido* con un prototipo, 400 puntos y tolerancia de 0.1 pt: hipérbolas de Rutherford de unos 8 cm, de 5 a 8
    béziers; una onda que se apaga, 21. Con 8 béziers en la de excentricidad 1.25, error de 0.03 pt, contra 0.71 de
    `smooth` con nodos equidistantes.
  - *Por comprobar:* ejes de escalas muy distintas (x de 0 a 1000, y de 0 a 1), esquinas, y trayectos con tramos rectos.
    Una curva que ya trae puntos de control habría que muestrearla antes.

**Gráficas y estilo**

- [ ] `plot`, fase 3 (`plan_plot.md`): `step` y `decimals` automáticos, `format=`, `title_at=`.
- [ ] Suprimir el rótulo de una marca que choca con el de un `rule` (§13.8).
- [ ] Ventanas anidadas (§16), que traerían `axis(edge=)` y paneles.
- [ ] `alpha` (§4.11): EPS no lo tiene. Sobre fondo liso basta el color ya mezclado.
- [ ] `dash=[10, 2]` (§4.10).
- [ ] Gradiente radial (`plan_gradientes.md`): libharu no lo implementa.

**Herramientas**

- [ ] Editor web (`plan_interactivo.md`): después de congelar.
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
