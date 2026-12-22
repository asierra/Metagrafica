% EXPECT: las listas no se suman
display_size 5 5
world_window 0 5 0 5
xs = [1, 2] + [3]
circle(xs[2]) { 2 2 }
