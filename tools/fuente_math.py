#!/usr/bin/env python3
"""Agrega glifos al subset de Latin Modern Math que incrusta `mg`.

    python3 tools/fuente_math.py [latinmodern-math.otf]

Edita los dos headers, include/font_lmmath_ttf.h (PDF y SVG) e include/font_lmmath_eps.h
(Type42 para EPS). No los rehace: los glifos que ya están conservan su contorno y su
número, y solo se añade lo que falte de GLIFOS. Correrlo dos veces no cambia nada.

Por qué existe (2026-12-23): el subset se hizo a mano en julio, sin script, y `\\omega`
quedó fuera sin que nadie lo notara. Al final se comprueba que todo nombre de
kNameToUnicode (src/text_parser.cpp) tenga glifo.

Para un símbolo nuevo: añadirlo a GLIFOS, a las tablas de src/text_parser.cpp y su ancho,
que este programa imprime, a la tabla de su cara en src/text.cpp.

El OTF no está en el repo: viene del paquete `fonts-lmodern` o de
https://www.gust.org.pl/projects/e-foundry/lm-math. Requiere fontTools.
"""
import io
import pathlib
import re
import sys

from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

RAIZ = pathlib.Path(__file__).resolve().parent.parent
TTF_H = RAIZ / "include" / "font_lmmath_ttf.h"
EPS_H = RAIZ / "include" / "font_lmmath_eps.h"
OTF = "/usr/share/texmf/fonts/opentype/public/lm-math/latinmodern-math.otf"

# (codepoint, fuente lógica del EPS, byte). El byte es el de map_tex_cmmi (LMMath) o el
# de map_symbol (LMMathSym) en src/text_parser.cpp, y no puede estar ocupado.
GLIFOS = [
    (0x03C9, "LMMath", 171),      # \omega
    (0x2218, "LMMathSym", 240),   # \circ
]


def agregar(f, otf, nombre):
    """Añade al final de `f` el glifo `nombre` del OTF. Devuelve su número."""
    gs = otf.getGlyphSet()
    pen = TTGlyphPen(gs)
    gs[nombre].draw(Cu2QuPen(pen, 1.0, reverse_direction=True))
    glifo = pen.glyph()
    f["glyf"].glyphs             # fuerza la lectura antes de cambiar el orden
    f["hmtx"].metrics
    orden = f.getGlyphOrder() + [nombre]
    f.setGlyphOrder(orden)
    f["glyf"].glyphOrder = orden
    f["glyf"].glyphs[nombre] = glifo
    glifo.recalcBounds(f["glyf"])
    f["hmtx"].metrics[nombre] = (gs[nombre].width, glifo.xMin)
    return len(orden) - 1


def abrir(datos):
    f = TTFont(io.BytesIO(datos), recalcTimestamp=False)
    for t in f.keys():
        f[t]
    return f


def guardar(f):
    b = io.BytesIO()
    f.save(b, reorderTables=None)
    return b.getvalue()


def ttf(otf, oc):
    s = TTF_H.read_text(encoding="utf-8")
    m = re.search(r"(g_lmmath_ttf\[\] = \{\n)(.*?)(\n\};)", s, re.S)
    f = abrir(bytes(int(x) for x in re.findall(r"\d+", m.group(2))))
    faltan = [cp for cp, _, _ in GLIFOS if cp not in f.getBestCmap()]
    for cp in faltan:
        agregar(f, otf, oc[cp])
        for t in f["cmap"].tables:
            t.cmap[cp] = oc[cp]
    if faltan:
        d = guardar(f)
        filas = "\n".join("  " + ",".join(map(str, d[i:i + 16])) + ("," if i + 16 < len(d) else "")
                          for i in range(0, len(d), 16))
        s = s[:m.start(2)] + filas + s[m.end(2):]
        s = re.sub(r"g_lmmath_ttf_len = \d+", f"g_lmmath_ttf_len = {len(d)}", s)
        s = re.sub(r"\d+ bytes, \d+ codepoints",
                   f"{len(d)} bytes, {sum(c < 0xE000 or c > 0xF8FF for c in f.getBestCmap())}"
                   " codepoints", s, count=1)
        TTF_H.write_text(s, encoding="utf-8")
    return faltan, f.getBestCmap()


