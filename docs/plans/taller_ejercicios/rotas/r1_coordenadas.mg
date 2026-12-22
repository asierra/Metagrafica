% Una flecha que sale del círculo
display_size 8 6
world_window 0 8 0 6
r = 1
circle(r) { 2 3 }
polyline(marker_end="arrow") { 2 + r 3  6 3 }
