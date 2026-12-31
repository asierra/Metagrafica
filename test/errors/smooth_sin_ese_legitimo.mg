% EXPECT_NO_WARN: Aviso
% `smooth` no hace una S donde los nodos no la piden: ningún control pasa del cruce de
% las tangentes. Los nodos doblan siempre a la derecha, así que el ángulo solo puede bajar.
% Si sube, la prueba usa una variable que no existe y aborta.
display_size 6 6
world_window 0 6 0 6
path c = smooth { 1.5 1  2.4167 4.6  3.3333 4.825  4.25 4.96  5.1667 5.05 }
bezier(&c)
antes = angle_at(&c, 0.005, curve=true)
for i = 2 to 99 {
    a = angle_at(&c, i/100, curve=true)
    if a > antes + 0.01 { x = la_curva_hace_una_S }
    antes = a
}
