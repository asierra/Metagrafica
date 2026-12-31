% EXPECT: los puntos no se comparan
display_size 5 5
world_window 0 5 0 5
A = (1, 2)
B = (3, 1)
if A == B { dot(2) { A } }
