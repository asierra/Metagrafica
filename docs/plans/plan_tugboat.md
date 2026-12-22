# Esquema del artículo para TUGboat

2026-12-22. Esquema, no borrador: la prosa la escribe Alejandro y se traduce al inglés
después. Meta de envío: **19 de marzo de 2027** (vol. 48, núm. 1).

**Título provisional:** *MetaGráfica: figures that compute themselves, from 1988 to today*

**Tesis, en una frase:** una figura científica puede ser un documento fuente. Se escriben los
parámetros y las fórmulas, y la geometría se deduce.

**Qué debe hacer el lector al terminar:** bajar el binario, compilar una figura y contarnos
cuál no pudo hacer.

## Secciones

Extensión propuesta: 2500–3500 palabras más figuras.

| # | Sección | Qué dice | Palabras |
|---|---|---|---|
| 1 | **One number changes** | Abre con las dos versiones de `franck_condon` (`xe1` = 0.028 y 0.045). Cambia un número y se reacomodan el pozo, los niveles, las ondas y la transición. | 400 |
| 2 | **Where it comes from** | Los problemas que obligaron a cada versión: 0 (1988, láser HP), 1 (1991, gramática de dos letras), 2 (1999, EPS), 3 (2026). Los libros de cuántica y el artículo de ceniza. | 600 |
| 3 | **The language in one figure** | `quickstart` completo, comentado por partes. Después, la recursión: el listado de 1991 junto al `fractal_tree` de hoy. | 700 |
| 4 | **Typography without TeX** | La sección para este público: Latin Modern Math en los tres formatos, espaciado al estilo TeX, `\frac` con altura medida, la llave que no se deforma. Y qué **no** hace: no es TeX ni compone cualquier fórmula. | 600 |
| 5 | **MetaPost, Asymptote, TikZ and this** | Comparación honesta. Ellos: ecuaciones, trayectorias de Hobby, tipografía de TeX completa, paquetes y comunidad. MetaGráfica: un ejecutable sin TeX, y EPS, SVG y PDF del mismo fuente. | 500 |
| 6 | **Try it, and tell us what is missing** | Descarga, tres comandos, galería. Es beta: los nombres pueden cambiar. Petición concreta: «send us a figure you could not draw». | 200 |
| – | **Uso de IA** | Nota breve, adaptada del borrador para JOSS en `PENDIENTES.md`. | 100 |

## Figuras

1. **`franck_condon`, dos versiones lado a lado.** El argumento central. Del código, solo los
   cinco parámetros y las cuatro líneas de los puntos de retorno; el archivo tiene 254 líneas.
2. **`quickstart`**, con su código completo.
3. **`fractal_tree`**, con el listado de 1991. El impreso es un escaneo dañado: hay que
   llamarlo **reconstrucción**, no transcripción.
4. **Una de tipografía:** `gravitacion_orbita` (usa `\frac`) o `reflectancia_vegetacion` (usa
   `brace`).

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
leerlo como modelo y citarlo: <https://www.math.ualberta.ca/~bowman/publications/tb98bowman.pdf>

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
| primera mitad de enero | resolver la cronología y escribir a los editores |
| fin de enero | figuras en inglés; secciones 1 y 3 |
| mediados de febrero | borrador completo en español |
| principios de marzo | traducción, formato de TUGboat, prueba con un lector ajeno |
| 19 de marzo | envío |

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
  2026-12-22) no menciona la traducción ni el software desarrollado con IA: se declaran ambos. La sección «Uso de IA» se mantiene.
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
> Regarding your AI policy: I would write the article in Spanish and translate it with AI
> assistance, checking the result myself. The current version of the software was also developed
> with AI assistance. I would state both in the article.
>
> Best regards,
> Alejandro Aguilar Sierra
> Universidad Nacional Autónoma de México
