% EXPECT: `A` es una variable, no un trayecto; se escribe sin el &: A
display_size 5 5
A = (1, 1)
polyline { 0 0  &A }
