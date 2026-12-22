# Plan — `place` se queda con una sola forma

**Estado:** reescrito el 2026-11-29, **sin aprobar**. No se ha cambiado código.
⏸️ **En espera desde el 2026-12-22:** Alejandro prefiere que `place` sea un comando más útil, que
complemente lo que ya existe, y busca figuras para discutirlo. El recorte de abajo **no está
decidido**; ver «Notas para rediseñarlo», al final.
Sustituye a la versión anterior, «`place` no debe ignorar nada en silencio», que conservaba
las cuatro formas y convertía en error cada argumento sobrante.

## En una página

**El problema.** `place` son varias formas bajo un nombre, y cada una usa solo parte de los
argumentos. Los demás se aceptan y no hacen nada. Casi todas esas formas tienen ya otra
manera de escribirse (`repeat`, marcadores, invocación directa).

**La propuesta.** `place` pasa a significar una sola cosa: **posar una struct sobre una elipse
en ángulos dados, orientada a la tangente, sin dibujar nada más**. Es el equivalente de
`marker_at` para structs completas.

```octave
place(Satellite, rx=axis_x, ry=axis_y, at=[30], scale=0.8) { 0 0 }
```

La sintaxis de esa forma no cambia, así que `orbita_polar` no se toca.

**Por qué ahora.** Después de congelar la gramática, quitar una forma rompería archivos.
Añadirla más tarde, si hace falta, no rompe nada.

**Fuera de este plan.** Funciones nuevas: escala por eje, `place` sobre un `&path`,
espaciado por longitud de arco.

## Qué se queda y qué se va

| forma | usos en `examples/` y `lib/` | cómo se escribe sin ella | qué se pierde | veredicto |
|---|:-:|---|---|---|
| puntos (3 o más) | 0 | `S(at=…)` por punto; para orientar, `rotate=` | la orientación automática en cada vértice | quitar |
| reparto (2 puntos y `count` > 1) | 0 | `repeat(S, count=, at=, advance=, rotate=)` | calcular el avance y el ángulo | quitar |
| línea (2 puntos: `shift` `gap` `both_sides`) | 0 | `polyline` con `marker_end`; el hueco son dos trazos | puntas complejas (abajo) | quitar |
| arco sin `at=` | 0 | `arc` con `marker_end` o `marker_at` | lo mismo que en la línea | quitar |
| **arco con `at=`** | 2, en `orbita_polar` | invocación directa con fórmulas | legibilidad y seguridad | **conservar** |

**Línea y arco sin `at=`** servían para hacer flechas. Los ejemplos que las usaban (`fig2-1`,
`fig2-5`, `fig6-10` y las pseudo-3D antiguas) pasaron a marcadores o salieron del corpus. Un
marcador definido con una struct cubre las puntas propias, con límites: solo `polyline` y
`polygon`, un color y tamaño en puntos. Para una punta con arcos, texto o varios colores se
dibuja la línea y se invoca la struct con `at=` y `rotate=`. Ninguna figura actual lo
necesita.

**Reparto** es un `repeat` sin acumulación.

**Puntos** es la forma más discutible (decisión A). Sin orientar, basta una invocación por
punto. Sobre una curva, un `for` con `point_at` y `angle_at` sigue la forma y **funciona con
un trayecto con nombre**, cosa que `place` no hace. No es equivalente: reparte por longitud de
arco, no en cada vértice. Para orientar justo en los vértices de una lista hay que calcular
cada ángulo con `atan2`.

**Arco con `at=`** se puede sustituir, pero cada satélite de `orbita_polar` quedaría así:

```octave
Satellite(at=(axis_x*cos(30*pi/180), axis_y*sin(30*pi/180)),
          rotate=deg(atan2(axis_y*cos(30*pi/180), -axis_x*sin(30*pi/180))), scale=0.8)
```

Obliga a derivar la tangente a mano, y un signo equivocado compila sin aviso. La forma cerrada
le toca al compilador.

## La forma que queda

| argumento | regla |
|---|---|
| `at=` | obligatorio: un ángulo paramétrico en grados, o una lista no vacía |
| `r=`, o `rx=` con `ry=` | obligatorio uno de los dos: `r` circular, `rx` elíptica (`ry` toma el valor de `rx` si se omite) |
| `scale=` | opcional, un número |
| `from=`, `to=` | opcionales; solo deciden el sentido de la tangente |
| bloque `{ }` | exactamente un punto, el centro |

`shift`, `gap`, `count` y `both_sides` desaparecen.

## Etapas

Se pueden aprobar una por una. Cada una es un commit con sus pruebas. El orden importa: la 1
va antes de la 2 para que el traductor no emita formas que ya no compilan.

