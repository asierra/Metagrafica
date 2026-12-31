# Esquema del artículo para TUGboat

2026-12-22; método y referencias, 2026-12-29. Esquema, no borrador: **la prosa la escribe
Alejandro, directamente en inglés, y Claude critica** (ver «Cómo se escribe»). Va antes que los
demás artículos, porque es el único con fecha. Meta de envío: **19 de marzo de 2027** (vol. 48, núm. 1).

**Título provisional:** *MetaGráfica: figures that compute themselves, from 1988 to today*

**Tesis, en una frase:** una figura científica puede ser un documento fuente. Se escriben los
parámetros y las fórmulas, y la geometría se deduce.

**Qué debe hacer el lector al terminar:** bajar el binario, compilar una figura y contarnos
cuál no pudo hacer.

## Secciones

Extensión propuesta: 2500–3500 palabras más figuras.

| # | Sección | Qué dice | Palabras |
|---|---|---|---|
| 1 | **One number changes** | Abre con las dos versiones de `franck_condon` (`xe1` = 0.028 y 0.045). Cambia un número y se reacomoda todo el estado de abajo: el pozo, los niveles y las ondas (de 18 estados ligados a 11). El de arriba no cambia, porque tiene sus propios parámetros, y la transición sigue llegando a *v′* ≈ 6: cambia lo que depende de ese número y nada más. Figuras hechas, en `~/Dropbox/metagrafica/tugboat/figs/`. | 400 |
| 2 | **Where it comes from** | Los problemas que obligaron a cada versión: 0 (1988, láser HP), 1 (1991, gramática de dos letras), 2 (1999, EPS), 3 (2026). Los libros de cuántica y el artículo de ceniza. | 600 |
| 3 | **The language in one figure** | `quickstart` completo, comentado por partes. Después, la recursión: el listado de 1991 junto al `fractal_tree` de hoy. | 700 |
| 4 | **Typography without TeX** | La sección para este público: Latin Modern Math en los tres formatos, espaciado al estilo TeX, `\frac` con altura medida, los índices anidados, la llave que no se deforma. Y qué **no** hace: no es TeX ni compone cualquier fórmula. | 600 |
| 5 | **MetaPost, Asymptote, TikZ and this** | Tesis: **menos que aprender, a cambio de menos poder**. Primero el precio, luego la ventaja, y la misma figura en los cuatro lenguajes. Ver «La comparación». | 500 |
| 6 | **Try it, and tell us what is missing** | Descarga, tres comandos, galería. Es beta: los nombres pueden cambiar. Petición concreta: «send us a figure you could not draw». | 200 |
| – | **Uso de IA** | Nota breve, adaptada del borrador para JOSS en `plan_joss.md`. | 100 |

## La comparación (§5)

La aportación, señalada por Alejandro el 2026-12-29: la sintaxis de MetaGráfica es más simple que la
de sus rivales, aunque su poder sea más limitado.

**Qué afirmar.** Que hay menos que aprender: casi todo se escribe `qué(cómo) { dónde }`, y quien
entiende `circle(1, fill="red") { 2 3 }` puede leer casi cualquier figura. Sin tipos, módulos,
operadores de trayectoria ni preámbulo.

**Qué NO afirmar.** Que el código es más corto. Medido el 2026-12-29 con Asymptote 3.02, sin contar
comentarios ni líneas vacías:

| Figura | Asymptote | MetaGráfica |
|---|---|---|
| Área bajo e⁻ˣ (Doob y Hefferon) | 14 líneas, 343 caracteres | 18 líneas, 345 caracteres |
| `quickstart` | 13 líneas, 485 caracteres | 19 líneas, 442 caracteres |

El Asymptote de `quickstart` no lo escribió un experto. Tampoco basta con decir «es más fácil»,
porque lo dicen todos:

- Asymptote (Bowman y Hammerlindl 2008, p. 289): «Most users find the Asymptote language much
  easier to program in […] than METAPOST».
- TikZ (manual 3.1.12, p. 28): poner rótulos «is much easier
  to achieve using pgf» que en MetaPost. De sí mismo admite (p. 27) «steep learning
  curve».

**El precio, dicho por nosotros:** no resuelve ecuaciones, no calcula intersecciones de curvas, no
dibuja una función directamente (la curva se junta punto a punto con un `for`), su 3D es solo una
proyección y no compone cualquier fórmula de TeX. Enlaza con la §1: la fórmula de una intersección
la escribe el autor, que a veces es una limitación y a veces es lo que se quiere enseñar.

