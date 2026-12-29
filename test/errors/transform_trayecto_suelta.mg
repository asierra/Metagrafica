% EXPECT: `rotate(…)` da un trayecto nuevo, que hay que guardar o dibujar
% EXPECT_AT: 5:1
display_size 5 5
path p = { 1 1  4 4 }
rotate(&p, 30)
