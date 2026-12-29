#!/usr/bin/env python3
"""¿Cada símbolo sale como lo que es?  (compuerta `simfail`)

    python3 tools/simbolos.py [--lista]

Compila los símbolos `\\comando`, las letras, los signos ASCII y Latin-1, y compara lo que
se dibuja con lo que se escribió. Las demás compuertas no pueden: comparan contra la salida
anterior o entre formatos, y `\\omega` fue «!» cinco meses en los tres por igual
(bitácora 2026-12-23). Aquí lo esperado está escrito abajo y no hay nada que bendecir.

  · SVG: el carácter emitido, y que la fuente incrustada tenga su glifo.
  · EPS: el contorno del glifo que nombra cada byte, contra el de la fuente del SVG.
  · PDF: comparte tabla y fuente con el SVG; de él se comprueban el alias U+E000 de las
    letras itálicas y la tabla ToUnicode, con la que se copia y se busca el texto. Si hay
    `pdftotext`, además se copia de verdad.
  · Los anchos con que mide src/text.cpp, contra los de la fuente.

Un símbolo nuevo se añade a ESPERADO; si falta, esto falla. Solo biblioteca estándar.
"""
import html
import pathlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unicodedata
import zlib

RAIZ = pathlib.Path(__file__).resolve().parent.parent

ESPERADO = """
alpha α  beta β  gamma γ  delta δ  epsilon ϵ  zeta ζ  eta η  theta θ  iota ι  kappa κ
lambda λ  mu μ  nu ν  xi ξ  pi π  rho ρ  sigma σ  tau τ  upsilon υ  phi ϕ  chi χ  psi ψ
omega ω  varepsilon ε  vartheta ϑ  varpi ϖ  varrho ϱ  varsigma ς  varphi φ
Gamma Γ  Delta Δ  Theta Θ  Lambda Λ  Xi Ξ  Pi Π  Sigma Σ  Upsilon Υ  Phi Φ  Psi Ψ  Omega Ω
hbar ℏ  int ∫  prod ∏  sum ∑  partial ∂  nabla ∇  surd √  pm ±  cdot ⋅  times ×  div ÷
oplus ⊕  otimes ⊗  oslash ⊘  circ ∘  wedge ∧  vee ∨  cap ∩  cup ∪  diamond ⋄  bullet ∙
sharp ♯  neg ¬  leq ≤  geq ≥  neq ≠  approx ≈  cong ≅  equiv ≡  sim ∼  propto ∝  mid ∣
in ∈  ni ∋  colon :  angle ∠  subset ⊂  supset ⊃  subseteq ⊆  supseteq ⊇  forall ∀
exists ∃  therefore ∴  bot ⊥  leftarrow ←  rightarrow →  leftrightarrow ↔  Leftarrow ⇐
Rightarrow ⇒  Leftrightarrow ⇔  uparrow ↑  downarrow ↓  Uparrow ⇑  Downarrow ⇓
langle \u2329  rangle \u232a  lceil ⌈  rceil ⌉  lfloor ⌊  rfloor ⌋  aleph ℵ  wp ℘  Re ℜ  Im ℑ
infty ∞  prime ′  degree °  textdegree °  clubsuit ♣  diamondsuit ♦  heartsuit ♥  spadesuit ♠
"""
ESPERADO = dict(zip(*[iter(ESPERADO.split())] * 2))
# En una fórmula, estos se dibujan con el símbolo matemático equivalente.
EN_MATH = {"-": "−", "'": "′", "·": "⋅", "µ": "μ"}


