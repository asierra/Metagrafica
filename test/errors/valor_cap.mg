% EXPECT: cap: "redondo" no es un valor válido; usa "butt"
display_size 5 5
world_window 0 5 0 5
polyline(cap="redondo") { 1 1  4 4 }
