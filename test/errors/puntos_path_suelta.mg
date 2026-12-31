% EXPECT: coordenada suelta sin pareja antes de un punto (x, y), en el literal de path
display_size 5 5
world_window 0 5 0 5
path p = { 1 (2,2) }
polyline(&p)
