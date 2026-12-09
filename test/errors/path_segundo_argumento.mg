% `dot(2, &p)`: lo natural es escribir el radio primero, pero el trayecto va como PRIMER
% argumento. El mensaje genérico («se esperaba una expresión») no decía que bastaba moverlo.
% EXPECT: un &trayecto va como PRIMER argumento
% EXPECT_AT: 7:8
display_size 5 5
path p = { 1 1  4 4 }
dot(2, &p)
