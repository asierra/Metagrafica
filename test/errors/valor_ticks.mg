% EXPECT: ticks: "inn" no es un valor válido; usa "out", "in", "both", "none" o "grid"
display_size 5 5
world_window 0 5 0 5
axis(from=0, to=1, ticks="inn") { 1 1  4 1 }
