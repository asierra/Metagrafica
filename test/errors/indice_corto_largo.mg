% EXPECT_WARN: «^10» solo pone «1» en el índice; si lo querías entero, escribe ^{10}
% Un índice sin llaves toma UN carácter, como en TeX. Es legal, pero `x^10` casi nunca
% quiere decir «x a la 1, por 0», y la figura sale mal sin que nada lo diga.

display_size 6 4
world_window 0 6 0 4

text("$x^10$") { 0.5 2 }
