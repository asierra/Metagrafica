% EXPECT_NO_WARN: rror
% Un trayecto de uno o más puntos vale dentro de cualquier bloque de coordenadas, mezclado
% con números y con puntos. En `bezier` también entra una curva, que trae sus controles.
display_size 5 5
world_window 0 5 0 5
path A = { 1 1 }
path p = { 1 1  2 3  4 4 }
path c = smooth { 0 0  1 1  2 0 }
P = (3, 1)
struct S(&q) { polyline { &A  &q  5 0 } }
polyline { &A 2 2  P  &p ;  0 0  &A }
polygon { &p  4 1 }
dot(2) { &p }
smooth { &p  5 0 }
sine(half_cycles=2, amplitude=0.2) { &A 4 1 }
bezier { &c }
bezier { 0 0  &p }
rectangle { &A 2 2 }
text("x") { &A }
S(&p)
struct S2() { dot(1) { 0 0 } }
place(S2) { &p }
