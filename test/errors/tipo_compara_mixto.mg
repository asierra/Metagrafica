% EXPECT: se compara un texto con un número: el texto es "3"
display_size 5 5
world_window 0 5 0 5
s = "3"
if s == 3 { circle(1) { 2 2 } }
