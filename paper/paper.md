---
title: 'MetaGráfica: a descriptive language for technical and scientific figures'
tags:
  - C++
  - vector graphics
  - scientific figures
  - domain-specific language
  - PostScript
  - SVG
  - PDF
authors:
  - name: Alejandro Aguilar Sierra
    orcid: 0000-0003-1018-8521
    corresponding: true
    affiliation: 1
affiliations:
  # UNAM a secas a propósito: la evidencia viene de varios institutos (IF, ICAyCC, IGg).
  - name: Universidad Nacional Autónoma de México, Mexico City, Mexico
    index: 1
    ror: 01tmp8f25
date: 8 December 2026  # provisional: se pone la fecha real al enviar a JOSS
bibliography: paper.bib
---

<!--
ANDAMIAJE (2026-12-08). La prosa la escribe Alejandro; aquí solo hay estructura,
notas de qué va en cada sección y las claves de cita ya verificadas en paper.bib.
Las notas son comentarios HTML: no salen en el PDF de JOSS y se borran al redactar.

Límite de JOSS: 750–1750 palabras (svgdigitizer, la plantilla, ronda las 1650).
Compilar el borrador localmente (necesita docker):
  docker run --rm -v "$PWD":/data -u $(id -u):$(id -g) openjournals/inara \
    -o pdf,crossref paper/paper.md
-->

# Summary

<!--
Para un lector no especialista, un párrafo o dos: qué es (un lenguaje descriptivo de
gráficos vectoriales 2D y su compilador `mg`), qué produce (EPS, SVG y PDF desde el mismo
fuente) y para quién (figuras de libros y artículos científicos). La figura es código
fuente: se versiona, se compara con diff y se parametriza.
-->

# Statement of Need

<!--
El problema que resuelve y para quién. Ideas del plan (PENDIENTES.md):
- Figuras PARAMÉTRICAS que se recalculan solas: se dan los parámetros físicos y la
  geometría se deduce (galería: «Figuras que se calculan solas»; orbita_polar,
  franck_condon).
- Tipografía matemática integrada (LM Math) sin depender de una instalación de TeX.
- Una sola fuente, tres formatos, salida idéntica byte a byte entre Linux, Windows y macOS.
- El usuario objetivo: autores de libros de texto y artículos de física y ciencias de la
  Tierra.
-->

# State of the Field

<!--
Frente a qué existe y por qué construir esto en vez de contribuir a otro proyecto (JOSS lo
pregunta explícitamente: «build vs. contribute»).
- MetaPost [@hobby_1989_metapost]: contemporáneo, NO la inspiración (V0 es de 1988). La
  inspiración fueron PHIGS y los lenguajes de plotter [@aguilarsierra_1991_metagrafic, p. 32];
  PostScript influyó en la versión 2. Alejandro nunca usó MetaPost; sí usaba TeX y LaTeX.
- Asymptote [@bowman_2008_asymptote] y TikZ/PGF [@tantau_tikz]: atados a TeX.
- matplotlib [@hunter_2007_matplotlib]: orientado a datos, imperativo; la Fig. 3 de ceniza
  se portó de matplotlib a MetaGráfica (ver Research Impact).
- La continuidad histórica, con la numeración del README (0/1/2/3; el número mayor cambia
  cuando cambia lo que ve el usuario —lenguaje o salida—, no la implementación):
  versión 0 de 1988 (Pascal + ensamblador, control directo de una láser HP), documentada
  en Ciencias en 1991 [@aguilarsierra_1991_metagrafic]; versión 1 de 1991 (C), que estrena
  la gramática de dos letras con cambios motivados por el libro de De la Peña —el código
  de la 0 no es compatible con ella—; versión 2 de 1999–2024 (C++, EPS), misma gramática.
  Las versiones 1 y 2 hicieron las figuras de los libros [@delapena_1991_imq;
  @delapena_2003_problemas; @delapena_2006_imq; @cetto_2025_quantum]; versión 3 (2026): gramática nueva y salida EPS/SVG/PDF.
  La reimplementación de 2024 (`v2024.37-beta`) sigue siendo versión 2: el lenguaje no
  cambió. Si se menciona la rama `v1-legacy`, aclarar que conserva la versión 2 («V1» es
  el nombre interno de la gramática de dos letras, no de una versión del programa).
-->

# Software Design

<!--
Las decisiones de arquitectura y sus compromisos:
- Pipeline: lexer (flex) → parser de descenso recursivo → árbol de GraphicsItem → tres
  backends (EPS, SVG, PDF vía libharu [@libharu]) sobre una máquina de estados común.
- Espacio isométrico por construcción; el arco/elipse viaja como marco afín (centro +
  semidiámetros conjugados), la única forma cerrada bajo afinidad.
- C++14 sin excepciones ni RTTI; sin dependencias en tiempo de ejecución.
- Pruebas: diez compuertas, cada una para una clase distinta de fallo (golden por bytes,
  Ghostscript, paridad entre backends, negativas, documentación ejecutable, citas…), CI en
  cada push.
-->

# Research Impact Statement

<!--
La evidencia de uso (la compuerta que tumbó a hpsatviews):
- *Quantum Mechanics* (Cambridge UP, 2025) [@cetto_2025_quantum]: los agradecimientos
  nombran MetaGráfica; adopción EXTERNA, hecha con la versión 2. El corpus reproduce figuras de esa
  edición con su número (fig2-1, fig4-4, fig6-4…).
- Fig. 3 de @jimenezescudero_2026_ash, hecha con V3; su fuente está en
  `examples/ceniza_volcanica.mg`. ⚠️ Avisar en una línea que la impresa pasó por la edición
  de la revista y no es byte a byte la salida de `mg`.
- Tres libros de texto en español (1991, 2003, 2006) cuyos agradecimientos nombran
  MetaGráfica [@delapena_1991_imq; @delapena_2003_problemas; @delapena_2006_imq]:
  35 años de uso continuo en publicaciones.
- El uso en investigación arranca con V0: las figuras de @garduno_1988_longwave
  (*Atmósfera*, 1988, CCA-UNAM) se hicieron con ella. Así la evidencia de investigación
  abre y cierra la historia: un artículo de 1988 con V0 y uno de 2026 con V3.
  Sus agradecimientos (p. 171) lo respaldan: «assistance in the programming, laser
  grafication and numerical computations». «Laser grafication» es justo lo que hacía V0
  (controlar la memoria de una láser HP); la conexión con MetaGráfica conviene explicarla
  en una línea, porque el agradecimiento no nombra el programa.
- Uso docente: figuras para un curso (elevacion_solar, reflectancia_vegetacion,
  multietapa).
- Si el taller da usuarios o issues externos antes de enviar, van aquí.
-->

# AI Usage Disclosure

<!--
OBLIGATORIA. El borrador acordado el 2026-11-24 está en PENDIENTES.md, en el ítem
«Publicar MetaGráfica en JOSS» → «Borrador de la AI Usage Disclosure». Pegarlo aquí y
revisar las cifras de commits (321 de 480 al 2026-11-24) contra el historial del día del
envío.
-->

# Acknowledgements

<!-- PENDIENTE -->

# References
