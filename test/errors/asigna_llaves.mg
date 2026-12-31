% EXPECT: `A` es un trayecto de un solo punto; para usarlo como punto va entre paréntesis: A = (x, y)
% EXPECT_AT: 5:1
display_size 5 5
A = { 1 1 }
B = A + (1, 0)