class Fuente:
    """Lo justo de un TrueType: cmap, anchos y bytes de cada glifo."""

    def __init__(self, b):
        n = struct.unpack(">H", b[4:6])[0]
        t = {}
        for k in range(n):
            tag, _, off, lon = struct.unpack(">4sIII", b[12 + 16 * k:28 + 16 * k])
            t[tag.decode()] = b[off:off + lon]
        largo = struct.unpack(">h", t["head"][50:52])[0]
        self.n = struct.unpack(">H", t["maxp"][4:6])[0]
        loca = (struct.unpack(f">{self.n + 1}I", t["loca"][:4 * self.n + 4]) if largo else
                [2 * x for x in struct.unpack(f">{self.n + 1}H", t["loca"][:2 * self.n + 2])])
        self.glifo = [t["glyf"][a:z].rstrip(b"\0") for a, z in zip(loca, loca[1:])]
        nh = struct.unpack(">H", t["hhea"][34:36])[0]
        self.ancho = [struct.unpack(">H", t["hmtx"][4 * min(g, nh - 1):][:2])[0]
                      for g in range(self.n)]
        self.cmap = {}
        c = t.get("cmap", b"\0\0\0\0")
        for k in range(struct.unpack(">H", c[2:4])[0]):
            q = c[struct.unpack(">I", c[8 + 8 * k:12 + 8 * k])[0]:]
            if struct.unpack(">H", q[:2])[0] == 12:
                for g in range(struct.unpack(">I", q[12:16])[0]):
                    a, z, gid = struct.unpack(">III", q[16 + 12 * g:28 + 12 * g])
                    self.cmap.update((x, gid + x - a) for x in range(a, z + 1))


def fuentes():
    s = (RAIZ / "include/font_lmmath_ttf.h").read_text(encoding="utf-8")
    ttf = Fuente(bytes(map(int, re.findall(
        r"\d+", re.search(r"g_lmmath_ttf\[\] = \{(.*?)\}", s, re.S).group(1)))))
    e = (RAIZ / "include/font_lmmath_eps.h").read_text(encoding="utf-8")
    e = e.replace(')T42",\nR"T42(', "")
    b = b""
    for z in re.findall(r"<([0-9A-Fa-f\s]*)>", re.search(r"/sfnts \[(.*?)\]", e, re.S).group(1)):
        x = bytes.fromhex("".join(z.split()))
        b += x[:-1] if len(x) % 2 else x
    corte = e.index("/LMMathSym /LMMath")
    gid = {n: int(g) for n, g in re.findall(r"/([\w.]+) (\d+) def",
                                            e[e.index("/CharStrings"):corte])}
    cod = {cara: {int(k): gid[g] for k, g in re.findall(r"dup (\d+) /(\S+) put", parte)}
           for cara, parte in (("LMMath", e[:corte]), ("LMMathSym", e[corte:]))}
    return ttf, Fuente(b), cod


def compilar(textos, ext, dir_):
    """Lo que `mg` escribe para cada texto, separado por la línea que se dibuja tras cada uno."""
    f = dir_ / "s.mg"
    f.write_text("display_size 10 10\nworld_window 0 10 0 10\n" + "".join(
        f'text("{x}") {{ 1 5 }}\npolyline {{ 0 0  1 1 }}\n' for x in textos), encoding="utf-8")
    r = subprocess.run([RAIZ / "bin/mg", f, dir_ / f"s.{ext}"], capture_output=True)
    if r.returncode:
        sys.exit("simbolos: no compila\n" + r.stderr.decode(errors="replace"))
    s = (dir_ / f"s.{ext}").read_bytes()
    if ext == "eps":
        s = s[s.rindex(b"/LMMathSym exch definefont") if b"/LMMathSym exch definefont" in s
              else s.index(b"definefont pop", s.index(b"/FontName /LMMathSym")):]
        s = re.split(rb"\nstroke", s)
    else:
        s = re.split(rb"<path [^>]*/>", s)
    if len(s) != len(textos) + 1:
        sys.exit(f"simbolos: esperaba {len(textos)} textos en el {ext} y hay {len(s) - 1}")
    return s[:-1], r.stderr.decode(errors="replace")


