% EXPECT: polyline: `marker_size=` no dibuja nada sin un marcador
display_size 5 5
world_window 0 5 0 5
polyline(marker_size=9) { 1 1  4 4 }
