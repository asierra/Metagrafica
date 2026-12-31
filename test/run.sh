#!/usr/bin/env bash
#
# Golden-file regression harness for MetaGrafica (mg compiler).
#
# Modes:
#   ./run.sh capture   - (re)generate the golden files from the current build
#   ./run.sh check     - (default) compare current output against the golden files
#   ./run.sh images    - regenerate docs/img/*.svg + la galería es/en (salida
#                        PUBLICADA y versionada)
#
# Once compuertas, cada una caza una clase distinta (plan_plot.md, "Lecciones"):
#   - Golden por bytes (eps/svg/pdf): caza REGRESIONES de salida. No caza un bug
#     preexistente: se bendice como correcto.
#   - Ghostscript sobre el EPS (psfail): caza los bugs de PRÓLOGO, que el golden
#     no puede ver porque producen un EPS byte-estable que revienta al interpretarse
#     (/undefined in ellipse, /cshow sin su prólogo). Se omite si no hay gs.
#   - Paridad entre backends (c3fail, "Capa 3"): caza bugs PREEXISTENTES que el
#     golden bendice porque un backend omite algo silenciosamente. Dos invariantes
#     robustos (cero falsos positivos en el corpus, sin herramientas externas):
#       (a) TEXTO: nº de operaciones de texto EPS(show) == SVG(<tspan>) == PDF(Tj) —
#           caza "rótulos en blanco en PDF/EPS" (bug de FN_NOFACE/current_font).
#           La unidad de SVG son los <tspan>, no los <text>: desde P2 (2026-07-20)
#           un run math se parte en segmentos homogéneos (letras a LM Math, ' = ' al
#           serif) y SVG los emite como tspans dentro de UN <text> — contar <text>
#           daría 1 donde EPS emite 3. Además se cuentan OCURRENCIAS, no líneas:
#           los tspans de un <text> van todos en el mismo renglón.
#       (b) LÍNEAS RELLENAS: un path SVG de un solo segmento (M..L..) con fill=color
#           y stroke=none es una línea de área nula = invisible → caza "ejes sin
#           trazo en PDF/SVG" (fuga de fill del contenido, Lección 6).
#       (c) GEOMETRÍA de arcos y elipses (tools/arcparity.py, 2026-07-27): los tres
#           backends deben dibujar la MISMA curva. Se muestrea cada arco del EPS y
#           se exige que SVG y PDF contengan una curva que pase por esos puntos, más
#           el conteo de comandos `A` del SVG (un arco de 360° son DOS, porque SVG no
#           admite el completo). Los tres comparten espacio de dispositivo —el volteo
#           de SVG vive en el <g transform="scale(1,-1)">—, así que se comparan
#           coordenadas directas. Se omite con aviso si no hay python3.
#
#           ⚠️ ES LA ÚNICA SIN ESCAPATORIA POR BENDICIÓN. Las demás comparan contra un
#           golden, y el flujo normal tras tocar el motor es re-bendecir: un cambio
#           equivocado se bendice solo. Pasó entre el 2026-07-26 y el 2026-07-27 —EPS
#           y SVG dibujaban la elipse de rpstest 20.888×13.049 cuando la verdadera es
#           21.757×11.541— y el golden daba ok=69. Esta compara backend contra backend:
#           no hay nada que bendecir. Verificada reintroduciendo el bug: `capture` da
#           c3fail=1 mientras el golden dice ok=69 fail=0.
#
#           ⚠️ Y POR ESO ENTRAN LOS TRES, no dos: durante todo el bug EPS y SVG
#           COINCIDÍAN ENTRE SÍ y ambos estaban mal. El PDF es la tercera opinión
#           independiente porque no decide ejes ni ángulos — transforma los puntos de
#           control de la Bézier. Una compuerta EPS-vs-SVG habría dado verde.
#       (e) CARA de cada trozo de texto (tools/fontparity.py, 2026-09-30): (a) cuenta
#           los trozos, ésta compara con qué fuente se dibujó cada uno —normalizada a
#           un vocabulario común: math, roman/sans/mono ± bold/italic—, siguiendo la
#           fuente a través de gsave/grestore y q/Q. Caza la familia del 2026-08-19 y
#           el 2026-08-30 (la cara ambiente pisada), que tuvo las dos veces la misma
#           firma: EPS y PDF mal, SVG bien, las diez compuertas verdes. Verificada
#           reintroduciendo los dos bugs: el primero la pone roja en cinco ejemplos
#           (quickstart y fig6-4 entre ellos), el segundo en texto. Como (c), no hay
#           nada que bendecir. Se omite con aviso si no hay python3.
#   - docs/img al día (imgfail): caza que la salida PUBLICADA se quede RANCIA. Los
#     .svg de docs/img están EN GIT (GitHub los muestra en la portada del README) y
#     se regeneran a mano; nada los vigilaba, y entre 2026-07-17 y 2026-07-21 la
#     portada estuvo mostrando la tipografía matemática ANTERIOR a la migración a
#     LM Math — o sea, anunciando una mejora que ella misma no exhibía.
#
#     ⚠️ `capture` NO los regenera, a propósito. test/golden es borrador local sin
#     trackear (bendecir es barato y no sale del disco); docs/img es salida
#     PUBLICADA: bendecirla cambia la cara del proyecto y tiene que ser un commit
#     consciente, no un efecto colateral de "acepta lo que el compilador haga
#     ahora". Por eso regenerar es un modo aparte y explícito (`images`).
#   - Pruebas NEGATIVAS (errfail): las otras cuatro miran salida EXITOSA, así que
#     los ~150 caminos de error del compilador no tenían NINGUNA prueba. Su
#     regresión natural es volver al SILENCIO, que no mueve un byte de ningún
#     golden. Ver el bloque de la compuerta al final del archivo.
#   - La REFERENCIA EN INGLÉS al día (trfail): docs/reference.md no se puede
#     regenerar —traducir es humano—, así que se vigila su PROCEDENCIA: lleva
#     grabado el hash del referencia.md del que salió. No dice si la traducción
#     es buena, dice si es vieja. Ver el bloque al final.
#   - La GALERÍA al día (galfail): docs/galeria.html + docs/gallery.html (es/en)
#     son publicadas y DERIVADAS, y
#     lo que la vuelve rancia es editar un COMENTARIO — lleva incrustados el
#     encabezado y el código de cada ejemplo. Ninguna de las otras cinco puede
#     verlo: un cambio de comentario no mueve un byte de ningún .svg ni de ningún
#     golden. Se regenera con `images`, no con `capture`, por la misma razón que
#     docs/img: bendecir la cara pública es un commit consciente. Cuenta aquí
#     también el Modelfile del agente (docs/modelfile_llm.txt): misma clase de
#     fallo —asset generado que se pudre— y por eso comparte contador.
#   - Los BLOQUES DE CÓDIGO de la documentación (docfail): las otras vigilan la
#     SALIDA del compilador; ésta mira lo que la documentación AFIRMA. Compila los
#     bloques ```octave de la referencia (es/en) y del skill del agente. Una
#     afirmación falsa es un bug que el lector copia con confianza — y un modelo
#     de lenguaje la OBEDECE. Ver el bloque de la compuerta.
#   - Las CITAS de la documentación (citafail): la anterior caza lo que el lenguaje
#     RECHAZA; ésta, que lo que un documento cita siga siendo lo que el archivo
#     dice. Son disjuntas: una cita rancia compila —es MG válida, solo que ya no es
#     la del archivo—, así que docfail la bendice. Es la única que compara la
#     documentación contra el ÁRBOL, y no hay nada que bendecir en ella.
#   - SÍMBOLOS (simfail): que cada símbolo salga como lo que es. Las demás comparan
#     con la salida anterior o entre formatos, y `\omega` fue «!» cinco meses en los
#     tres por igual. tools/simbolos.py lleva escrito lo esperado: no se bendice.
#   - HUMO de las herramientas auxiliares (humofail): las otras nueve vigilan salida,
#     documentación o árbol; ninguna CORRE las herramientas de tools/ que no
#     participan en un check, y ésas se rompen solas —dependen de la interfaz de
#     otras, de nombres del corpus y de binarios externos—. Hoy: el clip paramétrico
#     de plan_promocion.md §5, con un barrido de dos cuadros, y la decimación de
#     tools/simplifica_mg.py sobre lib/fulldisk_map.mg. No compara bytes, y es
#     la única que se lo prohíbe: ver el bloque de la compuerta.
#
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MG="$ROOT/bin/mg"
EXDIR="$ROOT/examples"
GOLD="$ROOT/test/golden"
# Renders publicados (EN GIT, a diferencia de $GOLD). La compuerta itera sobre lo que
# HAY en este directorio, no sobre $EXAMPLES: la presencia del .svg ES la declaración,
# así que añadir una imagen a un documento no obliga a tocar ninguna lista, y ningún
# .svg de aquí puede quedar sin vigilar por no estar su nombre en el corpus.
#
# El fuente de cada X.svg se busca en dos sitios, en este orden:
#   1. examples/X.mg    — el ejemplo del corpus (quickstart, fig2-5…)
#   2. docs/img/X.mg    — un .mg que vive JUNTO a su render
# El segundo caso son las VARIANTES: figuras que existen para un documento, no para el
# corpus (p. ej. el mismo ejemplo con un parámetro cambiado, para mostrar un antes y
# después). Ponerlas en examples/ ensuciaría el corpus, pero sin fuente versionado el
# render no sería ni reproducible ni verificable — que es justo lo que esta compuerta
# existe para impedir.
IMGDIR="$ROOT/docs/img"