1. **Traductor.** `tools/mg1to2.py` deja de usar las formas retiradas.
   - `LNST`: la línea con `polyline` (dos trazos si hay `gap`) y la struct con `at=`,
     `scale=` y `rotate=`; con `both_sides`, una segunda instancia en sentido contrario. El
     traductor calcula posiciones y ángulos, y escribe números.
   - `ARCST`: lo mismo con `arc`. Se corrige además el número de repeticiones (ver anexo).
   - `$O 1` con 3 puntos o más: una invocación por punto, con el ángulo calculado igual que
     hoy en `StructurePath::draw`.
   - La geometría de partida es la de `StructureLine` y `StructureArc` en
     `src/structure.cpp`; hay que copiarla antes de borrar ese código.
2. **El recorte.** El compilador acepta solo la forma que queda. Quien use una retirada recibe
   un error que dice cómo escribirlo ahora, por ejemplo
   `place: falta at=. Para una flecha usa polyline o arc con marker_end=; para copias,
   repeat o S(at=…)`.
   - `shift`, `gap`, `count` y `both_sides` salen de `kPlaceArgs`, cada uno con su
     indicación de reemplazo.
   - Quedan sin uso `StructureLine`, `StructurePath` (hoy solo los crea `PlaceStmt`),
     `StructureArc::draw_side` y el dibujo del locus. Antes de borrar, confirmar que nada más
     los usa.
3. **Silencios de la forma que queda.** `scale=` con una lista, centro ausente o con puntos de
   más, `r=` junto con `rx=` o `ry=`, `ry=` sin `rx=`, `at=[]` y `;` en el bloque pasan a ser
   error. El de `scale` no depende del recorte y se puede adelantar: hoy `scale=(2,2)` deja
   la escala en 0.
4. **Documentación.**
   - `docs/referencia.md` y `docs/reference.md` (y su sello): la tabla «Todas las formas de
     repetir», «Colocar y ajustar», la recursión, la mención junto a `marker_at`, y se borra
     la entrada «`place` me dibujó una línea que yo no pedí» de errores comunes.
   - `especificacion_mg.md`: la gramática, §10.1 con su tabla de equivalencias V1, §13 donde
     describe `axis` como un `place`, y la mención al espaciado en `place` sobre path.
   - `man/mg.1.md`, el Modelfile (`tools/generar_modelfile.py`), las notas del release, la
     bitácora y el tablero.

## Decisiones

Cada una trae una recomendación. Para aprobarlas tal cual basta un «sí».

- **A. Forma de puntos (3 o más).**
  - *Recomendado:* quitarla. No tiene usos y se puede volver a añadir sin romper nada.
  - *En contra:* es la única que orienta sola en cada vértice de una lista literal. Si se
    prevé usarla, sería la segunda forma a conservar.

- **B. `from=` y `to=`.**
  - *Recomendado:* conservarlos solo para el sentido, y documentarlo.
  - *En contra:* su nombre sugiere un tramo que se dibuja, y ya no se dibuja ninguno.

- **C. El centro.**
  - *Recomendado:* exigir exactamente un punto.
  - *En contra:* quien omita el centro tendrá que escribir `0 0`.

## Pendiente antes de decidir

Alejandro va a revisar los usos de `place` en los archivos del curso; las decisiones se toman
después (acordado el 2026-11-29). Para encontrarlos:

```bash
grep -rnE '^[^%]*\bplace *\(' --include='*.mg' /ruta/del/curso
```

Omite las líneas comentadas. Si una llamada ocupa varias líneas, solo muestra la primera.

| si la llamada tiene | con esta propuesta |
|---|---|
| `at=` y además `r=` o `rx=` | sigue valiendo, salvo que use `shift`, `gap`, `count` o `both_sides`, o no cumpla las reglas de «La forma que queda» |
| `r=` o `rx=` sin `at=` | hay que cambiarla (arco) |
| `ry=` sin `rx=` ni `r=` | hay que cambiarla |
| ni `r=`, ni `rx=`, ni `ry=` | hay que cambiarla (línea, reparto o puntos) |

Un uso de la forma de **3 o más puntos** cuenta para la decisión A.

## Cómo se comprueba

- **Etapa 1:** `test/run_translator.sh check`. Hoy emiten `place` los fixtures `fig2-1`,
  `fig2-6`, `fig4-1` y `fig6-10` (19 líneas: 18 de línea y una de arco). Sus goldens son SVG,
  y se espera que cambien en bytes aunque no en el dibujo: se comparan con
  `tools/ver.sh --diff` y mirando, y solo después se recapturan.
- **Etapa 1, `ARCST` repetido y `$O 1`:** ningún fixture los emite hoy, así que cada uno
  necesita un caso de prueba propio, compilado y mirado.
