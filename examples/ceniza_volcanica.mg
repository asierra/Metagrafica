% Descriptores de ceniza volcánica — histogramas GOES-16 ABI del Popocatépetl
%
% La Fig. 3 de un artículo de investigación publicado, en su fuente original: cinco
% histogramas (`polybar`) con los umbrales del algoritmo como `rule`, una `legend`
% automática que los rotula y un `table` de estadísticas por panel. Los conteos los
% genera `tools/hist2mg.py` a partir de las hojas de cálculo del estudio.
%
% NOTAS ————————————————————————————————————————————————————————————————
%
% PUBLICADA como Fig. 3 de: V. M. Jiménez-Escudero, G. Gómez-Rodríguez, A. Nieto-Torres,
% A. L. Martin-Del-Pozzo, A. Aguilar-Sierra y J. Prado-Molina, «Ash detection with
% ABI/GOES-16 images at Popocatépetl volcano, México», Journal of Applied Volcanology
% 15:21 (2026), https://doi.org/10.1186/s13617-026-00176-5. El artículo es CC BY-NC-ND
% 4.0; este fuente es del autor de la figura y va bajo la licencia del repositorio.
% La versión impresa pasó por la edición de la revista, que le cambió la fuente, subió
% las letras de panel junto a los títulos y reajustó las líneas de umbral; lo que sigue
% es lo que se entregó. Huellas de que es esta y no el matplotlib previo: «Frequency»,
% las desigualdades corregidas y la leyenda sin marco con la muestra a la DERECHA.
%
% DATOS: `ceniza_datos.mg`, generado por `tools/hist2mg.py` desde 159 .xlsx (2019, 2023
% y 2024; 54 205 píxeles de ceniza) que NO están en este repo. La configuración:
%     {"source": "<dir de los .xlsx>", "bins": 30, "panels": [
%       {"name": "a", "expr": "CMI_13 - CMI_15"},
%       {"name": "b", "expr": "CMI_11 - CMI_13", "view": [-3.5, 8.0]},
%       {"name": "c", "expr": "CMI_07 - CMI_13"},
%       {"name": "d", "expr": "CMI_04"}, {"name": "e", "expr": "CMI_13"}]}
%     python3 tools/hist2mg.py ceniza.json -o examples/ceniza_datos.mg
% VERIFICADOR: las cinco medias/SD/min/max coinciden con las tablas del artículo, y
% los cinco ymax (9844, 8793, 8678, 40341, 9133) con los del matplotlib original.
%
% ROTULACIÓN EN INGLÉS a propósito: es la del artículo.
%
% TRES DIFERENCIAS DELIBERADAS CON EL MATPLOTLIB DEL QUE SE PORTÓ:
%  1. «Frecuency» → «Frequency» en los cinco ejes y (errata del original).
%  2. Leyendas de umbral con la desigualdad correcta. El original decía
%     «ΔT2 < 0», «ΔT2 < −0.5», «ΔT3 < 2» y «Band 4 < 0»; el artículo y detect_ash.py usan
%     ΔT2 > 0 (CA), ΔT2 > −0.5 (HAP), ΔT3 > 2 y R1.37 > 0.002. En el panel d la línea va
%     en 0.002, el umbral real (el original la tenía bien en 0.002; la leyenda era la mala).
%  3. Las marcas de los ejes x se ponen A MANO por panel. La lógica anti-solapamiento
%     del original (descartar marcas a menos del 5% del rango) FALLÓ en dos paneles:
%     en a) «0.0» y «1» salen encimadas y se leen «0.01», y en b) «−0.5» y «0» se leen
%     «−0.50». Aquí los umbrales NO se meten en la malla: la malla es regular y el
%     valor notable lo dibuja `rule`, que es de lo que trata esa separación.
%
% El color de barra es el steelblue del original ya mezclado con su alpha=0.5 sobre
% blanco: MG no tiene transparencia, y el resultado impreso es el mismo.

% Lienzo al TAMAÑO DEL ORIGINAL (18x11 pulgadas) y con sus mismos cuerpos de letra.
% No es capricho: lo que hace legible una figura de cinco paneles es la razón entre el
% texto y el panel, y a 24 cm de ancho los rótulos se comían las cajas. La revista la
% escala al reducirla; la razón se conserva.
display_size 45.7 27.9
world_window 0 45.7 0 27.9

include "ceniza_datos.mg"

barra = "#a3c1da"
font "roman"
font_size 8                     % cuerpo de las marcas de eje (xtick/ytick del original)

% ——— panel a) ΔT₁ ————————————————————————————————————————————————————
plot(x=(-15, 10), y=(0, 10400), box=( 3.30, 17.35, 14.63, 26.20), frame=true) {
    polybar(&a_hist, width=a_width, fill=barra, color="black", line_width=0.4)
    rule(x=0, color="red",    dash="dashed", line_width=1.0,
         label="$\Delta T_1 < 0$ Confirmed ash",          label_at="legend")
    rule(x=1, color="orange", dash="dashed", line_width=1.2,
         label="$\Delta T_1 < 1$ High ash probability",   label_at="legend")
    xaxis(start=-15, step=2.5, decimals=1, label_size=13,
          label="$\Delta T_1$/n(BT 10.3 - 12.3 $\mu$m)")
    yaxis(step=2000, label="Frequency (pixels)", label_size=13, grid=true, grid_dash="dashed")
    legend(at="top-left", font_size=8, margin=12)
    table(at="top-right", col_widths=(41,55), decimals=3, label_col=true, font_size=7.5) {
        row("Mean", (a_mean))
        row("SD",   (a_sd))
        row("Min",  (a_min))
        row("Max",  (a_max))
    }
}
text("Distribution of $\Delta T_1$", align="center", size=14) { 8.97 26.75 }
text("/ba)", align="right", size=14) { 2.70 15.75 }

