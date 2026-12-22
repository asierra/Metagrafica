% EXPECT: circle no usa `from=`: para dibujar un tramo usa arc
% Dibujaba el círculo entero.
display_size 5 5
world_window 0 5 0 5
circle(1, from=0, to=90) { 2 2 }
