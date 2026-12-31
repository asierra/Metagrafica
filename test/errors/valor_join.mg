% EXPECT: join: "redondo" no es un valor válido; usa "miter"
display_size 5 5
world_window 0 5 0 5
polyline(join="redondo") { 1 1  4 4 }
