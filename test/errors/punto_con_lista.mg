% EXPECT: un punto no se opera con una lista
display_size 5 5
world_window 0 5 0 5
A = (1, 2)
B = (3, 1)
dot(2) { (A + [1, 2]) }
