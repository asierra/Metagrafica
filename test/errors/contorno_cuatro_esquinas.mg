% EXPECT: un trayecto es un solo contorno: rectangle lleva dos esquinas
display_size 5 5
world_window 0 5 0 5
path r = rectangle { 0 0  1 1  2 2  3 3 }
polygon(&r)