# Fixtures de la compuerta 5 (pruebas negativas): cada .mg declara en su encabezado
# el fragmento de mensaje que debe salir, y si debe ABORTAR (`% EXPECT:`) o
# COMPILAR avisando (`% EXPECT_WARN:`). Ver el bloque al final.
ERRDIR="$ROOT/test/errors"

# PDF entra a la red golden (antes solo eps/svg, "PDF se verifica por vista"):
# la salida de libharu es byte-determinista y no depende del path ni de la fecha
# (verificado 2026-07-14: sin CreationDate ni /ID), así que se compara igual que
# EPS/SVG. Cierra el hueco donde vivió el bug de rótulos en blanco en PDF.
FORMATS="eps svg pdf"
# Corpus V3 (post-cutover, §22.6): bin/mg ES el compilador V3. La red golden es
# la salida del propio renderer V3 (regresión), no el oráculo V1 de migración.
# El corpus vive en examples/ (raíz). fig6-4 ejercita eje log + fit(stretch)
# + math con superíndices + extend + ticks-in: la combinación donde se escondieron
# los bugs de esta línea (plan_plot.md). fig_polybar es el único que ejercita
# `polybar` (§4.12) y `fill`-SIN-`outlinefill` (relleno que no traza).
# quickstart es el ejemplo del README: está aquí para que la portada del proyecto no
# pueda romperse en silencio (es lo que le pasó al del man, hoy en sintaxis V1 muerta).
# fig1 es el único que ejercita `legend` (§13.9, forma explícita) y el marcador
# compuesto `circle-dot` (⊙, §4.6).
# symbols es el catálogo de los 69 símbolos de map_symbol que salen por el font
# Symbol: es la REFERENCIA de la migración P1 (Symbol -> LM Math), que el golden por
# bytes no puede validar porque todos cambian de fuente por diseño.
# path_sample es el unico que ejercita la familia de muestreo §9 (sample/point_at/
# angle_at) con el flag curve=: los puntos curve=true caen sobre la CURVA, los default
# sobre la ENVOLVENTE; point_at+angle_at colocan una flecha-struct orientada a la tangente.
# path_transform es el unico con rotate/scale/translate/shear como operaciones de
# trayecto y con una operación dentro de las llaves.
# tiro_parabolico ejercita la combinación que nada más cubre: cañón como STRUCT
# colocado con at= (§8), `+=` construyendo la curva punto a punto (§9) con las
# proyecciones a cada eje del mismo lazo, y MALLA AJUSTADA A DATOS (ni grid regular ni
# log — el paso en y es irregular, la trayectoria llega a y<0). Único sin texto.
# turning_points ejercita `smooth` (§9.2, único del corpus), `+=` usado como
# graficador de funciones, y exp/ln/potencia fraccionaria; es el más pesado en
# cómputo (~4200 iteraciones de cuadratura) y el 2º ejemplo enteramente paramétrico.
# gravitacion_orbita es el único que ejercita `\frac` (fracción math 2-D, inline y con
# extent vertical medido), `include` de una biblioteca (lib/satellite.mg), `rectangle`
# centro+tamaño y el DEFAULT de marcador-hereda-color-de-línea (flechas roja/verde sin
# marker_color). Entró al golden el 2026-07-24, cuando `\frac` quedó completo.
# reflectancia_vegetacion es el único con `brace` (la llave extensible, §4) y el único
# que ejercita el ESCAPE del marcado (`\{`, `\}`): sin él las dos se quedan sin prueba de
# que dibujen lo que dicen —las negativas de test/errors solo miran stderr—. Entró el
# 2026-08-06, con la llave misma; es la figura que motivó plan_llaves.md, porque hasta
# entonces su llave había que sustituirla por una cota de doble flecha.
# skewt_golfo fue el primer usuario de `table`/`row` (§13.10) —que hasta el 2026-08-30 no
# compilaba NADIE, con la sección entera documentada en la referencia— y, con
# franck_condon, uno de los dos de `rule` (§13.8). Los dos cubren mitades distintas: aquí
# los diez notables son literales y llevan rótulo (`label_at="axis"`), allá son
# EXPRESIONES evaluadas (D1, Te+D2) y sin rótulo. Es además el primer cliente de que un
# `rule` herede el estilo de su bloque: sus isobaras salen grises por el `color` de encima.
# Es GENERADO (skewt.py, fuera del repo) a partir de un granule NUCAPS: si hay que
# regenerarlo, el encabezado dice cómo.
# ceniza_volcanica (2026-12-08) es la figura de un ARTÍCULO PUBLICADO (J. Appl. Volcanol.
# 2026, Fig. 3): el cliente de diseño de `rule`, `table` y la `legend` automática, que
# se construyeron con ella en julio. Aporta el tercer uso de `rule` —con rótulo a la
# LEYENDA (`label_at="legend"`), la mitad que ni skewt_golfo ni franck_condon tocan— y
# es el único que incluye una salida de tools/hist2mg.py (ceniza_datos.mg, que no va en
# esta lista porque compila en blanco).
# mosaico_penrose (2026-12-15) es la única recursión que pasa GEOMETRÍA por parámetros:
# la struct recibe los vértices del triángulo y se llama con los puntos de corte, sin
# `rotate` ni `scale` (fractal_tree, la otra recursión, compone transformaciones). Es
# también la figura más pesada del corpus en número de primitivas (1165 polígonos).
# lupa (2026-12-31) es la única con `clip`: el sujeto de la invariante (f) de la Capa 3.
# marcas_geometria (2026-12-31) es el único usuario de lib/geometria.mg.
EXAMPLES="angulo_solido camaras ceniza_volcanica curvas3 elevacion_solar espectro fig1 fig2-1 fig2-5 fig4-1 fig4-4 fig6-4 fig_polybar fill_styles fractal_tree franck_condon gravitacion_orbita irradiancia line_patterns lupa marcas_geometria markers-demo mosaico_penrose multietapa onda_electromagnetica orbita_polar path_sample path_transform primitives quickstart reflectancia_vegetacion rpstest rutherford seccion_eficaz sines skewt_golfo symbols texto tiro_parabolico turning_points"

