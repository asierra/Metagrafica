% EXPECT: rotate de un trayecto lleva primero el trayecto y luego sus valores: rotate(&p, 30)
% EXPECT_AT: 5:5
display_size 5 5
p = { 1 1  4 4 }
q = rotate(30, &p)
