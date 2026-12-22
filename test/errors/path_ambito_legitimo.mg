% EXPECT_NO_WARN: Aviso
% El `path` se evalúa al escribirlo y tiene el ámbito de una variable. Cada comprobación
% pide un índice que no existe si la regla se pierde, y entonces no compila.
display_size 4 4   world_window 0 9 0 9
falla = [1]

a = 1
path p = { 0 0  a 1 }
a = 5
if path_width(&p) != 1 { x = falla[9] }         % no lo mueve cambiar `a` después

% Cada nivel de una struct recursiva conserva el suyo al volver del de abajo.
struct R(n) {
    path q = { 0 0  n 1 }
    if n > 1 { R(n-1) }
    if path_width(&q) != n { x = falla[9] }
    polyline(&q)
}
R(3)

% Una struct no pisa el trayecto del documento, ni por `=` ni por `+=`, y su
% parámetro conserva lo que recibió aunque declare otro con el nombre del argumento.
path w = { 0 0  2 2 }
struct A(&c) {
    path w += { 7 7 }
    if path_width(&w) != 7 { x = falla[9] }
    path w = { 0 0  8 8 }
    if path_width(&c) != 2 { x = falla[9] }
    polyline(&c)
}
A(&w)
if path_width(&w) != 2 { x = falla[9] }

% `+=` puede sembrar dentro del lazo, y el trayecto se ve fuera.
for k = 0 to 3 { path s += { k k } }
if path_width(&s) != 3 { x = falla[9] }
polyline(&s)
