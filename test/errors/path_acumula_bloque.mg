% EXPECT_NO_WARN: Aviso
% `path +=`: un bloque de puntos se añade tal cual y una curva se suelda. Se mide el
% ancho; si la regla cambia, `falla` pide un índice que no existe y no compila.
display_size 5 5
world_window 0 20 0 10
falla = [1]

p = { 1 1 }
p += { 3 4  5 6 }                         % absoluto: x de 1 a 5
if path_width(&p) != 4 { x = falla[9] }

tramo = { 3 4  5 6 }
q = { 1 1 }
q += &tramo                               % soldado: x de 1 a 3
if path_width(&q) != 2 { x = falla[9] }

r = concat({ 1 1  2 2 }, { 3 4  5 6 })        % concat suelda también los bloques
if path_width(&r) != 3 { x = falla[9] }
polyline(&p)
polyline(&q)
polyline(&r)