def copiado():
    """¿Se copia del PDF lo que se dibujó? Devuelve los fallos."""
    letras = "".join(chr(k) for k in range(65, 91)) + "".join(chr(k) for k in range(97, 123))
    simbolos = {n: c for n, c in ESPERADO.items() if n not in ("langle", "rangle")}
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        (d / "c.mg").write_text("display_size 60 20\nworld_window 0 60 0 20\n" + "\n".join(
            [f'text("${l}$") {{ {1 + k} 2 }}' for k, l in enumerate(letras)] +
            [f'text("$\\{n}$") {{ {1 + k % 50} {5 + 3 * (k // 50)} }}'
             for k, n in enumerate(simbolos)] + ['text("a − b") { 1 18 }']) + "\n", encoding="utf-8")
        r = subprocess.run([RAIZ / "bin/mg", d / "c.mg", d / "c.pdf"], capture_output=True)
        if r.returncode:
            return ["PDF  no compila la prueba de copiado: " + r.stderr.decode(errors="replace")]
        pdf = (d / "c.pdf").read_bytes()
        texto = subprocess.run(["pdftotext", "-raw", d / "c.pdf", "-"], capture_output=True) \
            if shutil.which("pdftotext") else None
    num = re.search(rb"LatinModernMath[^>]*?/ToUnicode (\d+) 0 R", pdf, re.S)
    if not num:
        return ["PDF  la fuente matemática no lleva tabla ToUnicode"]
    t = re.search(rb"\n" + num[1] + rb" 0 obj.*?stream\r?\n(.*?)\r?\nendstream", pdf, re.S)[1]
    try:
        t = zlib.decompress(t)
    except zlib.error:
        pass
    fallos = ["PDF  la tabla ToUnicode usa cidrange, que ahí no es válido"] if b"cidrange" in t else []
    mapa = {}
    for a, z, u in re.findall(rb"<(\w{4})> <(\w{4})> <(\w+)>", t):
        u = bytes.fromhex(u.decode())
        for k in range(int(a, 16), int(z, 16) + 1):
            mapa[k] = (u[:-2] + (int.from_bytes(u[-2:], "big") + k - int(a, 16)).to_bytes(2, "big"))
    lee = lambda k: mapa.get(k, b"\xff\xfd").decode("utf-16-be", "replace")
    for n in range(52):
        if n != 33 and lee(0xE000 + n) != chr(0x1D434 + n):
            fallos.append(f"PDF  la itálica {letras[n]} se copia como «{lee(0xE000 + n)}»")
    for n, c in ESPERADO.items():
        if lee(ord(c)) != c:
            fallos.append(f"PDF  \\{n} se copia como «{lee(ord(c))}», debía ser «{c}»")
    if texto and texto.returncode == 0:
        visto = unicodedata.normalize("NFKC", texto.stdout.decode(errors="replace"))
        falta = [x for x in [*letras, *simbolos.values()]
                 if unicodedata.normalize("NFKC", x) not in visto]
        if falta:
            fallos.append("PDF  pdftotext no recupera: " + " ".join(falta))
        if texto.stderr:
            fallos.append("PDF  pdftotext avisa: " + texto.stderr.decode(errors="replace").strip()[:200])
    return fallos


def mismo(a, b):
    return unicodedata.normalize("NFKC", a) == unicodedata.normalize("NFKC", b)


