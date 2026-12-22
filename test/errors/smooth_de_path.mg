% EXPECT_NO_WARN: de los puntos de smooth
% `smooth(&nodos)` como EXPRESIÓN de path, no solo como primitiva de dibujo. Hasta el
% 2026-12-22 solo valía dibujándola: guardarla en un `path`, o pasarla a otra operación
% del álgebra, exigía los nodos escritos en un bloque literal.

display_size 8 6
world_window 0 4 -3 3
path nodos = { 0 0  1 2  3 1  4 3 }
path curva = smooth(&nodos)
bezier(&curva)
bezier(smooth(flip_y(&nodos)), color="red")
bezier(reverse(smooth(&nodos)), color="blue")
