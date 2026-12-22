% EXPECT: grid necesita dos puntos, { x1 y1  x2 y2 }, y recibió 1
% No dibujaba nada y no avisaba.
display_size 5 5
world_window 0 5 0 5
grid(xstep=1, ystep=1) { 1 1 }
