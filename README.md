# MetaGráfica

![C++ Standard](https://img.shields.io/badge/C%2B%2B-14-blue.svg)
![License](https://img.shields.io/badge/License-GPL%203.0-green.svg)
![Version](https://img.shields.io/badge/version-3.2.0--beta-orange.svg)

**English** · [Español](README.es.md)

**A descriptive graphics language for high-quality technical and scientific figures.**

You describe *what the figure is* — points, paths, structures, transformations — and
`mg` compiles it to any of **EPS**, **SVG** or **PDF**, for print or online publishing.
No GUI, no mouse needed: a figure is source code, so it can be versioned, diffed,
parameterized and regenerated.

It was created for the figures of scientific publications — among them Ana María Cetto and
Luis de la Peña's quantum mechanics textbooks — and has been in use for nearly four decades.

**→ [See the gallery](https://asierra.github.io/Metagrafica/docs/gallery.html)** — every
example figure, each one next to the source that draws it.

## Quick start

Nothing beats an example for a first impression of the language.

<!-- mg-cita: examples/quickstart.mg -->
```octave
display_size 9 5.5
font_size 9
world_window -2 11 -1.5 5.5

plot(x=(0,10), y=(0,100), box=(0,0, 9,4.5), grid=true) {
    line_width 0.8
    polyline { 0 0  1 1  2 4  3 9  4 16  5 25  6 36  7 49  8 64  9 81  10 100 }
    marker(size=4, shape="cross") {
        0.9 10.0
        2.5 15.0
        4.2 30.0
        6.75 60.2
    }
    legend(at="top-left", fill="white", margin=10, sample_width=20, gap=5, font_size=8) {
        entry("Theoretical") { polyline { 0 0.5  1 0.5 } }
        entry("Experimental") { marker(3, shape="cross", color="black") { 0.5 0.5 } }
    }
    xaxis(step=2, label="x")
    yaxis(step=25, label="$y = x^2$")
}
```

```bash
bin/mg examples/quickstart.mg quickstart.svg
```

![y = x² plotted by MetaGráfica](docs/img/quickstart.svg)

That is the whole file ([`examples/quickstart.mg`](examples/quickstart.mg)). `plot` maps
**data units** onto a physical box in centimetres; the axes inherit the `x=`/`y=` ranges
and label themselves. The `$…$` in the axis label is math markup (a LaTeX subset) —
MetaGráfica embeds a TeX font for Greek letters, symbols, superscripts and subscripts.

## Illustrations

It shines at plots, but MetaGráfica is just as capable at **illustrations** — apparatus
diagrams, sketches, anything a paper needs — and that is where structures, placement
along arcs, arrows and math labels stand out:

![Electron diffraction apparatus](docs/img/fig2-5.svg)

> Figure 2.5 of Ana María Cetto & Luis de la Peña, *Quantum Mechanics: A Physical
> Approach*, Cambridge University Press, 2025.
> [doi:10.1017/9781009679633](https://doi.org/10.1017/9781009679633) — reproduced here
> as [`examples/fig2-5.mg`](examples/fig2-5.mg), the source that typeset it.

Under 60 lines of MetaGráfica: the detector is a `struct` (a grouping of several graphics
elements) placed at 37°, the beam and detector-swing arrows are markers that **orient
themselves** to their line or arc — no angles or positions worked out by hand — and `φ`
is set in Latin Modern Math.

## Recursion

A structure can contain **itself**. Both trees below are the same four-line structure —a
trunk with two smaller copies of itself at its tip— invoked twice with different branch
angles; each is 511 segments:

![Fractal trees](docs/img/fractal_tree.svg)

> Figure 4 of A. Aguilar Sierra, *Metagrafic: hacia un lenguaje para la graficación por
> computadora*, Ciencias **21**, 1991 — reconstructed as
> [`examples/fractal_tree.mg`](examples/fractal_tree.mg) from the listing printed in its
> appendix.

The stop condition is an ordinary `if`; `max_depth` is the safety net, and it is the one
piece that 1991 could not do without — that language had no conditionals, so the depth
limit was the *only* thing that ended the recursion.

## A figure with parameters

Versioning a figure or diffing it is easy to picture. **Parameterizing** one is not, and it
is the claim at the top of this page that no drawing tool can match — in an SVG there is no
number to change. [`examples/franck_condon.mg`](examples/franck_condon.mg) draws two Morse
potentials with their vibrational levels and their wave functions, and **nothing in it is
measured**: you give five numbers per electronic state and the rest is closed form.

<!-- mg-cita: examples/franck_condon.mg -->
```octave
a1  = 1.8            % range of the potential
re1 = 1.15           % equilibrium distance
we1 = 0.56           % vibrational frequency
xe1 = 0.028          % anharmonicity
D1  = we1/(4*xe1)    % depth — follows from the two above
```

A vibrational level is then drawn between its own turning points, and those two points are
worked out from its energy:

<!-- mg-cita: examples/franck_condon.mg -->
```octave
Ev(v, we, xe) = we*(v+0.5) - we*xe*(v+0.5)*(v+0.5)    % energy of level v

E  = Ev(v, we, xe)
s  = sqrt(E/D)
rm = re - ln(1+s)/a
rp = re - ln(1-s)/a
```

`rm` and `rp` are not coordinates; they are the formula. They also set the width of the wave
drawn between them, so the wavefunction inherits the level's geometry with nothing measured
by hand.

**The proof is changing one number.** Both figures below come from the same file, with a
single character different between them — the anharmonicity `xe1`, from `0.028` to `0.045`:

| `xe1 = 0.028` | `xe1 = 0.045` |
|:---:|:---:|
| ![Franck-Condon with anharmonicity 0.028](docs/img/franck_condon.svg) | ![The same figure with anharmonicity 0.045](docs/img/franck_condon_anarm.svg) |

The well gets shallower (`D` goes from 5.0 to 3.1), the dissociation line drops with it, the
levels spread out and crowd together sooner, the waves readjust to their new turning points,
and the number of bound states falls from v = 17 to v = 10, because `vmax = 1/(2·xe) − ½`.
None of that is written in the file: the **formulas** are, and the figure is what follows
from them.

The detail that best sums it up is that the vertical Franck-Condon transition —the one the
principle is named after— lands on level v′≈6 of the excited state **without anyone putting
it there**. It comes out of the offset between the two equilibrium distances (`re1 = 1.15`
against `re2 = 1.48`). Move the wells closer and the transition shifts by itself to the
level it belongs on.

**[Computing instead of measuring](docs/computing_instead_of_measuring.md)** develops the
case: figures whose geometry comes out of the formulas rather than out of measuring a
drawing.

## Text and mathematics

Source files are **UTF-8**.

**Mathematics is Unicode from end to end.** Greek, operators, relations, arrows, italic
variables and upright digits all travel as codepoints and are set in **Latin Modern
Math**, which `mg` embeds in the output — the same typeface TeX produces, and identical
across the three backends. A figure needs no fonts installed to render elsewhere.

**Running text covers the whole repertoire of the standard PostScript fonts**: accented
Latin, `¿¡ «» ° × ± µ`, and the typographic punctuation those fonts have always carried
but that Latin-1 could not name — “curly quotes”, ‘single’ ones, en and em dashes,
ellipses, bullets, daggers, ‰, ™, €, œ. Each backend resolves them natively: SVG emits
UTF-8, PDF its own encoding, EPS a custom encoding vector.

**The ceiling is the font's repertoire, not the encoding.** Other writing systems —
Greek *prose*, Cyrillic, CJK, or Vietnamese tone marks — are dropped with a warning that
names the character, because the glyph simply is not in the font. Supporting them means
embedding a Unicode text font, the way Latin Modern Math is embedded for mathematics.
Greek in *mathematics* works today: write `$\alpha$`, not a literal α.

## Pseudo-3D scenes

You describe the **space**, not the projection. `view3d` fixes the camera once for the whole
figure, `plane3d` turns ordinary 2-D drawing into drawing *on a plane of the scene*, and
`xyz()` places a point that belongs to no plane at all.

```octave
view3d(azimuth=35, elevation=25)

plane3d(u=[1, 0, 0], v=[0, 0, 1]) {
    circle(1) { 0 0 }        % comes out as the exact ellipse of its projection
}
polyline(dash="dotted") { xyz(0,0,0)  xyz(0,1.5,0) }
```

![Solid angle subtended by a spherical cap](docs/img/angulo_solido.svg)

Every meridian, every parallel and the rim of the cap above is a **circle of the space**, and
not one semi-axis is computed anywhere: a `circle` drawn inside a `plane3d` projects to the
right ellipse on its own. The whole 2-D language keeps working in there — `sine`, fills,
markers, arcs, text — so a wave drawn on a plane is just a `sine`
([`onda_electromagnetica.mg`](examples/onda_electromagnetica.mg)).

It is deliberately **pseudo**-3D: there is no hidden-surface engine and no lighting model.
What is in front of what is decided in the source, in closed form, which is what a book figure
usually wants anyway — [`irradiancia.mg`](examples/irradiancia.mg) computes the silhouette of a
cone as the tangents from a point to the rim of a disc, and
[`seccion_eficaz.mg`](examples/seccion_eficaz.mg) builds its solids of revolution from
[`lib/pseudo3d.mg`](lib/pseudo3d.mg). Changing `azimuth` or `elevation` moves the entire figure
together. The details are in [§13 of the reference](docs/reference.md).

## The language in one minute

A **point** is a pair of coordinates; a **path** is a list of points. Every primitive
takes a path in `{ }` and its style in `( )`:

```octave
polyline { 0 0  1 2  3 1 }              % open polyline
polyline(closed=true) { 0 0  1 0  1 1 } % closed outline
polygon { 0 0  1 0  1 1 }               % filled
circle(2) { 5 5  9 5 }                  % one circle per point
rectangle(fill="steelblue") { 0 0  4 3 }
text("mass $m_e$", align="center") { 5 1 }
```

**Structures** are the heart of the language: you can group different graphics elements
together with their attributes and place, scale, rotate and repeat them as a unit, in
homogeneous coordinates, using just their name.

```octave
struct Square() {
	circle(0.5) { 0 0 }
    polyline(closed=true) { -1 -1  1 -1  1 1  -1 1 }
}

for i = 0 to 11 {
    Square(rotate = i*7.5, scale = 1 + i*0.35)
}
```

The language reference is **[`docs/reference.md`](docs/reference.md)** — read it straight
through, or dip in while building a figure. `man mg` is a shorter terminal version, and the
exhaustive design spec (in Spanish) is [`especificacion_mg.md`](especificacion_mg.md).
MetaGráfica is deliberately **not** a general-purpose programming language: it has variables,
expressions, `for` and `if`, logical expressions, and not much more.

## Why not TikZ or matplotlib?

Because they answer different questions, and it is worth being clear about the one MG does
not answer.

**matplotlib**, gnuplot, NCL — they start from *data*: you have an array and you want to see
it. MG does not analyse data (`polybar` takes intervals already counted, not observations),
has no statistics and no interactivity. If your figure is a view of a dataset, use those.

**TikZ** is the real neighbour: declarative too, figure-as-source too, same readers. It is
already installed on every TeX system and has a decade of packages MG will never have. What
MG offers instead is that it drags no LaTeX along — the whole example corpus, 40 figures,
compiles in **about 0.15 s** — that one source produces EPS, SVG *and* PDF, and that a figure is a
standalone document rather than a fragment of a paper.

MG is for the third case: **you know exactly what the figure has to be, and you need it
precise, reproducible and parameterised.** A textbook illustration, an apparatus diagram, a
curve derived from a formula instead of measured on screen.

## Building

```bash
make                 # builds bin/mg and the man page
sudo make install    # optional: puts mg on your PATH
```

Without root, `make install PREFIX=~/.local` works the same way: the binary is rebuilt so
that `include` looks for the library under that prefix.

To check that everything works, run the test gates. Goldens are not kept in git, so on a
fresh clone the first run is `capture` (details in [`CONTRIBUTING.md`](CONTRIBUTING.md)):

```bash
bash test/run.sh capture
```

### Windows

The easiest way is not to build at all: each release ships a **`mg.exe`** in
[Releases](https://github.com/asierra/Metagrafica/releases). Unzip it anywhere and run it —
no installer, no DLLs; `lib/` just has to stay next to the executable, which is where the
binary looks for the `include` library.

To build it yourself, cross-compile from Linux with MinGW-w64, which is how the 1999 version
was built too:

```bash
sudo apt install mingw-w64 libz-mingw-w64-dev
make CROSS=x86_64-w64-mingw32          # → bin/mg.exe, statically linked
```

Requires a C++14 compiler (`clang++` or `g++`), GNU `make`, and **zlib**. The library for
PDF output, [libharu](http://libharu.org/), is vendored in `third_party/`. Two more tools
are optional: `flex`, needed only if you modify the lexer (the generated one is in the
repository), and `pandoc`, only for the man page — without it `make` still builds the
binary and says so.

## Usage

The output format is chosen by the **extension** of the output file:

```bash
bin/mg figure.mg              # → figure.pdf
bin/mg figure.mg out.svg      # → SVG
bin/mg figure.mg out.eps      # → EPS
```

| flag | |
|---|---|
| `-h` | help |
| `-v` | version |

## Examples

The **[gallery](https://asierra.github.io/Metagrafica/docs/gallery.html)** shows every one
of them rendered, with its source.

[`examples/`](examples/) holds the working corpus, where you can see the different
features in action — every file there compiles with the current binary and is checked on
every change:

```bash
bin/mg examples/fig6-4.mg out.svg
```

| | |
|---|---|
| `quickstart.mg` | the figure above |
| `fig2-5.mg` | the illustration above (structures, arcs, arrows) |
| `fig6-4.mg` | **log** axis, math labels, data annotations |
| `fig4-4.mg` | three panels, interior axes, analytic curves |
| `franck_condon.mg`, `turning_points.mg` | **fully computed figures**: you give the physical parameters and the geometry follows |
| `fig_polybar.mg` | bar histogram with hatching |
| `fractal_tree.mg` | **recursion**: a structure that contains itself |
| `angulo_solido.mg`, `onda_electromagnetica.mg` | **pseudo-3D**: `view3d`, `plane3d`, `xyz()` |
| `irradiancia.mg`, `seccion_eficaz.mg` | pseudo-3D with **computed silhouettes** and solids of revolution |
| `camaras.mg` | one box under six **cameras**: axonometric and oblique |
| `espectro.mg` | **gradient** fills |
| `primitives.mg`, `fill_styles.mg`, `line_patterns.mg` | reference sheets |

## Writing figures with an AI assistant

If you use a coding agent, [`skills/figuras-mg/`](skills/figuras-mg/) is the context to give it:
the hard rules of the language — each one a **measured** mistake, not a precaution — plus the
review checklist for the step no compiler performs, deciding whether the figure is actually
right.

If you installed with `make install`, **link it rather than copying it** — a copy falls behind
with nothing to warn you, and a link updates itself with every install:

```bash
mkdir -p ~/.claude/skills
ln -sfn /usr/local/share/metagrafica/skills/figuras-mg ~/.claude/skills/figuras-mg
```

At user level it is available in every project, and **outside any folder you sync** — a symlink
inside Dropbox or the like tends to end up flattened into a copy. If you use the release package
without installing, copy `skills/figuras-mg/` into your project's `.claude/skills/`, knowing that
is a snapshot of that version.

⚠️ **Point it at the installed reference, do not copy the reference into your project** — a copy
goes stale with nothing to warn you. The skill's own code blocks are compiled by the test harness
on every change, so it cannot quietly drift from the language while the grammar is still in beta.

If you want to work on the compiler itself, [`CONTRIBUTING.md`](CONTRIBUTING.md) has the
rules and the test gates.

## Project status

**This version is still beta** (`MG_VERSION 3.2.0-beta`). Two things follow from that,
and both matter to you directly:

1. **The language can still change.** The names of commands and of their arguments are not
   frozen, so a figure that compiles today may need a small edit later on; the old names
   fail loudly, never silently. Every change is gated by a regression harness over the
   whole corpus: "beta" does not mean the output drifts on its own, it means a name may
   change — and always with a warning.

2. **We are looking for your feedback.** Before the grammar is frozen, the tool needs to be
   validated by real use. **If you use MG at this stage, your opinion on the ergonomics and
   the names is exactly what is missing**, and there is still time to change things at no
   cost to anyone — which is precisely what the "beta" label is for. The place for it is
   [the issue tracker](https://github.com/asierra/Metagrafica/issues): "I could not find
   how to do X" is as useful as a bug report, and often more.

The full list of what is left for 1.0 is in [§22.7 of the specification](especificacion_mg.md).

## History

Originally created for scientific publications such as Ana María Cetto and Luis de la
Peña's quantum mechanics textbooks, *[Quantum Mechanics: A Physical
Approach](https://doi.org/10.1017/9781009679633)* (Cambridge University Press, 2025) and
*[Introducción a la mecánica
cuántica](https://www.fondodeculturaeconomica.com/Ficha/9786071601766/F)* by Luis de la
Peña (FCE/UNAM, 3rd ed.), and other scientific papers, it has evolved in stages over
nearly four decades.
It grew out of its author's experience in computer graphics, partly inspired by standard
systems of the time, such as PHIGS, and by plotter languages, which is why its first grammar
looked like machine language. It is a contemporary of MetaPost and shares with it the idea of
describing a figure instead of drawing it, but does not derive from it. Its output can be
embedded in a LaTeX document:

| Version | Year | Language | Output |
|---|---|---|---|
| **0** | 1988 | Pascal + assembler | first published paper |
| **1** | 1991 | C | first book, with figures embedded in TeX |
| **2** | 1999–2024 | C++ / STL | EPS only — more books and papers |
| **3** | 2026 | C++14 | EPS, SVG, PDF |

Version 0 drove a laser printer directly and was written when no graphics application
produced output of the quality a scientific paper needed. Version 2 began in 1999 with
the decision to emit Encapsulated PostScript — then *the* graphics language for
publishing — which also influenced it: the grammar stayed the same, but the implementation
changed and the language grew richer. Its text was Latin-1, with the standard `symbol` font
for Greek and mathematics. PostScript stagnated and never caught the Unicode revolution, but it is
still widely supported and converts trivially to PDF — and, as it turns out, its fonts
were never the limitation the encoding made them look (see below).

This version keeps the descriptive core and adds the SVG and PDF backends, an isometric
coordinate model, Latin Modern Math for symbols, and the `plot` family for data figures.
The two-letter grammar is gone and the language stopped resembling assembly and is now
much more powerful. See *Project status*.

## License

GPL 3.0 — Copyright © 1988–2026 Alejandro Aguilar Sierra (algsierra@gmail.com)

The range spans the life of the work — see *History* above. Full text in
[`LICENSE`](LICENSE).