**Cómo mostrarlo.** Una figura pequeña en los cuatro lenguajes y sin contar líneas: que juzgue el lector.
Propuesta: un triángulo con sus medianas (código al final, en «El triángulo en los cuatro lenguajes»).
Lo ideal sería añadir lo que se vea con novatos en el taller, si es
antes de marzo.

Cuidado con lo que ya no es cierto: MetaPost viene dentro de LuaTeX, así que no es siempre un programa
externo.

## Cómo se escribe

El método es el del plan de escritura personal de Alejandro (`plan_escritura.md`, fuera de este
repo; ahí se queda también la bitácora de sesiones).

- **Claude no reescribe ni propone oraciones** salvo que se le pida para un pasaje concreto.
  Señala qué no se entiende, qué sobra, qué afirmación no está sostenida y qué oración está mal
  construida y por qué. Primero el fondo, después la oración; de 5 a 8 comentarios por pasada.
- **Sesiones de 30 a 45 minutos, un pasaje cada una.** Antes de empezar, decir en una frase qué tiene
  que lograr. Escribir de corrido, con `[??]` donde falte una palabra, y corregir en otra sesión.
- El borrador vive fuera del repo, que es público, hasta que se publique.

**Orden de escritura**, de lo fácil a lo que depende del resto:

| Orden | Sección | Por qué ahí | Leer antes |
|---|---|---|---|
| 1 | §3 El lenguaje en una figura | describe código que conoce de memoria | – |
| 2 | §2 De dónde viene | la cronología ya está resuelta | *Ciencias* 21 (1991) |
| 3 | §4 Tipografía | descriptiva; hay que explicar sin dar por sabido el motor | Jackowski et al. 2016 |
| 4 | §1 Un número cambia | la apertura sale mejor cuando el resto existe | el capítulo de Hancock sobre aperturas |
| 5 | §5 Comparación | pide lecturas | Bowman y Hammerlindl 2008; Doob y Hefferon 2012 |
| 6 | §6 Pruébalo, y la nota de IA | casi mecánicas | – |

**Antes de pasar un pasaje a revisión:**

- [ ] ¿El primer párrafo dice cuál es el problema y por qué importa?
- [ ] ¿Cada párrafo tiene una sola idea, y su primera oración la anuncia?
- [ ] ¿Cada afirmación tiene su cifra, su cita o su figura?
- [ ] ¿Hay nombres internos o pasos que solo son obvios para el autor? El lector sabe TeX; no
      sabe qué es `world_window` ni qué hubo en la versión 1.
- [ ] ¿El sujeto es quien actúa, está cerca del verbo, y la acción está en el verbo?
- [ ] ¿Lo conocido va al principio de la oración y lo nuevo al final?
- [ ] ¿Cabe en una respiración, leída en voz alta?
- [ ] Inglés: cadenas de «which», falsos amigos (*actual*, *eventual*, *sensible*), artículos,
      rellenos como «It is important to note that».

**Libros de apoyo**, un capítulo a la vez según lo que toque: Zobel, *Writing for Computer
Science* (estilo, figuras); Pinker, *The Sense of Style* (la maldición del conocimiento, antes de
la primera sesión); Hancock, *Ideas into Words* (aperturas).

## Figuras

1. **`franck_condon`, dos versiones lado a lado.** El argumento central. Del código, solo los
   cinco parámetros y las cuatro líneas de los puntos de retorno; el archivo tiene 254 líneas.
2. **`quickstart`**, con su código completo. Hecha; ahí la parábola se calcula con un `for`.
3. **`fractal_tree`**, con el listado de 1991. El impreso es un escaneo dañado: hay que
   llamarlo **reconstrucción**, no transcripción.
   Hecha, con los parámetros medidos sobre la Fig. 4 impresa: razón 0.6, ángulos 60/−60 y 65/−35, y el ancho
   reducido a 0.6 (superpuesta al escaneo, coincide hasta las ramas finas). El listado corrige tres
   erratas del impreso: `STST THETA` / `AF 0.6 0.6` por `SCST 0.6 0.6`, `O` por `0`, y `AS` por `AF`.
   ⚠️ La primera errata y la causa del ancho reducido (¿la ventana estiraba cada eje?) son **inferencias**: el código de
   esa versión ya no existe y Alejandro no lo recuerda. En el artículo, decirlo así o no decirlo.
4. **La de tipografía: `orbit`**, a partir de `gravitacion_orbita`. Hecha: fracciones, `\vec`, índices y dos
   bibliotecas por `include`; las flechas llevan rótulo, así que no dependen del color.

Las versiones para el artículo necesitan los rótulos en inglés y deben leerse en blanco y negro.
`franck_condon`, por ejemplo, hoy dice «distancia internuclear» y «energía».