% ——— panel b) ΔT₂ ————————————————————————————————————————————————————
% La vista está recortada a (−3.5, 8): el binning es del rango completo y `hist2mg`
% emitió solo las 27 barras de dentro, porque `plot` no recorta.
plot(x=(b_view_lo, b_view_hi), y=(0, 9300), box=(18.53, 17.35, 29.87, 26.20), frame=true) {
    polybar(&b_hist, width=b_width, fill=barra, color="black", line_width=0.4)
    rule(x=0,    color="red",    dash="dashed", line_width=1.0,
         label="$\Delta T_2 > 0$ Confirmed ash",             label_at="legend")
    rule(x=-0.5, color="orange", dash="dashed", line_width=1.2,
         label="$\Delta T_2 > -0.5$ High ash probability",   label_at="legend")
    xaxis(start=-2, step=2, decimals=0, label_size=13,
          label="$\Delta T_2$/n(BT 8.4 - 10.3 $\mu$m)")
    yaxis(step=2000, label="Frequency (pixels)", label_size=13, grid=true, grid_dash="dashed")
    legend(at="center-right", font_size=8)
    table(at="top-right", col_widths=(41,55), decimals=3, label_col=true, font_size=7.5) {
        row("Mean", (b_mean))
        row("SD",   (b_sd))
        row("Min",  (b_min))
        row("Max",  (b_max))
    }
}
text("Distribution of $\Delta T_2$", align="center", size=14) { 24.20 26.75 }
text("/bb)", align="right", size=14) { 17.93 15.75 }

% ——— panel c) ΔT₃ ————————————————————————————————————————————————————
plot(x=(-10, 80), y=(0, 9200), box=(33.77, 17.35, 45.10, 26.20), frame=true) {
    polybar(&c_hist, width=c_width, fill=barra, color="black", line_width=0.4)
    rule(x=2, color="green", dash="dashed", line_width=1.0,
         label="$\Delta T_3 > 2$ Both", label_at="legend")
    xaxis(start=-10, step=10, decimals=0, label_size=13,
          label="$\Delta T_3$/n(BT 3.9 - 10.3 $\mu$m)")
    yaxis(step=2000, label="Frequency (pixels)", label_size=13, grid=true, grid_dash="dashed")
    legend(at="center-right", font_size=8)
    table(at="top-right", col_widths=(41,55), decimals=3, label_col=true, font_size=7.5) {
        row("Mean", (c_mean))
        row("SD",   (c_sd))
        row("Min",  (c_min))
        row("Max",  (c_max))
    }
}
text("Distribution of $\Delta T_3$", align="center", size=14) { 39.44 26.75 }
text("/bc)", align="right", size=14) { 33.17 15.75 }

% ——— panel d) Band 4 ————————————————————————————————————————————————
% ⚠️ La vista arranca en −0.02 y NO en 0. El umbral (0.002) está casi en el mínimo del
% dato (0), así que sobre el rango exacto la línea caería pegada al eje. Lo que se mueve
% es la VISTA, no el dato: `start=0` mantiene las marcas desde 0, y el hueco de la
% izquierda es solo aire.
plot(x=(-0.02, 0.35), y=(0, 42000), box=(10.92,  3.40, 22.25, 12.25), frame=true) {
    polybar(&d_hist, width=d_width, fill=barra, color="black", line_width=0.4)
    rule(x=0.002, color="green", dash="dashed", line_width=1.0,
         label="Band $4 > 0.002$ Both", label_at="legend")
    xaxis(start=0, step=0.05, decimals=2, label_size=13,
          label="Band 4 (1.37 $\mu$m)")
    yaxis(step=5000, label="Frequency (pixels)", label_size=13, label_gap=40,
          grid=true, grid_dash="dashed")
    legend(at="center-right", font_size=8)
    table(at="top-right", col_widths=(41,55), decimals=3, label_col=true, font_size=7.5) {
        row("Mean", (d_mean))
        row("SD",   (d_sd))
        row("Min",  (d_min))
        row("Max",  (d_max))
    }
}
text("Distribution of Band 4 (1.37 $\mu$m)", align="center", size=14) { 16.59 12.80 }
text("/bd)", align="right", size=14) { 10.32  1.80 }

% ——— panel e) Band 13 ———————————————————————————————————————————————
plot(x=(215, 315), y=(0, 9600), box=(26.15,  3.40, 37.48, 12.25), frame=true) {
    polybar(&e_hist, width=e_width, fill=barra, color="black", line_width=0.4)
    rule(x=273.15, color="gold", dash="dashed", line_width=1.0,
         label="Band $13 < 273.15$ High ash probability", label_at="legend")
    xaxis(start=220, step=20, decimals=0, label_size=13,
          label="Band 13 (10.3 $\mu$m)")
    yaxis(step=2000, label="Frequency (pixels)", label_size=13, grid=true, grid_dash="dashed")
    legend(at="top-left", font_size=8)
    table(at="top-right", col_widths=(41,55), decimals=3, label_col=true, font_size=7.5) {
        row("Mean", (e_mean))
        row("SD",   (e_sd))
        row("Min",  (e_min))
        row("Max",  (e_max))
    }
}
text("Distribution of Band 13 (10.3 $\mu$m)", align="center", size=14) { 31.82 12.80 }
text("/be)", align="right", size=14) { 25.55  1.80 }
