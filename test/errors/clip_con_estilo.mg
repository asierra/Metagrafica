% EXPECT: clip solo lleva el trayecto
display_size 5 5
world_window 0 5 0 5
clip(circle(1) { 1 1 }, color="red") { circle(2) { 1 1 } }