**Posible cierre de la sección 2:** el artículo de 1991 dejó «para otra ocasión» los mosaicos de
Penrose (p. 32). `mosaico_penrose` cumple esa promesa 35 años después.

## Por resolver antes de escribir

1. **La cronología con MetaPost: la versión 0 es ANTERIOR.** Garduño y Adem (*Atmósfera* 1(3),
   157–172), con figuras hechas en V0, se recibió el 25 de febrero de 1988 y en forma final el
   1 de junio de 1988. Hobby anunció MetaPost en agosto de 1989 y dice haberlo empezado en 1990
   (<https://tug.org/interviews/hobby.html>). La inspiración declarada en *Ciencias* 21 (1991),
   p. 32, es otra: «sistemas de graficación estandarizados (tales como *PHIGS*)» y «el "graphics
   language" de los plotters». Ese artículo no menciona MetaPost ni METAFONT, y ya usa `%` para
   los comentarios (p. 31). **Confirmado por Alejandro
   (2026-12-22):** la inspiración fue su experiencia en graficación por computadora, y por eso la
   gramática original parecía lenguaje de máquina. Ya usaba TeX y LaTeX. PostScript influyó en la
   versión 2: misma gramática, otra implementación y un lenguaje más rico. Nunca usó MetaPost,
   solo sabía que existía; decirlo así en la sección 5. Los README, `paper/paper.md` y
   `CLAUDE.md` ya están corregidos.
   **Cuaderno de 1987** (hallado por Alejandro el 2026-12-22): notas sobre las gráficas del
   artículo de *Atmósfera*, código de máquina para la impresora láser, matrices de
   transformación, ecuaciones y rendering, junto a notas de clase: aún era estudiante. **No
   menciona el programa**, así que respalda «los fundamentos son de 1987», no «MetaGráfica es de
   1987». La versión 0 sigue siendo de 1988. Una página con el código de la impresora sería una
   buena figura para la sección 2.
2. **«Idéntico byte a byte».** `release.yml` compara Linux, Windows y macOS en cada release y no
   publica si difieren. Citar la cifra de archivos del release que describa el artículo, no la
   de documentos viejos (el «93» de `plan_promocion.md` ya cambió).
3. **Release.** Que la versión descrita en el artículo sea una publicada y descargable, y que
   todo el código impreso compile con ella.
4. **Carta corta a los editores**, antes de redactar. Borrador al final de este archivo.

A favor de la primera pregunta de la carta hay un precedente: Bowman y Hammerlindl presentaron **Asymptote**
en TUGboat en 2008. Asymptote sí se integra con TeX, así que no es un caso idéntico. Conviene
leerlo como modelo y citarlo (ver «Referencias»).

## Referencias

Los PDF de los rivales están en `~/Dropbox/metagrafica/referencias/`. Las que ya están en
`paper/paper.bib` se toman de ahí. «Por comprobar» = salió de un buscador;
falta verla en el índice de TUGboat.

| Para | Referencia | Estado |
|---|---|---|
| §2 | Garduño y Adem, *Atmósfera* 1(3), 1988, 157–172 | en `paper.bib` |
| §2 | Aguilar Sierra, *Ciencias* 21, 1991, 29–33 | en `paper.bib` |
| §2 | de la Peña, 1991 y 2006; de la Peña y Villavicencio, 2003; Cetto y de la Peña, 2025 | en `paper.bib`; faltan los ISBN de 1991 y 2006 |
| §2 | Jiménez-Escudero et al., *J. Appl. Volcanol.* 15:21, 2026 | en `paper.bib` |
| §2 | D'Andrea, *A Guide to Penrose Tilings*, Springer, 2023 | si se cierra con Penrose |
| §4 | Jackowski, Strzelczyk y Pianowski, «GUST e-foundry font projects», *TUGboat* 37(3), 2016, desde la 317 | por comprobar |
| §4 | Paquete `lm-math`, <https://ctan.org/pkg/lm-math> | la fuente que se incrusta |
| §4 | Knuth, *The TeXbook*, apéndice G | por comprobar: el espaciado y los índices siguen sus reglas solo en parte |
| §5 | Hobby, «A METAFONT-like System with PostScript Output», *TUGboat* 10(4), 1989, 505–512 | en `paper.bib` |
| §5 | Hobby, «Smooth, easy to compute interpolating splines», *Discrete Comput. Geom.* 1, 1986, 123–140, doi:10.1007/BF02187690 | falta en `paper.bib`; son las curvas que `smooth` **no** usa |
| §5 | Bowman y Hammerlindl, «Asymptote: A vector graphics language», *TUGboat* 29(2), 2008, 288–294 | en `paper.bib` |
| §5 | Bowman, «Asymptote: Interactive TeX-aware 3D vector graphics», *TUGboat* 31(2), 2010, desde la 203 | por comprobar; solo si se habla de 3D |
| §5 | Doob y Hefferon, «Approaching Asymptote», *TUGboat* 33(2), 2012, desde la 213 | comprobada en el PDF; compara Asymptote con MetaPost, TikZ y PSTricks: modelo para la §5 |
| §5 | Höppner, «A short introduction to METAPOST», *TUGboat* 30(2), 2009, desde la 209 | comprobada en el PDF; falta en `paper.bib` |
| §5 | Tantau, manual de TikZ y PGF, 3.1.12 | en `paper.bib`; revisar la versión al enviar |

⚠️ Hasta el 2026-12-29 este plan enlazaba `tb98bowman.pdf` como el artículo de 2008. Ése es el de 2010.

## Reparto con JOSS

| | TUGboat | JOSS |
|---|---|---|
| Centro | el lenguaje, su historia y la tipografía | el software, su necesidad y su impacto |
| Pruebas y arquitectura | un párrafo | sección propia |
| Evidencia de uso | parte de la historia | sección propia, con todas las citas |
| Figuras | cuatro, con código | una o dos |

No se copia texto de uno a otro, y el segundo cita al primero. El ensayo
`docs/computing_instead_of_measuring.md` ya desarrolla en inglés la idea de la sección 1: sirve
de base, pero está publicado, así que hay que reescribirlo y mencionarlo.

## Calendario

| Fecha | Qué |
|---|---|
| 4 al 15 de enero | carta a los editores; §3 |
| 18 al 29 de enero | §2; figuras con rótulos en inglés |
| 1 al 12 de febrero | §4 y §1 |
| 12 de febrero | **punto de control:** si falta más de la mitad, terminar en español y traducir |
| 15 al 26 de febrero | §5, §6 y nota de IA: borrador completo |
| 1 al 12 de marzo | revisión; un lector ajeno; formato de TUGboat |
| 19 de marzo | envío |

Cuenta de partida: unas 3000 palabras a 250 por sesión son 12 sesiones de borrador, y quizá el doble
de revisión. A cinco por semana, unas siete semanas. El ritmo real se ve en la §3.

## Lo que dice TUGboat

Consultado el 2026-12-22 **a través de un buscador**: `tug.org` rechaza la lectura automática.
Fuente principal: <https://tug.org/TUGboat/location.html>.

- **Cierre del vol. 48, núm. 1: 19 de marzo de 2027.** Coincide en la página de autores y en la
  principal. Dicen además que perder un cierre no es grave: siempre hay otro número.
- **Revisión:** voluntarios y editores revisan los envíos, pero se considera experto al autor.
- **Derechos:** los conserva el autor; enviar da permiso de publicar en papel y en línea.
- **DOI:** los artículos recientes lo llevan (prefijo `10.47397/tb`).
- **IA:** hay un apartado «AI policy» en la página **principal**, <https://www.tug.org/tugboat/>,
  no en la de autores. El autor humano responde por todo. Pulir prosa o corregir el inglés se
  acepta sin declararlo. Una contribución **sustantiva** de la IA sí se declara, en el artículo o
  en el correo de envío, diciendo qué partes escribió cada quien; los editores deciden caso por
  caso. El texto completo (leído el
  2026-12-22) no menciona la traducción ni el software desarrollado con IA: lo que haya de ambos se declara. La sección «Uso de IA» se mantiene.
  Con el método actual queda por declarar el software; de la prosa, que la IA solo dio comentarios. Si
  al final se traduce algo, se declara también.
- **Formato:** macros incluidas en TeX Live y MiKTeX; prefieren BibTeX.
- **Extensión:** según el tema; piden no dejar la última página a medias.

Sin respuesta: si les interesan herramientas ajenas a TeX, el color y el envío posterior a JOSS.

## Carta a los editores (borrador, sin enviar)

La manda Alejandro. Las fechas de la carta salen del cuaderno de 1987 (ver «Por resolver», 1).

> **To:** TUGboat@tug.org
> **Subject:** Article proposal: MetaGráfica, a descriptive language for figures
>
> Dear editors,
>
> I would like to propose an article for TUGboat 48:1 about MetaGráfica, a small language for
> scientific figures. It grew out of work I did in 1987, as a student in Mexico, programming a
> laser printer in machine code to draw the figures of a research paper. The first version dates
> from 1988, and later ones have produced figures for several quantum mechanics textbooks, most
> recently *Quantum Mechanics: A Physical Approach* by Cetto and de la Peña (Cambridge, 2025).
>
> A figure is a source file: you write the parameters and formulas, and the geometry follows.
> The current version is free software (GPL) and still in beta. It produces EPS, SVG and PDF,
> and sets mathematical labels in Latin Modern Math without needing a TeX installation. The
> article would cover its history, the language, its typography, and an honest comparison with
> MetaPost, Asymptote and TikZ.
>
> Gallery: https://asierra.github.io/Metagrafica/docs/gallery.html
>
> I have three questions:
>
> 1. MetaGráfica is not part of TeX, although its figures are meant for documents such as those
>    made with LaTeX. Would it be of interest to your readers?
> 2. Can figures be in color?
> 3. I plan to submit a separate, different paper about the software to the Journal of Open
>    Source Software. Would that be a problem?
>
> Regarding your AI policy: I would write the article myself, in English, using AI only for
> comments on my drafts. The current version of the software was developed with AI assistance,
> and I would say so in the article.
>
> Best regards,
> Alejandro Aguilar Sierra
> Universidad Nacional Autónoma de México

## El triángulo en los cuatro lenguajes

Compilados y comparados a la vista el 2026-12-29: los cuatro dan el mismo dibujo. MetaPost 2.10,
Asymptote 3.02, TikZ 3.1 y MetaGráfica 3.2 en desarrollo. Los fuentes y sus PDF están con las demás figuras, en
`~/Dropbox/metagrafica/tugboat/figs/` (`make.sh comparar`); ninguna línea pasa de 47 caracteres, lo que cabe en una columna.

Lo que enseña: los otros **calculan** el cruce de dos medianas; MetaGráfica no puede, y el autor escribe que el
baricentro está a 2/3 de la mediana. Es el precio de la §5 y el argumento de la §1, en una línea. En lo demás
también se ve que `point_at` hace el papel de `.5[z0,z1]`.

MetaPost:

```text
outputtemplate := "triangle-mp.mps";
prologues := 3;
beginfig(1);
pickup pencircle scaled 1bp;
path p[];
z0 = origin;
z1 - z0 = 3cm*right;
z2 - z0 = 2.7cm*dir(40);
p0 = z0--z1--z2--cycle;
p1 = .5[z0,z1]--z2;
p2 = .5[z1,z2]--z0;
p3 = .5[z2,z0]--z1;
draw p1 withcolor blue;
draw p2 withcolor blue;
draw p3 withcolor blue;
draw p1 intersectionpoint p2
  withpen pencircle scaled 3bp;
draw p0;
endfig;
end
```

Asymptote:

```text
unitsize(1cm);
defaultpen(linewidth(1bp));
pair z0 = (0,0);
pair z1 = z0 + (3,0);
pair z2 = z0 + 2.7*dir(40);
path p1 = (z0+z1)/2 -- z2;
path p2 = (z1+z2)/2 -- z0;
path p3 = (z2+z0)/2 -- z1;
draw(p1, blue);
draw(p2, blue);
draw(p3, blue);
dot(intersectionpoint(p1, p2), linewidth(3bp));
draw(z0--z1--z2--cycle);
```

TikZ:

```text
\documentclass[tikz]{standalone}
\usetikzlibrary{calc}
\begin{document}
\begin{tikzpicture}[line width=1bp]
  \coordinate (z0) at (0,0);
  \coordinate (z1) at (3,0);
  \coordinate (z2) at (40:2.7);
  \coordinate (m1) at ($(z0)!.5!(z1)$);
  \coordinate (m2) at ($(z1)!.5!(z2)$);
  \coordinate (m3) at ($(z2)!.5!(z0)$);
  \draw[blue] (m1) -- (z2) (m2) -- (z0)
    (m3) -- (z1);
  \fill (intersection of m1--z2 and m2--z0)
    circle (1.5bp);
  \draw (z0) -- (z1) -- (z2) -- cycle;
\end{tikzpicture}
\end{document}
```

MetaGráfica:

```octave
display_size 3.2 1.94
world_window -0.1 3.1 -0.1 1.84
line_width 1
A = (0, 0)
B = (3, 0)
C = (2.7*cos(rad(40)), 2.7*sin(rad(40)))
path ab = { A B }
path bc = { B C }
path ca = { C A }
path median = { C point_at(&ab, 0.5) }
color "blue"
polyline(&median)
polyline { A point_at(&bc, 0.5) }
polyline { B point_at(&ca, 0.5) }
color "black"
dot(1.5) { point_at(&median, 2/3) }
polyline(closed=true) { A B C }
```
