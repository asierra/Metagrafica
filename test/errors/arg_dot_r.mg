% EXPECT: dot no usa `r=`: el radio, en puntos, va en `size=`
% `r` existe en circle, así que pasaba la lista común y dibujaba con radio 1.
display_size 5 5
world_window 0 5 0 5
dot(r=2) { 1 1 }
