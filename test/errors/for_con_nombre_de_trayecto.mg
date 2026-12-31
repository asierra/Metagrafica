% EXPECT: `p` ya es un trayecto y no puede ser también una variable
display_size 5 5
world_window 0 5 0 5
p = { 1 1  4 4 }
for p = 1 to 2 { circle(p) { 2 2 } }
