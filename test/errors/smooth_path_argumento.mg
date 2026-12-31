% EXPECT: closed=, el único argumento de smooth
display_size 5 5
world_window 0 5 0 5
path n = { 1 1  2 2  3 1 }
path c = smooth(&n, color="red")
bezier(&c)
