% EXPECT: `c` es una curva y trae puntos de control
% EXPECT_AT: 6:1
display_size 5 5
world_window 0 5 0 5
path c = smooth { 0 0  1 1  2 0 }
polygon { &c  1 0 }
