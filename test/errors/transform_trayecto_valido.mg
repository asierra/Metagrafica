% EXPECT_NO_WARN: rror
% Las transformaciones de un trayecto, sueltas, anidadas y entre llaves. `scale (2)`, con
% espacio, sigue siendo una variable y un valor.
display_size 5 5
world_window -5 5 -5 5
path p = { 1 1  2 3 }
path c = smooth { 0 0  1 1  2 0 }
polyline(rotate(&p, 90), color="red")
polyline(scale(translate(&p, 1, 0), 0.5))
path q = concat(&c, scale(&c, 1, -0.5))
bezier(&q)
bezier { shear(&c, 1, 0) }
polyline { 0 0  reverse(&p)  rotate(&p, 180)  1 1 }
polygon { &p  sample(&c, 9, curve=true) }
scale = 2
polyline { 0 0  scale (2) }