- **Etapas 2 y 3:** una prueba negativa en `test/errors/` por cada clase de error, y un caso
  `EXPECT_NO_WARN` con todos los argumentos válidos.
  - `test/errors/eval_llamada_desde.mg` usa la forma de 3 puntos: hay que adaptarlo sin que
    deje de probar la línea «desde dónde se llamó» a través de `place`.
  - Revisar que `test/errors/place_arg_desconocido.mg` siga fallando por su motivo y no por
    la falta de `at=`.
- **Siempre:** `test/run.sh check` sin que se mueva ningún golden. Si alguno cambia, se
  detiene la etapa y se revisa.

## Riesgos

- **Archivos fuera del repositorio.** Los que usen una forma retirada dejarán de compilar. En
  `examples/` y `lib/`, el único usuario de `place` es `orbita_polar.mg`, y es válido. Una
  búsqueda fuera del repositorio no encontró nada, pero no basta para descartarlos: antes de
  la etapa 2 hay que revisar los archivos del curso (ver «Pendiente antes de decidir»). Se
  anuncia en las notas del release.
- **Fidelidad del traductor.** Hoy delega la geometría de `LNST` y `ARCST` en el motor;
  después la calcula él. Es la parte con más trabajo del plan.
- **Puntas complejas.** Una flecha con una struct de varios colores pasa de una sentencia a
  dos o tres.

---

## Anexo: lo medido (2026-11-29)

### Lo que hoy se ignora

Cada combinación se compiló con y sin el argumento, comparando el SVG. Las cuatro primeras
columnas son las formas que el plan retira.

✅ tiene efecto · ❌ se ignora sin avisar · ➜ cambia de forma

| argumento | puntos | reparto | línea | arco | arco con `at=` |
|---|:-:|:-:|:-:|:-:|:-:|
| `scale` | ✅ | ✅ | ✅ | ✅ | ✅ |
| `count` | ❌ | ✅ | ➜ si >1; si no, ❌ | ❌ | ❌ |
| `gap` | ❌ | ❌ | ✅ | ❌ | ❌ |
| `shift` | ❌ | ❌ | ✅ | ✅ | ❌ |
| `both_sides` | ❌ | ❌ | ✅ | ✅ | ❌ |
| `r` `rx` `ry` | ➜ arco | ➜ arco | ➜ arco | ✅ | ✅ |
| `at` | ❌ | ❌ | ❌ | ➜ con `at=` | ✅ |
| `from` `to` | ❌ | ❌ | ❌ | ✅ | solo el sentido |

Otros silencios: `r=` con 3 puntos dibuja un arco en el primero y descarta los demás;
`scale=(2,2)` da la misma salida que `scale=0` (medido en puntos y en línea). Según el
código, sin medir, `at=[]` deja la lista vacía y se dibuja el arco como si no hubiera `at=`.

### Los sustitutos

- **Arco con `at=`.** Los dos `place` de `orbita_polar` se cambiaron, en una copia, por la
  invocación directa de arriba. El EPS salió idéntico salvo `%%Title` (el nombre del
  archivo); en el SVG solo desaparecieron los `<g>` que envolvían cada instancia.
- **Sobre una curva.** Un `for` con `point_at(&c, t, curve=true)` y
  `angle_at(&c, t, curve=true)` sembró 7 copias de una struct, orientadas, sobre un
  trayecto con nombre.
- Los sustitutos de línea, reparto y arco sin `at=` no se compararon contra la salida de
  `place`; esa comparación es parte de la etapa 1.

### Los ejemplos que usaron `place`

Del historial de `main`: todos los `.mg` fuera de `examples/v1/` y `test/` que en algún
commit tuvieron una línea con `place(` sin comentar. Las rutas son las que tenían entonces;
`fig2-6` pasó a llamarse `fig2-5` en `910e628`, y `fig2-1`, `fig2-6`, `fig4-1`, `fig6-10` y
`rpstest` empezaron en `examples/v3/`.

| ejemplo | forma que usaba | en qué acabó |
|---|---|---|
| `rpstest` | una instancia en un punto: `place(Cuadro, scale=) { 0.1 0.75 }` | invocación directa `Cuadro(at=, scale=)` (`ac2948d`) |
| `fig4-1` | reparto: `count=9` | dos `repeat` con `advance=` vertical (`8c060b6`); hoy, un `for` de `polyline` con `marker_end="arrow"` |
| `fig2-1` | línea (2 flechas) | `marker_start` y `marker_end` en la `polyline` de la figura (`df652d9`) |
| `fig2-6` → `fig2-5` | arco con `both_sides`, y línea | `arc` con marcadores en los dos extremos y `marker_start_orient="reverse"`; `polyline` con `marker_end_shift` (`df652d9`) |
| `fig6-10` | línea, con `both_sides`; 5 de ellas con `gap` | se eliminó la figura (`df652d9`), sin sustituto |
| `simulate3d/fig10-2v3` | línea (4 flechas) | se eliminó (`16bf2b9`) |
| `simulate3d/fig2-7v3` | línea con `shift` (4 flechas) | se eliminó (`16bf2b9`) |
| `orbita_polar` | arco con `at=` (2) | sigue en uso |

