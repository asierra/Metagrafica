% EXPECT: dash: ese valor no es una cadena; usa "solid"
% El patrón a mano no está construido: la lista se aceptaba y salía una línea continua.
display_size 5 5
world_window 0 5 0 5
polyline(dash=[10, 2]) { 1 1  4 4 }
