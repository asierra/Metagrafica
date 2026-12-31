% EXPECT: length mide un punto
display_size 5 5
world_window 0 5 0 5
A = (1, 2)
B = (3, 1)
path p = { A B }
x = length(&p)