def eps(otf, oc):
    s = EPS_H.read_text(encoding="utf-8")
    faltan = [g for g in GLIFOS if not re.search(rf"^\s*/{oc[g[0]]} \d+ def$", s, re.M)]
    if not faltan:
        return
    corte = ')T42",\nR"T42('
    s = s.replace(corte, "")
    m = re.search(r"/sfnts \[(.*?)\]", s, re.S)
    datos = b""
    for trozo in re.findall(r"<([0-9A-Fa-f\s]*)>", m.group(1)):
        b = bytes.fromhex("".join(trozo.split()))
        datos += b[:-1] if len(b) % 2 else b       # byte de relleno de Type42
    f = abrir(datos)
    nuevos = [(oc[cp], cara, byte, agregar(f, otf, oc[cp])) for cp, cara, byte in faltan]
    d = guardar(f)
    d += b"\0" * (len(d) % 2)
    if len(d) > 65534:
        sys.exit("el sfnts ya no cabe en una cadena PostScript: hay que partirlo entre glifos")
    h = (d + b"\0").hex().upper()
    filas = "\n".join("  " + h[i:i + 64] for i in range(0, len(h), 64))
    s = s[:m.start(1)] + "\n<\n" + filas + "\n>\n  " + s[m.end(1):]
    for nombre, cara, byte, gid in nuevos:
        i = s.index("/LMMathSym /LMMath findfont") if cara == "LMMathSym" else 0
        j = s.index("/Encoding 256 array", i)
        k = s.index("readonly def", j)
        if f"dup {byte} /" in s[j:k]:
            sys.exit(f"el byte {byte} de {cara} ya está ocupado")
        p = s.index("put} for\n", j) + len("put} for\n")
        s = s[:p] + f"   dup {byte} /{nombre} put\n" + s[p:]
        c = re.search(r"/CharStrings (\d+) dict dup begin\n", s)
        s = (s[:c.start()] + f"/CharStrings {int(c.group(1)) + 1} dict dup begin\n"
             + f"    /{nombre} {gid} def\n" + s[c.end():])
    # Un literal no puede pasar de 65536 caracteres: se parte de nuevo, entre renglones.
    ini = s.index('R"T42(') + 6
    fin = s.index(')T42"', ini)
    cuerpo, partes = s[ini:fin], []
    while len(cuerpo) > 60000:
        p = cuerpo.rindex("\n", 0, 60000) + 1
        partes.append(cuerpo[:p])
        cuerpo = cuerpo[p:]
    s = s[:ini] + corte.join(partes + [cuerpo]) + s[fin:]
    EPS_H.write_text(s, encoding="utf-8")


def main(argv):
    ruta = pathlib.Path(argv[1] if len(argv) > 1 else OTF)
    if not ruta.exists():
        sys.exit(f"no encuentro {ruta} (paquete fonts-lmodern)")
    otf = TTFont(ruta)
    oc = otf.getBestCmap()
    faltan, cmap = ttf(otf, oc)
    eps(otf, oc)
    print("agregados:", " ".join(f"U+{c:04X}" for c in faltan) or "ninguno")
    for cp, cara, byte in GLIFOS:
        print(f"  U+{cp:04X} {cara} byte {byte}: ancho {otf['hmtx'][oc[cp]][0]}")
    t = (RAIZ / "src" / "text_parser.cpp").read_text(encoding="utf-8")
    i = t.index("kNameToUnicode")
    tabla = re.findall(r'\{"(\w+)",\s*0x([0-9A-F]+)\}', t[i:t.index("};", i)])
    sin = [n for n, u in tabla if int(u, 16) not in cmap]
    if sin:
        sys.exit("SIN GLIFO en el subset: " + " ".join(sin))
    print(f"los {len(tabla)} nombres de kNameToUnicode tienen glifo")


if __name__ == "__main__":
    main(sys.argv)
