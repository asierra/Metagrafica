% EXPECT: dash: "dash" no es un valor válido; usa "solid"
display_size 5 5
world_window 0 5 0 5
polyline(dash="dash") { 1 1  4 4 }
