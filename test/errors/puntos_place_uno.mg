% EXPECT: place con un solo punto no sabe hacia dónde orientar
display_size 5 5
world_window 0 5 0 5
struct C() { circle(1) { 0 0 } }
place(C) { 2 2 }
