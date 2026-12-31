% EXPECT: un trayecto es un solo contorno: circle lleva un centro
display_size 5 5
world_window 0 5 0 5
path c = circle(1) { 1 1  3 3 }
bezier(&c)