export LC_ALL=C

MODE="${1:-check}"

if [ "$MODE" != "capture" ] && [ "$MODE" != "check" ] && [ "$MODE" != "images" ]; then
    echo "Usage: $0 [capture|check|images]" >&2
    exit 2
fi

if [ ! -x "$MG" ]; then
    echo "error: binary not found or not executable: $MG (run 'make' first)" >&2
    exit 2
fi

# Los goldens NO van en git, así que en un clon nuevo `check` no tiene contra qué
# comparar y reportaba `ok=0 fail=102`: lo primero que vería un revisor de JOSS
# siguiendo CONTRIBUTING.md (ensayo de revisor, 2026-12-08). Mejor decirlo.
if [ "$MODE" = "check" ] && ! ls "$GOLD"/*.svg >/dev/null 2>&1; then
    cat >&2 <<EOF
No golden files in test/golden/ — they are not kept in git.
On a fresh clone, run instead:

    bash test/run.sh capture

It runs every gate except the byte comparison (Ghostscript, backend parity,
negative tests, published images, docs…) and stores the goldens, so later
'check' runs can compare against them.
EOF
    exit 2
fi

# img_source <nombre> -> imprime el .mg fuente de docs/img/<nombre>.svg, o nada.
img_source() {
    if   [ -f "$EXDIR/$1.mg" ];   then echo "$EXDIR/$1.mg"
    elif [ -f "$IMGDIR/$1.mg" ];  then echo "$IMGDIR/$1.mg"
    fi
}

# Modo `images`: regenera la salida publicada y termina. No toca el golden ni
# ejecuta compuertas — es la acción que se toma DESPUÉS de haber verificado con
# `check` que el cambio de salida es el que se quería.
if [ "$MODE" = "images" ]; then
    img_n=0
    for svg in "$IMGDIR"/*.svg; do
        [ -f "$svg" ] || continue
        name="$(basename "$svg" .svg)"
        src="$(img_source "$name")"
        if [ -z "$src" ]; then
            echo "ERROR docs/img/$name.svg no tiene fuente ($name.mg en examples/ ni aquí)" >&2
            exit 1
        fi
        ( cd "$(dirname "$src")" && "$MG" "$(basename "$src")" "$svg" ) >/dev/null 2>&1 || {
            echo "ERROR $name.svg (mg falló al regenerar)" >&2
            exit 1
        }
        echo "regenerado docs/img/$name.svg"
        img_n=$((img_n + 1))
    done
    # La galería es salida publicada igual que los renders, y depende de las dos
    # cosas que este modo bendice (los .svg y el texto de los .mg), así que se
    # regenera aquí y no en `capture`.
    if command -v python3 >/dev/null 2>&1; then
        python3 "$ROOT/tools/galeria.py" || exit 1
    else
        echo "WARN: python3 no encontrado; la galería NO se regeneró" >&2
    fi
    echo "---"
    echo "images done: $img_n regenerado(s). Revisa el diff ANTES de commitear: es la cara pública."
    exit 0
fi

# Compuerta de validez PostScript. Un golden por bytes NO puede cazar los bugs de
# prólogo: el `/undefined in ellipse` producía un EPS byte-ESTABLE que reventaba
# en un intérprete real (lo mismo con /cshow si falta la bandera using_textalign).
# Solo un intérprete los detecta. Es OPCIONAL: sin gs el harness sigue usable y
# solo avisa una vez — nunca falla por ausencia de la herramienta.
GS_BIN="$(command -v gs 2>/dev/null || true)"
if [ -z "$GS_BIN" ]; then
    echo "aviso: 'gs' no encontrado; se omite la validación PostScript de los EPS" >&2
fi

# Igual de opcional: sin python3 se omiten la compuerta de la galería y la
# invariante de geometría de Capa 3, con aviso, pero el harness sigue usable.
PY_BIN="$(command -v python3 2>/dev/null || true)"
if [ -z "$PY_BIN" ]; then
    echo "aviso: 'python3' no encontrado; se omite la paridad geométrica de arcos y el PDF sale de la Capa 3" >&2
fi

mkdir -p "$GOLD"

# normalize <fmt> <archivo>
#
# Writes the normalized contents of <archivo> to stdout, so that the result
# is stable across machines/paths/timestamps and can be diffed or stored as
# a golden file.
normalize() {
    fmt="$1"
    file="$2"
    case "$fmt" in
        eps)
            # Deterministic since 2026-08-04. Until then %%Title: embedded the
            # output PATH, and this hook rewrote it to a constant so goldens
            # could be compared at all. %%Title now carries the source .mg name
            # instead, so the file no longer depends on where it was written.
            #
            # ⚠️ The hook was REMOVED, not left as a no-op: while it was here it
            # would have blessed a regression that put the path back — that line
            # was the one thing the golden could not see. Now it can.
            cat "$file"
            ;;
        svg)
            # SVG output is already fully deterministic (no embedded path or
            # timestamp). Identity transform, kept explicit as a hook for
            # any future normalization needs.
            cat "$file"
            ;;
        pdf)
            # Also deterministic: libharu embeds neither CreationDate nor /ID,
            # and the output does not depend on the destination path.
            cat "$file"
            ;;
        *)
            echo "normalize: unknown format '$fmt'" >&2
            return 1
            ;;
    esac
}

ok_count=0
fail_count=0
error_count=0
psfail_count=0
c3fail_count=0
imgfail_count=0
errfail_count=0
galfail_count=0
trfail_count=0
docfail_count=0
citafail_count=0
humofail_count=0
simfail_count=0
err_ok=0

for example in $EXAMPLES; do
    # Capa 3 (paridad entre backends): acumuladores por ejemplo. Se llenan al vuelo
    # dentro del loop de formatos (antes de borrar el tmpdir) y se comparan al salir.
    c3_text_eps=""; c3_text_svg=""; c3_text_pdf=""; c3_filled_lines=0
    c3_grad_eps=0; c3_grad_svg=0; c3_grad_pdf=0
    # La invariante de GEOMETRÍA necesita las TRES salidas a la vez, así que se
    # copian aquí (el tmpdir de cada formato muere al final de su vuelta).
    c3dir="$(mktemp -d)"
    for fmt in $FORMATS; do
        base="$example.$fmt"
        tmpdir="$(mktemp -d)"
        outfile="$tmpdir/$base"

        ( cd "$EXDIR" && "$MG" "$example.mg" "$outfile" ) >/dev/null 2>/dev/null
        status=$?

        if [ $status -ne 0 ] || [ ! -s "$outfile" ]; then
            echo "ERROR $base (mg exit=$status, output-exists=$( [ -f "$outfile" ] && echo yes || echo no ))"
            error_count=$((error_count + 1))
            rm -rf "$tmpdir"
            continue
        fi

        # Validez PostScript del EPS: independiente del golden y de $MODE (en
        # capture evita bendecir un EPS que no interpreta). Ver GS_BIN arriba.
        if [ "$fmt" = "eps" ] && [ -n "$GS_BIN" ]; then
            if ! "$GS_BIN" -q -dNOPAUSE -dBATCH -sDEVICE=nullpage "$outfile" >/dev/null 2>&1; then
                echo "PSFAIL $base (Ghostscript rechaza el EPS: prólogo/undefined)"
                psfail_count=$((psfail_count + 1))
            fi
        fi

        normfile="$tmpdir/$base.norm"
        normalize "$fmt" "$outfile" > "$normfile"

        if [ "$MODE" = "capture" ]; then
            cp "$normfile" "$GOLD/$base"
            echo "captured $base"
        else
            if [ ! -f "$GOLD/$base" ]; then
                echo "FAIL  $base (no golden file present; run 'capture' first)"
                fail_count=$((fail_count + 1))
            elif diff -q "$GOLD/$base" "$normfile" >/dev/null 2>&1; then
                echo "ok    $base"
                ok_count=$((ok_count + 1))
            else
                echo "FAIL  $base"
                fail_count=$((fail_count + 1))
            fi
        fi

        # Capa 3: extrae las métricas de esta salida ANTES de borrar el tmpdir.
        # EPS y SVG se leen con grep tal cual. El PDF va COMPRIMIDO desde el
        # 2026-10-19 (FlateDecode), así que se lee una copia INFLADA por
        # tools/pdfinflate.py; el golden sigue comparando el archivo comprimido, que
        # es lo que recibe el usuario. Sin python3 el PDF sale de (a) y (d) —se
        # marcan con «-»— y esas dos comparan solo EPS contra SVG.
        case "$fmt" in
            eps) c3_text_eps=$(grep -cE '\)[[:space:]]*(show|cshow|rshow|ashow)$' "$outfile")
                 c3_grad_eps=$(grep -ao 'shfill' "$outfile" | wc -l | tr -d ' ')
                 # `clip newpath` es el de la primitiva; `gsave clip`, el de tramados y
                 # degradados, que en el PDF también dejan un W.
                 c3_clip_eps=$(grep -c 'clip newpath$' "$outfile")
                 c3_clipint_eps=$(grep -c '^gsave clip$' "$outfile") ;;
            # `| wc -l` porque grep -c cuenta LÍNEAS y los tspans de un <text> van
            # todos en la misma. ⚠️ El `tr -d ' '` no sobra: el wc de BSD (macOS)
            # rellena con espacios a la izquierda —«      18»— y el de GNU no, así
            # que la comparación de cadenas de abajo daba 24 C3FAIL falsos en el
            # primer CI que corrió en un Mac, con los tres conteos IGUALES.
            svg) c3_text_svg=$(grep -ao '<tspan' "$outfile" | wc -l | tr -d ' ')
                 c3_filled_lines=$(grep -oE '<path d="M [-0-9.e ]+ L [-0-9.e ]+ " fill="#[0-9a-fA-F]{6}"[^>]*>' "$outfile" | grep -c 'stroke="none"')
                 # USOS, no definiciones: dos formas con el mismo degradado y la
                 # misma caja comparten un <linearGradient>, así que contar defs
                 # daría 1 donde EPS emite 2 shfill.
                 c3_grad_svg=$(grep -ao 'fill="url(#mggrad' "$outfile" | wc -l | tr -d ' ')
                 c3_clip_svg=$(grep -c '^<g clip-path=' "$outfile") ;;
            pdf) if [ -z "$PY_BIN" ]; then
                     c3_text_pdf="-"; c3_grad_pdf="-"; c3_clip_pdf="-"
                 elif inflout="$("$PY_BIN" -I "$ROOT/tools/pdfinflate.py" "$outfile" "$c3dir/$base" 2>&1)"; then
                     c3_text_pdf=$(grep -acE '(Tj|TJ)$' "$c3dir/$base")
                     c3_grad_pdf=$(grep -aoE '/Sh[0-9]+ sh' "$c3dir/$base" | wc -l | tr -d ' ')
                     # Con el operador que sigue: una fuente incrustada puede traer una «W» suelta.
                     c3_clip_pdf=$(grep -a -A1 '^W$' "$c3dir/$base" | grep -acE '^(n|S|s|f|B|b)$')
                 else
                     # Si no se puede inflar, contar sobre binario comprimido daría
                     # cero de todo: falla aquí en vez de salir verde por omisión.
                     echo "C3FAIL $example (no se pudo inflar el PDF: $inflout)"
                     c3fail_count=$((c3fail_count + 1))
                 fi ;;
        esac
        [ "$fmt" = "pdf" ] || cp "$outfile" "$c3dir/$base"

        rm -rf "$tmpdir"
    done

    # Capa 3: paridad entre backends (independiente del golden y de $MODE, como la
    # compuerta gs). Solo si los tres formatos se renderizaron (si alguno falló, ya
    # lo contó error_count). Ver el bloque de comentario del encabezado.
    if [ -n "$c3_text_eps" ] && [ -n "$c3_text_svg" ] && [ -n "$c3_text_pdf" ]; then
        if [ "$c3_text_eps" != "$c3_text_svg" ] || { [ "$c3_text_pdf" != "-" ] && [ "$c3_text_eps" != "$c3_text_pdf" ]; }; then
            echo "C3FAIL $example (texto EPS/SVG/PDF = $c3_text_eps/$c3_text_svg/$c3_text_pdf: un backend omite texto)"
            c3fail_count=$((c3fail_count + 1))
        fi
        if [ "$c3_filled_lines" != "0" ]; then
            echo "C3FAIL $example (SVG: $c3_filled_lines línea(s) rellena(s) sin trazo → stroke perdido)"
            c3fail_count=$((c3fail_count + 1))
        fi
        # Invariante (d): RELLENOS DEGRADADOS (§4.14). Cada área con gradiente deja
        # exactamente una operación de sombreado en cada formato —`shfill` en EPS,
        # `fill="url(#mggrad…)"` en SVG, `/ShN sh` en PDF—, y los tres conteos deben
        # coincidir. Es la clase de cosa que un backend omite EN SILENCIO: si SVG
        # dibuja el degradado y PDF sale plano, cada salida es byte-estable y el
        # golden bendice las dos. Como (a) y (b), compara backend contra backend.
        if [ "$c3_grad_eps" != "$c3_grad_svg" ] || { [ "$c3_grad_pdf" != "-" ] && [ "$c3_grad_eps" != "$c3_grad_pdf" ]; }; then
            echo "C3FAIL $example (degradados EPS/SVG/PDF = $c3_grad_eps/$c3_grad_svg/$c3_grad_pdf: un backend omite el relleno)"
            c3fail_count=$((c3fail_count + 1))
        fi
        # Invariante (f): RECORTES. Uno que falte en un formato deja ver lo que los otros
        # dos ocultan, y cada salida sigue siendo byte-estable.
        if [ "$c3_clip_eps" != "$c3_clip_svg" ] || { [ "$c3_clip_pdf" != "-" ] && [ "$((c3_clip_eps + c3_clipint_eps))" != "$c3_clip_pdf" ]; }; then
            echo "C3FAIL $example (recortes EPS/SVG/PDF = $c3_clip_eps(+$c3_clipint_eps)/$c3_clip_svg/$c3_clip_pdf: un backend omite un clip)"
            c3fail_count=$((c3fail_count + 1))
        fi
        # Invariante (c): GEOMETRÍA de arcos y elipses igual en los tres backends.
        # Es la única que no tiene escapatoria por bendición: no compara contra un
        # golden sino un backend contra otro, así que `capture` no puede callarla.
        # Se omite con aviso si no hay python3, igual que la galería.
        if [ -n "$PY_BIN" ]; then
            if ! arcout="$("$PY_BIN" "$ROOT/tools/arcparity.py" \
                    "$c3dir/$example.eps" "$c3dir/$example.svg" "$c3dir/$example.pdf" 2>&1)"; then
                echo "C3FAIL $example (geometría de arcos difiere entre backends):"
                echo "$arcout" | sed 's/^/         /'
                c3fail_count=$((c3fail_count + 1))
            fi
            # Invariante (e): la CARA de cada trozo de texto, igual en los tres.
            if ! fontout="$("$PY_BIN" "$ROOT/tools/fontparity.py" \
                    "$c3dir/$example.eps" "$c3dir/$example.svg" "$c3dir/$example.pdf" 2>&1)"; then
                echo "C3FAIL $example (cara tipográfica difiere entre backends):"
                echo "$fontout" | sed 's/^/         /'
                c3fail_count=$((c3fail_count + 1))
            fi
        fi
    fi
    rm -rf "$c3dir"
done

# --- Compuerta 4: docs/img al día -------------------------------------------
# El render publicado tiene que coincidir con lo que el compilador produce HOY.
# Independiente del golden y de $MODE (como gs y la Capa 3): en `capture` avisa de
# que falta regenerar, pero NO lo hace — ver el bloque del encabezado. La comparación
# es directa porque la salida SVG ya es determinista y no embebe la ruta.
#
# Se itera sobre docs/img/*.svg, no sobre $EXAMPLES: así también entran las variantes
# (con su .mg al lado) y ningún render publicado puede quedarse sin vigilar.
for svg in "$IMGDIR"/*.svg; do
    [ -f "$svg" ] || continue
    name="$(basename "$svg" .svg)"
    src="$(img_source "$name")"
    if [ -z "$src" ]; then
        echo "IMGFAIL docs/img/$name.svg (huérfano: no hay $name.mg en examples/ ni junto al render)"
        imgfail_count=$((imgfail_count + 1))
        continue
    fi
    imgtmp="$(mktemp -d)"
    if ( cd "$(dirname "$src")" && "$MG" "$(basename "$src")" "$imgtmp/$name.svg" ) >/dev/null 2>&1 \
       && [ -s "$imgtmp/$name.svg" ]; then
        if ! diff -q "$svg" "$imgtmp/$name.svg" >/dev/null 2>&1; then
            echo "IMGFAIL docs/img/$name.svg (rancio: no es lo que compila hoy; './run.sh images' lo regenera)"
            # Una compuerta que falla sin decir POR QUÉ es una mala compuerta: es
            # la regla que release.yml aplica a la comparación entre plataformas,
            # y aquí faltaba. Se añadió el 2026-08-04, cuando esta compuerta paró
            # un release desde macOS diciendo solo «rancio» — con el archivo en
            # una máquina que nadie del proyecto tiene, o sea sin diagnóstico
            # posible. Se acotan líneas y ancho porque un path de SVG es enorme.
            echo "  líneas que difieren: $(diff "$svg" "$imgtmp/$name.svg" | grep -c '^[<>]')"
            diff "$svg" "$imgtmp/$name.svg" | grep '^[<>]' | head -6 | cut -c1-200 \
                | sed 's/^/  /'
            imgfail_count=$((imgfail_count + 1))
        fi
    else
        echo "IMGFAIL docs/img/$name.svg (mg falló al compilar su fuente $src)"
        imgfail_count=$((imgfail_count + 1))
    fi
    rm -rf "$imgtmp"
done

# --- Compuerta 6: la GALERÍA al día (galfail) --------------------------------
# docs/galeria.html y docs/gallery.html (es + en, 2026-07-27) son salida publicada
# y DERIVADA (la sirve GitHub Pages), y lo que las vuelve rancias no es tocar el
# motor sino editar un COMENTARIO: la página lleva incrustados el encabezado y el
# código fuente completo de cada ejemplo. O sea que ninguna de las otras cinco
# compuertas puede verlo — imgfail vigila los renders, y un cambio de comentario
# no mueve un solo byte de ningún .svg. `galeria.py --check` mira las DOS.
#
# Se compara regenerando en memoria (galeria.py --check), no por mtime. Se omite
# con aviso si no hay python3, igual que gs.
if command -v python3 >/dev/null 2>&1; then
    if ! galout="$(python3 "$ROOT/tools/galeria.py" --check 2>&1)"; then
        echo "GALFAIL galería ($galout)"
        galfail_count=$((galfail_count + 1))
    fi
else
    echo "WARN: python3 no encontrado; se omite la compuerta de la galería"
fi

# --- Compuerta 6-bis: el Modelfile del agente al día (galfail) ---------------
# docs/modelfile_llm.txt es GENERADO y committeado, como docs/img y la galería, y
# hasta el 2026-08-04 no lo miraba nada: se encontró con 7.4k bytes de atraso —la
# §15 de la referencia y los ejemplos habían cambiado— sin que ninguna compuerta
# pudiera verlo.
#
# ⚠️ Es el asset derivado de MÁS fuentes del repo: la §15 de docs/referencia.md, los
# ocho ejemplos de su lista, y desde el 2026-08-04 las reglas duras de
# skills/figuras-mg/SKILL.md. Cualquiera de las tres lo deja rancio, y ninguna avisa.
# Cuenta en galfail porque es la misma clase de fallo —salida generada que se pudre—
# y no merece un contador propio.
if command -v python3 >/dev/null 2>&1; then
    if ! mfout="$(python3 "$ROOT/tools/generar_modelfile.py" --check 2>&1)"; then
        echo "GALFAIL modelfile del agente ($mfout)"
        galfail_count=$((galfail_count + 1))
    fi
fi

# --- Compuerta 7: la referencia en INGLÉS al día (trfail) --------------------
# docs/reference.md es la traducción de docs/referencia.md y, a diferencia de
# docs/img o la galería, NO SE PUEDE REGENERAR: traducir es trabajo humano. Así
# que esta compuerta no compara contenidos —no sabría— sino PROCEDENCIA:
# reference.md lleva grabado el hash del referencia.md del que se tradujo, y aquí
# se comprueba que siga siendo el vigente.
#
# No dice si la traducción es buena; dice si es VIEJA, que es justo lo que nadie
# notaba: el 2026-07-27 llevaba 88 líneas de atraso en 5 commits, y lo que le
# faltaba era precisamente lo más nuevo (marker_at, arcos elípticos, la regla de
# la ruta log) — o sea lo que más querría leer alguien de fuera.
#
# Se re-sella A MANO, y a propósito: es la única forma de que sellar signifique
# "ya traduje", en vez de ser un efecto colateral de otra cosa.
REFES="$ROOT/docs/referencia.md"
REFEN="$ROOT/docs/reference.md"
if [ -f "$REFES" ] && [ -f "$REFEN" ] && command -v git >/dev/null 2>&1; then
    tr_want="$(git hash-object "$REFES" 2>/dev/null)"
    tr_got="$(sed -n 's/.*translated-from: referencia.md @ \([0-9a-f]*\).*/\1/p' "$REFEN" | head -1)"
    if [ -z "$tr_got" ]; then
        echo "TRFAIL docs/reference.md no declara de qué referencia.md se tradujo"
        echo "       añade al final:  <!-- translated-from: referencia.md @ $tr_want -->"
        trfail_count=$((trfail_count + 1))
    elif [ "$tr_want" != "$tr_got" ]; then
        echo "TRFAIL docs/reference.md está RANCIA (referencia.md cambió desde la traducción)"
        echo "       diferencias:  git diff $tr_got -- docs/referencia.md"
        echo "       tras traducir, sella con:  <!-- translated-from: referencia.md @ $tr_want -->"
        trfail_count=$((trfail_count + 1))
    fi
