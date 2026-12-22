% EXPECT_NO_WARN: BLANCO
% `a-1` pegado es UN valor donde el espacio separa. La figura se comprueba sola: si
% cualquiera de estas restas volviera a partirse en dos, la cuenta de abajo no daría
% el valor esperado y la raíz de un negativo tumbaría la compilación.
display_size 5 5
world_window 0 5 0 5
a = 3
b = 4
path resta = { a-1 b-1  a+1 b-1 }            % ancho 2: (2,3) y (4,3)
path signo = { a -1  b -1 }                  % ancho 1: (3,-1) y (4,-1)
path mezcla = { a-b -1  a*2-b/2+1 b }        % ancho 6: (-1,-1) y (5,4)
path llamadas = { sqrt(b)-1 0  (a)-(b) 0  len([1,2])+a 0 }   % ancho 6: 1, -1, 5
r1 = sqrt(-abs(path_width(&resta) - 2))
r2 = sqrt(-abs(path_width(&signo) - 1))
r3 = sqrt(-abs(path_width(&mezcla) - 6))
r4 = sqrt(-abs(path_width(&llamadas) - 6))
polyline { a-1 b-1  1e-1 .5-.25 }
text("x") { a-1 b-1 }
{ translate a-2 -1   scale a-2 -1   circle(b-3) { a-1 -b+1 } }
line_width a-2
smooth { 0 0  a-2 1
         -a+4 b-1 }                          % un renglón que empieza por signo
