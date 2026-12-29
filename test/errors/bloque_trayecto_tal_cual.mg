% EXPECT: sqrt: argumento negativo: -40.000000
% `&p` entre llaves pone sus puntos TAL CUAL; `path q += &p` los suelda (los traslada). El
% ancho de `q` lo delata: de 0 a 4 si van tal cual, y de 0 a 3 si se sueldan.
display_size 5 5
path A = { 0 0 }
path p = { 1 1  4 4 }
path q = { &A }
path q += { &p }
x = sqrt(-10*path_width(&q))