fi

# --- Compuerta 9: los BLOQUES DE CÓDIGO de la documentación (docfail) --------
# Las otras ocho vigilan la SALIDA del compilador. Ninguna mira lo que la
# documentación AFIRMA, y una afirmación falsa es peor que un bug: es un bug que
# el lector copia con confianza. Nació el 2026-07-29 preguntándose qué contexto
# necesita un agente externo para escribir una figura, y en su primera corrida
# encontró un ⚠️ de §10 que enseñaba `smooth(&nodos)` como LA forma correcta —y no
# compila: los generadores exigen bloque literal—. Llevaba ahí sin que nada lo
# viera, en los dos idiomas.
#
# Un humano tropieza y desconfía del documento; un modelo de lenguaje obedece,
# así que para él la referencia es la única fuente de verdad. Cada bloque declara
# EN EL PROPIO .md lo que espera (mg-noexec para notación, mg-expect-error para un
# contraejemplo deliberado), y no hay lista aquí que se desincronice. Se omite con
# aviso si no hay python3, igual que gs.
if command -v python3 >/dev/null 2>&1; then
    # skills/figuras-mg/SKILL.md entra aquí por la MISMA razón que la referencia, y con
    # más motivo: es el contexto que se le da a un agente, y un agente OBEDECE. Nació
    # fuera del repo (en una carpeta de curso) y al traerlo se le encontró una regla
    # FALSA —decía que una flecha invade lo que señala; se midió y su punta cae en el
    # vértice—. Vivía sin que nada la compilara. Ver bitácora 2026-08-04.
    if ! docout="$(python3 "$ROOT/tools/docblocks.py" docs/referencia.md docs/reference.md \
                          skills/figuras-mg/SKILL.md 2>&1)"; then
        echo "DOCFAIL bloques de código de la documentación:"
        echo "$docout" | sed 's/^/        /'
        docfail_count=$((docfail_count + 1))
    fi
