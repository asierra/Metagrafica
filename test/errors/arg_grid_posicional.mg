% EXPECT: sobra un valor sin nombre en grid; todos sus argumentos van con nombre
% `grid(1, 1)` compilaba y no dibujaba ninguna retícula.
display_size 5 5
world_window 0 5 0 5
grid(1, 1) { 1 1  4 4 }