def main():
    if "--lista" in sys.argv:
        print("\n".join(f"{c}  \\{n}" for n, c in ESPERADO.items()))
        return 0
    fallos = []
    src = (RAIZ / "src/text_parser.cpp").read_text(encoding="utf-8")
    en_codigo = {}
    for tabla, cara in (("map_symbol = {", "LMMathSym"), ("map_tex_cmmi = {", "LMMath")):
        i = src.index(tabla)
        for n, b in re.findall(r'\{"(\w+)",\s*(\d+)\}', src[i:src.index("};", i)]):
            en_codigo[n] = (cara, int(b))        # la segunda gana, como en get_symbol_code
    for n in sorted(set(en_codigo) ^ set(ESPERADO)):
        fallos.append(f"\\{n} está solo en {'src/text_parser.cpp' if n in en_codigo else 'ESPERADO'}")

    casos = []                                    # (lo escrito, lo que debe verse)
    for n, c in ESPERADO.items():
        if n in en_codigo:
            casos += [(f"\\{n}", c), (f"$\\{n}$", c), (f"$x_\\{n}$", "x" + c)]
    for k in list(range(0x21, 0x7F)) + [k for k in range(0xA1, 0x100) if k != 0xAD]:
        c = chr(k)
        if c == '"':
            continue
        if not c.isascii() or c not in "\\{}$^_/":
            v = EN_MATH.get(c, c)
            casos += [(c, c), (f"${c}$", v)]
            if c not in "'":
                casos += [(f"$x_{c}$", "x" + v)]
        if not c.isalpha():
            casos += [(f"\\{c}", c)]
            if c not in ",;!":                    # en fórmula son espacios
                casos += [(f"$\\{c}$", c if c == "'" else EN_MATH.get(c, c))]

    ttf, eps, cod = fuentes()
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        svg, avisos = compilar([x for x, _ in casos], "svg", d)
        ps, _ = compilar([x for x, _ in casos], "eps", d)
    fallos += [l for l in avisos.split("\n") if "Aviso" in l or "Warning" in l]

    cara = None          # se arrastra: el EPS no repite la fuente que ya está puesta
    for (escrito, espera), s, p in zip(casos, svg, ps):
        gids = []
        for f, t in re.findall(rb"/(\S+) findfont|\(((?:\\.|[^\\)])*)\) show", p, re.S):
            if f:
                cara = f.decode()
            elif cara in cod:
                gids += [cod[cara].get(b) for b in re.sub(rb"\\(.)", rb"\1", t, flags=re.S)]
        trozos = [(b"MGMath" in fam, html.unescape(t.decode())) for fam, t in
                  re.findall(rb'<tspan font-family="([^"]*)"[^>]*>([^<]*)<', s)]
        visto = "".join(t for _, t in trozos)
        if not mismo(visto, espera):
            fallos.append(f"SVG  {escrito}  dibuja «{visto}», debía ser «{espera}»")
            continue
        math = [c for m, t in trozos for c in t if m]
        sin = [c for c in math if ord(c) not in ttf.cmap]
        if sin:
            fallos.append(f"SVG  {escrito}  sin glifo en la fuente incrustada: {' '.join(sin)}")
            continue
        # En el EPS, los mismos caracteres matemáticos tienen que ser los mismos glifos.
        if len(gids) != len(math) or any(
                g is None or eps.glifo[g] != ttf.glifo[ttf.cmap[ord(c)]]
                for g, c in zip(gids, math)):
            fallos.append(f"EPS  {escrito}  no dibuja el mismo glifo que el SVG («{espera}»)")

    for n in range(52):
        if n == 33:                               # la h itálica es U+210E y no lleva alias
            continue
        cp = 0x1D434 + n
        if ttf.cmap.get(0xE000 + n) != ttf.cmap.get(cp) or cp not in ttf.cmap:
            fallos.append(f"PDF  el alias U+{0xE000 + n:04X} no es la itálica U+{cp:04X}")

    fallos += copiado()

    medidas = (RAIZ / "src/text.cpp").read_text(encoding="utf-8")
    for cara, tabla in (("LMMath", "cmmi_metrics_map = {"), ("LMMathSym", "symbol_metrics_map = {")):
        i = medidas.index(tabla)
        ancho = {int(b): int(w) for b, w in re.findall(r"\{(\d+),\s*(\d+)\}",
                                                       medidas[i:medidas.index("};", i)])}
        for b, g in cod[cara].items():
            if ancho.get(b) != eps.ancho[g]:
                fallos.append(f"ANCHO  byte {b} de {cara}: src/text.cpp dice {ancho.get(b)}, "
                              f"la fuente {eps.ancho[g]}")

    for f in fallos:
        print(f)
    print(f"símbolos: {len(ESPERADO)} nombres, {len(casos)} textos, {len(fallos)} fallos")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
