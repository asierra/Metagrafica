% EXPECT: bezier necesita 4, 7, 10… puntos de control, y con sus trayectos recibió 2
display_size 5 5
path A = { 1 1 }
bezier { 0 0  &A }
