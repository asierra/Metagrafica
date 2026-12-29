% EXPECT: la transformación lleva primero un punto o un &trayecto y luego sus valores: rotate(A, 30)
% EXPECT_AT: 6:1
display_size 5 5
A = (2, 0)
% El orden invertido
B = rotate(30, A)