else
    echo "WARN: python3 no encontrado; se omite la compuerta de bloques de documentación"
fi

# --- Compuerta 10: las CITAS de la documentación (citafail) ------------------
# La 9 compila lo que la documentación ENSEÑA y caza lo que el lenguaje rechaza.
# Ésta comprueba que lo que la documentación CITA siga siendo lo que el archivo
# dice — y son fallos disjuntos: una cita rancia es MetaGráfica perfectamente
# válida, solo que ya no es la del archivo, así que COMPILA y la 9 la bendice.
# Verificado el 2026-08-05 reintroduciendo el caso real: docblocks.py sobre el
# mismo README responde `ok compilan=5 fallos=0` mientras ésta falla.
#
# Nació ese día, y del peor modo: al arreglar un aborto de franck_condon.mg se
# cambió una línea que los DOS README citaban textualmente. Todo siguió
# compilando, las ocho compuertas siguieron en verde, y la portada del proyecto
# quedó enseñando una línea que ya no existía.
#
# ⚠️ Es la única que compara la DOCUMENTACIÓN contra el ÁRBOL. Las demás comparan
# contra un golden (bendecible) o salida contra salida. Aquí no hay nada que
# bendecir: o la cita está en el archivo o no está.
if command -v python3 >/dev/null 2>&1; then
    if ! citaout="$(python3 "$ROOT/tools/citas.py" README.md README.es.md \
                           docs/referencia.md docs/reference.md 2>&1)"; then
        echo "CITAFAIL citas de la documentación:"
        echo "$citaout" | sed 's/^/        /'
        citafail_count=$((citafail_count + 1))
    fi