- **`fig4-1` pedía otra cosa.** Su fuente V1 (`LNST .02 0 9`) apila 9 flechas completas
  avanzando con la pluma; `count=9` repartía 9 instancias **a lo largo** de la línea y sin
  dibujarla. No eran equivalentes.
- **`rpstest` no era un `place`:** con un solo punto no hay línea ni tangente.
- **Sin ningún uso en esos archivos:** la forma de 3 o más puntos.
- Que una figura se eliminara no prueba que su forma de `place` sobrara: de `fig6-10` y las
  dos de `simulate3d` no hay un sustituto escrito y comprobado. En particular, `fig6-10` es
  el único caso visto que usaba `gap`.

### El número de repeticiones en V1

En `origin/v1-legacy` (`src/Parser.cpp`, casos `YLNST` y `YARCST`), el número que sigue a
`shift` repite la colocación **completa**, línea o arco más struct, avanzando con la pluma
entre copias: `LNST` mueve los dos extremos y `ARCST` el centro. El traductor lo expande bien
en `LNST`. En `ARCST` emite `count=`, que el compilador ignora, así que las repeticiones se
pierden. Ningún fixture actual lo usa en un arco, por eso ninguna prueba lo ve. El error
existe se apruebe o no el recorte.

---

## Notas para rediseñarlo (2026-12-22)

**El hueco que se ve hoy:** sembrar una struct completa a lo largo de un trayecto cualquiera,
orientada y espaciada. Se logra con un `for` y `point_at`/`angle_at`; `place` no acepta un
`&path`. Lo demás ya está cubierto: avance regular con `repeat`, una copia con
`S(at=, rotate=, scale=)`, puntas y símbolos simples con marcadores.

**Qué anotar de cada figura:**

- **dónde** van las copias: vértices, cada cierta distancia o puntos elegidos;
- **cómo se orientan**: tangente, normal o fijas;
- **qué cambia** de una a otra: tamaño, color, rótulo o la struct misma.

Si varias figuras coinciden, de ahí sale el diseño. Si cada una pide algo distinto, quizá
baste el `for`.

**Candidatas en el libro de meteorología de Ahrens.** Lista hecha de memoria, sin el libro
delante: falta confirmar cada figura, con edición y número.

| figura | qué le pediría a `place` |
|---|---|
| Las estaciones: la Tierra en cuatro puntos de su órbita | elipse con `at=`, pero con el eje siempre en la misma dirección, no según la tangente |
| Símbolos de frentes: frío, cálido, ocluido, estacionario | espaciado sobre una curva; el ocluido alterna dos símbolos del mismo lado, el estacionario en lados opuestos |
| Viento geostrófico: la parcela se desvía hasta quedar paralela a las isobaras | posiciones elegidas; la fuerza de presión fija, Coriolis gira y crece con el viento |
| Viento del gradiente alrededor de una alta y una baja | copias sobre isobaras cerradas, con fuerzas radiales |
| Ascenso orográfico de una parcela | seguir el perfil sin girar; tamaño y rótulos distintos en cada copia |
| Ciclo de vida del ciclón | los mismos frentes sobre curvas que cambian en cada etapa |

**Otras ideas, sin fuente:** dipolos o espines sobre una línea de campo (tangente más un giro
propio), átomos en una cadena o anillo (en los vértices o entre ellos), sensores o árboles
sobre un perfil de terreno (siguen la curva pero quedan verticales).

**Orden propuesto:**

1. **Las estaciones.** Toca la única forma que el recorte conservaba: el arco con `at=`
   orienta siempre a la tangente. Si se confirma, el primer requisito es poder elegir la
   orientación (tangente, normal o fija).
2. **Los frentes**, por el espaciado y la alternancia.
3. **El viento geostrófico**, que quizá marque el límite: con fuerzas distintas en cada copia,
   un `for` con una struct parametrizada puede ser más claro.

**Siguiente paso:** Alejandro revisa el libro y propone figuras en otra sesión. Cada una se
escribe primero con el lenguaje actual, para ver qué tendría que aportar `place`. Se
reconstruyen con composición propia y la procedencia en las NOTAS, sin calcar el original.

**Lo que dejó la primera figura (celdas atmosféricas de Ahrens, 2026-12-22):** salió sin `place`.
Los dientes del frente son una struct como marcador sobre `sample(&curva)`, y las celdas, una
struct con la latitud como parámetro. Apoya el recorte de este plan, que espera a que Alejandro
revise los archivos del curso.

**Límite de tiempo:** las formas que se retiren deben salir antes de congelar la gramática;
añadir capacidades puede esperar.
