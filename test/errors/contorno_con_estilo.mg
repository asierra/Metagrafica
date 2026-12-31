% EXPECT: `fill=` no va en un trayecto
display_size 5 5
world_window 0 5 0 5
path c = circle(1, fill="red") { 1 1 }
bezier(&c)