else
    echo "WARN: python3 no encontrado; se omite la compuerta de citas"
fi

# --- Compuerta: cada SÍMBOLO sale como lo que es (simfail) -------------------
if command -v python3 >/dev/null 2>&1; then
    if ! simout="$(python3 "$ROOT/tools/simbolos.py" 2>&1)"; then
        echo "SIMFAIL símbolos que no salen como lo que son:"
        echo "$simout" | sed 's/^/        /' | head -40
        simfail_count=$((simfail_count + 1))
    fi
else
    echo "WARN: python3 no encontrado; se omite la compuerta de símbolos"
fi

# --- Compuerta 11: HUMO de las herramientas auxiliares (humofail) ------------
# Las otras nueve vigilan la salida, la documentación o el árbol. Ninguna corre las
# herramientas de tools/ que no participan en un `check`, y ésas se rompen SOLAS:
# dependen de la interfaz de otras (`ver.sh`), de nombres del corpus y de binarios
# externos, y nada las ejercita. La regresión no se descubre al introducirla sino
# el día que hacen falta.
#
# Hoy vigila dos. La primera, tools/clip_parametrico.sh, el clip paramétrico de
# plan_promocion.md §5. Basta con un barrido de DOS cuadros: lo que se comprueba
# es que la cadena entera —sustituir el parámetro, compilar con mg, rasterizar por
# ver.sh, armar el GIF— siga en pie, no cómo se ve.
#
# ⚠️ NO compara bytes, a propósito, y es la única que se prohíbe hacerlo: el GIF
# sale byte-idéntico entre corridas (medido), pero esa determinación es de la
# paleta de ffmpeg y del rasterizador de Chrome, no del compilador, y nadie fija
# esas versiones. Un golden aquí sería verde en esta máquina y rojo en la
# siguiente. Por eso el GIF tampoco va en git: ver plan_promocion.md §5.
if [ -x "$MG" ] && command -v ffmpeg >/dev/null 2>&1 && command -v magick >/dev/null 2>&1 \
   && { command -v google-chrome >/dev/null 2>&1 || command -v chromium >/dev/null 2>&1 \
        || command -v chromium-browser >/dev/null 2>&1; }; then
    humo_gif="$(mktemp -d)/humo.gif"
    if humo_out="$(bash "$ROOT/tools/clip_parametrico.sh" \
                        --de 0.028 --a 0.029 --paso 0.001 --pausa 1 \
                        -o "$humo_gif" 2>&1)"; then
        # Un GIF de verdad, no un archivo vacío que ffmpeg dejó al fallar a medias.
        if [ "$(head -c 6 "$humo_gif" 2>/dev/null)" != "GIF89a" ]; then
            echo "HUMOFAIL tools/clip_parametrico.sh terminó bien pero no dejó un GIF válido"
            humofail_count=$((humofail_count + 1))
        fi
    else
        echo "HUMOFAIL tools/clip_parametrico.sh (el clip de plan_promocion.md §5) ya no corre:"
        echo "$humo_out" | sed 's/^/        /'
        humofail_count=$((humofail_count + 1))
    fi
    rm -rf "$(dirname "$humo_gif")"
else
    echo "WARN: faltan mg/ffmpeg/magick/navegador; se omite la compuerta de humo"
fi

