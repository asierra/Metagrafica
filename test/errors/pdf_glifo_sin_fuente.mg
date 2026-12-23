% EXPECT_WARN: el PDF no puede dibujar U+0141 en sans-serif ni monoespaciada
% OUTPUT: out.pdf
% Helvetica y Courier se nombran sin incrustar, y su codificación no tiene Ł ł ı. En EPS y
% SVG salen; el PDF dejaba un hueco sin decirlo.
display_size 4 2
world_window 0 4 0 2
text("Łódź", font="sanserif") { 1 1 }