# Y vigila una segunda: tools/simplifica_mg.py, que decima los polygon/polyline
# literales de un .mg generado para producir la variante ligera que se usa a tamaño
# de logo. Se rompe sola por la misma razón que la anterior —depende del FORMATO en
# que geo2mg.py emite los mapas de lib/, que no es contrato de nadie—, y su usuario
# vive fuera de este repo, así que aquí no hay figura que la ejercite.
#
# Lo que se comprueba es la cadena completa: decimar el mapa, que el resultado siga
# siendo MetaGráfica que `mg` compila, y que de verdad haya quitado vértices. Ese
# último es el que caza el fallo callado: si el regex deja de reconocer los bloques,
# el tool copia el archivo intacto, termina con éxito y compila igual de bien.
if command -v python3 >/dev/null 2>&1 && [ -x "$MG" ]; then
    humo_dir="$(mktemp -d)"
    # eps deliberadamente GRANDE (0.02, no el 0.004 de un logo): lo que se afirma aquí es
    # «sigue reconociendo los bloques y quitando puntos», no una calidad visual, y con un
    # eps del orden del de lib/ el margen quedaría a merced de lo decimado que esté el mapa.
    if humo_out="$(python3 "$ROOT/tools/simplifica_mg.py" "$ROOT/lib/fulldisk_map.mg" \
                       --eps 0.02 -o "$humo_dir/mapa.mg" 2>&1)"; then
        printf 'display_size 2 2\nworld_window -1 1  -1 1\ninclude "mapa.mg"\nFullDiskMap(scale=1, at=(0,0))\n' \
            > "$humo_dir/logo.mg"
        if ! (cd "$humo_dir" && "$MG" logo.mg logo.svg) >/dev/null 2>&1; then
            echo "HUMOFAIL tools/simplifica_mg.py dejó un .mg que bin/mg no compila"
            humofail_count=$((humofail_count + 1))
        else
            # Se cuentan NÚMEROS, no vértices: el derivado trae además los del encabezado
            # de procedencia. Por eso el umbral no es «bajó» sino «bajó a menos de la
            # mitad» — a eps=0.02 el mapa queda en el 13 %, así que hay margen de sobra y
            # la holgura del encabezado no puede colarse por él.
            n_antes=$(grep -oE '[-0-9.]+' "$ROOT/lib/fulldisk_map.mg" | wc -l)
            n_despues=$(grep -oE '[-0-9.]+' "$humo_dir/mapa.mg" | wc -l)
            if [ "$n_despues" -gt $((n_antes / 2)) ]; then
                echo "HUMOFAIL tools/simplifica_mg.py apenas decimó ($n_antes -> $n_despues números; se esperaba ~13 %):"
                echo "        ¿dejó de reconocer los bloques polygon/polyline de lib/?"
                humofail_count=$((humofail_count + 1))
            fi
        fi
    else
        echo "HUMOFAIL tools/simplifica_mg.py ya no corre:"
        echo "$humo_out" | sed 's/^/        /'
        humofail_count=$((humofail_count + 1))
    fi
    rm -rf "$humo_dir"
else
    echo "WARN: falta python3 o bin/mg; se omite el humo de simplifica_mg.py"
fi

# --- Humo de la línea de órdenes ---------------------------------------------
# Va aquí y no en test/errors/ porque allí nadie exige un stderr VACÍO. Primera
# afirmación: compilar bien no dice NADA por stderr en ninguno de los tres
# backends.
if [ -x "$MG" ]; then
    cli_dir="$(mktemp -d)"
    printf 'polyline { 0 0  1 1 }\n' > "$cli_dir/f.mg"
    for ext in eps svg pdf; do
        if ! "$MG" "$cli_dir/f.mg" "$cli_dir/f.$ext" >/dev/null 2>"$cli_dir/err" || [ -s "$cli_dir/err" ]; then
            echo "HUMOFAIL mg a .$ext: una figura limpia debe compilar sin escribir en stderr; dijo: $(head -1 "$cli_dir/err")"
            humofail_count=$((humofail_count + 1))
        fi
    done
    # Lo primero que teclea alguien nuevo: la ayuda, la versión y una salida sin extensión.
    for op in -h --help; do
        if ! "$MG" $op 2>"$cli_dir/err" | grep -q 'mg ' || [ -s "$cli_dir/err" ]; then
            echo "HUMOFAIL mg $op: debe dar la ayuda por stdout y nada por stderr"
            humofail_count=$((humofail_count + 1))
        fi
    done
    version="$(sed -n 's/^#define MG_VERSION *"\(.*\)".*/\1/p' "$ROOT/include/version.h")"
    for op in -v --version; do
        if [ "$("$MG" $op 2>&1)" != "MetaGráfica $version" ]; then
            echo "HUMOFAIL mg $op: debe decir «MetaGráfica $version»; dijo: $("$MG" $op 2>&1 | head -1)"
            humofail_count=$((humofail_count + 1))
        fi
    done
    if ! "$MG" "$cli_dir/f.mg" "$cli_dir/salida" >/dev/null 2>&1 \
       || [ "$(head -c 5 "$cli_dir/salida.pdf" 2>/dev/null)" != "%PDF-" ]; then
        echo "HUMOFAIL mg f.mg salida: sin extensión debe escribir salida.pdf"
        humofail_count=$((humofail_count + 1))
    fi
    rm -rf "$cli_dir"
fi

# --- Compuerta 5: pruebas NEGATIVAS (errfail) --------------------------------
# Las otras cuatro compuertas miran salida EXITOSA, así que los ~150 caminos de
# error del compilador (evalError/parseError/exit) no tenían una sola prueba. Y su
# regresión natural es la peor: volver al SILENCIO — la familia de bugs más
# recurrente del proyecto (coordenadas sobrantes descartadas, el bool de
# emitStyleAttr ignorado, el punto muerto de fig1...). Un diagnóstico que deja de
# dispararse no mueve un byte de ningún golden.
#
# Cada test/errors/*.mg declara EN SÍ MISMO lo que espera (va en git, a diferencia
# de test/golden, y no hay dos listas que desincronizar):
#     % EXPECT: <fragmento que debe aparecer en stderr>
#     % EXPECT_AT: <línea>:<columna>     (opcional)
#
# EXPECT_AT se refiere al propio fixture y se exige CON su nombre —`caso.mg:4:8:`—,
# así que también vigila que el archivo principal se nombre (2026-12-08; antes salía
# `4:8` a secas y solo un include llevaba su ruta). Un error dentro de un include se
# fija con su ruta en el EXPECT, como hace include_linea.
#
# ...o, para un diagnóstico NO fatal (`warn`, que imprime y sigue):
#     % EXPECT_WARN: <fragmento que debe aparecer en stderr>
#
# ...o, para un caso LEGÍTIMO que debe compilar limpio (en los TRES backends) sin
# disparar un diagnóstico:
#     % EXPECT_NO_WARN: <fragmento que NO debe aparecer en stderr>
#
# Opcional, para `EXPECT` y `EXPECT_WARN`: el archivo de salida que se le pide
# a mg, para probar la línea de comandos y no solo el documento. Sin él, out.svg:
#     % OUTPUT: out.sgv
#
# Los avisos son el caso MÁS expuesto a la regresión por silencio que esta
# compuerta persigue, no el menos: un error que deja de darse rompe algo visible
# tarde o temprano, pero un aviso que deja de darse no rompe NADA — la salida
# sigue siendo byte-idéntica, las otras seis compuertas siguen en verde, y lo
# único que se pierde es la única pista que tenía el usuario. `EXPECT_WARN`
# invierte dos de las tres aserciones de abajo: exige exit 0 y exige que el
# archivo de salida SÍ se haya creado (avisar no es abortar), y mantiene la
# tercera, que es la que importa: el mensaje sigue saliendo.
#
# Se exigen TRES cosas, y cada una caza algo distinto:
#   (a) exit == 1 EXACTO, no "!= 0": un segfault también "falla". Ésta es la
#       aserción que caza el modo de falla de max_depth antes de su guarda (139).
#   (b) el fragmento aparece: que el diagnóstico siga existiendo.
#   (c) NO se creó el archivo de salida: la política de que un documento roto no
#       produce salida (la razón de que evalError e include sean fatales).
#
# Se compara un FRAGMENTO y no el mensaje completo a propósito: los mensajes son
# prosa que se va a reescribir, y un golden por bytes castigaría justo las mejoras
# de redacción. El fragmento fija la AFIRMACIÓN (qué constructo, qué está mal) y
# deja libre la forma.
#
# Corre en check y en capture (como gs y la Capa 3): no depende de bendecir nada.
for case in "$ERRDIR"/*.mg; do
    [ -f "$case" ] || continue
    name="$(basename "$case" .mg)"
    want="$(sed -n 's/^% EXPECT: //p' "$case" | head -1)"
    want_at="$(sed -n 's/^% EXPECT_AT: //p' "$case" | head -1)"
    want_warn="$(sed -n 's/^% EXPECT_WARN: //p' "$case" | head -1)"
    want_nowarn="$(sed -n 's/^% EXPECT_NO_WARN: //p' "$case" | head -1)"
    out="$(sed -n 's/^% OUTPUT: //p' "$case" | head -1)"
    [ -n "$out" ] || out="out.svg"
    if [ -z "$want" ] && [ -z "$want_warn" ] && [ -z "$want_nowarn" ]; then
        echo "ERRFAIL $name (el fixture no declara '% EXPECT: ...' ni '% EXPECT_WARN: ...')"
        errfail_count=$((errfail_count + 1))
        continue
    fi
    errtmp="$(mktemp -d)"
    ( cd "$ERRDIR" && "$MG" "$name.mg" "$errtmp/$out" ) >/dev/null 2>"$errtmp/stderr"
    code=$?
    if [ -n "$want_nowarn" ]; then
        # El reverso: un caso LEGÍTIMO que NO debe disparar el aviso. Un aviso con
        # falsos positivos es peor que no tenerlo —enseña a ignorarlo—, y esa
        # regresión tampoco mueve un byte de ningún golden.
        #
        # Éste es el ÚNICO caso que se compila a los TRES backends (los fatales
        # abortan antes de que el backend importe). La razón: aquí «compila limpio»
        # es la afirmación entera, y un backend puede abortar donde los otros dos
        # toleran — eso fue exactamente el arco de barrido cero, que tumbaba el PDF
        # con INVALID_GMODE mientras EPS y SVG lo dibujaban vacío. Con un solo
        # backend esta compuerta no lo habría visto, y las demás menos: sin archivo
        # PDF no hay golden que comparar ni tres salidas que confrontar.
        nowarn_bad=0
        for ext in svg eps pdf; do
            ( cd "$ERRDIR" && "$MG" "$name.mg" "$errtmp/out.$ext" ) >/dev/null 2>"$errtmp/stderr.$ext"
            code=$?
            if [ "$code" -ne 0 ]; then
                echo "ERRFAIL $name [$ext] (ABORTÓ con $code: el fixture debe compilar limpio)"
                echo "        dijo: $(head -1 "$errtmp/stderr.$ext")"
                nowarn_bad=1
            elif [ ! -e "$errtmp/out.$ext" ]; then
                echo "ERRFAIL $name [$ext] (salió con 0 PERO no dejó archivo de salida)"
                nowarn_bad=1
            elif grep -qF "$want_nowarn" "$errtmp/stderr.$ext"; then
                echo "ERRFAIL $name [$ext] (FALSO POSITIVO: avisó «$want_nowarn» en un caso legítimo)"
                nowarn_bad=1
            fi
        done
        if [ "$nowarn_bad" -ne 0 ]; then
            errfail_count=$((errfail_count + 1))
        else
            err_ok=$((err_ok + 1))
        fi
        rm -rf "$errtmp"
        continue
    fi
    if [ -n "$want_warn" ]; then
        # Diagnóstico NO fatal: compila, deja salida, y avisa.
        if [ "$code" -ne 0 ]; then
            echo "ERRFAIL $name (ABORTÓ con $code: el aviso «$want_warn» no debe ser fatal)"
            echo "        dijo: $(head -1 "$errtmp/stderr")"
            errfail_count=$((errfail_count + 1))
        elif ! grep -qF "$want_warn" "$errtmp/stderr"; then
            echo "ERRFAIL $name (compiló en silencio: se esperaba el aviso «$want_warn»)"
            errfail_count=$((errfail_count + 1))
        elif [ ! -e "$errtmp/$out" ]; then
            echo "ERRFAIL $name (avisó PERO no dejó archivo de salida: avisar no es abortar)"
            errfail_count=$((errfail_count + 1))
        else
            err_ok=$((err_ok + 1))
        fi
        rm -rf "$errtmp"
        continue
    fi
    if [ "$code" -eq 0 ]; then
        echo "ERRFAIL $name (COMPILÓ: se esperaba que fallara con «$want»)"
        errfail_count=$((errfail_count + 1))
    elif [ "$code" -ne 1 ]; then
        # 139 = SIGSEGV, 134 = abort: falla sucia. Es exactamente lo que hacía una
        # recursión sin max_depth, y lo que un "!= 0" habría dado por bueno.
        echo "ERRFAIL $name (salió con $code, no 1: no abortó limpio — ¿señal?)"
        errfail_count=$((errfail_count + 1))
    elif ! grep -qF "$want" "$errtmp/stderr"; then
        echo "ERRFAIL $name (falló, pero sin decir «$want»)"
        echo "        dijo: $(head -1 "$errtmp/stderr")"
        errfail_count=$((errfail_count + 1))
    elif [ -n "$want_at" ] && ! grep -qF " $name.mg:$want_at:" "$errtmp/stderr"; then
        echo "ERRFAIL $name (mensaje correcto pero no señala $name.mg:$want_at)"
        echo "        dijo: $(head -1 "$errtmp/stderr")"
        errfail_count=$((errfail_count + 1))
    elif [ -e "$errtmp/$out" ]; then
        echo "ERRFAIL $name (abortó con mensaje PERO dejó archivo de salida)"
        errfail_count=$((errfail_count + 1))
    else
        err_ok=$((err_ok + 1))
    fi
    rm -rf "$errtmp"
done

echo "---"
if [ "$MODE" = "capture" ]; then
    echo "capture done. errors: $error_count psfail: $psfail_count c3fail: $c3fail_count imgfail: $imgfail_count errfail: $errfail_count galfail: $galfail_count trfail: $trfail_count docfail: $docfail_count citafail: $citafail_count humofail: $humofail_count simfail: $simfail_count"
    if [ "$error_count" -ne 0 ] || [ "$psfail_count" -ne 0 ] || [ "$c3fail_count" -ne 0 ] || [ "$imgfail_count" -ne 0 ] || [ "$errfail_count" -ne 0 ] || [ "$galfail_count" -ne 0 ] || [ "$trfail_count" -ne 0 ] || [ "$docfail_count" -ne 0 ] || [ "$citafail_count" -ne 0 ] || [ "$humofail_count" -ne 0 ] || [ "$simfail_count" -ne 0 ]; then
        exit 1
    fi
    exit 0
else
    echo "check summary: ok=$ok_count fail=$fail_count error=$error_count psfail=$psfail_count c3fail=$c3fail_count imgfail=$imgfail_count errfail=$errfail_count galfail=$galfail_count trfail=$trfail_count docfail=$docfail_count citafail=$citafail_count humofail=$humofail_count simfail=$simfail_count (err_ok=$err_ok)"
    if [ "$fail_count" -ne 0 ] || [ "$error_count" -ne 0 ] || [ "$psfail_count" -ne 0 ] || [ "$c3fail_count" -ne 0 ] || [ "$imgfail_count" -ne 0 ] || [ "$errfail_count" -ne 0 ] || [ "$galfail_count" -ne 0 ] || [ "$trfail_count" -ne 0 ] || [ "$docfail_count" -ne 0 ] || [ "$citafail_count" -ne 0 ] || [ "$humofail_count" -ne 0 ] || [ "$simfail_count" -ne 0 ]; then
        exit 1
    fi
    exit 0
fi
