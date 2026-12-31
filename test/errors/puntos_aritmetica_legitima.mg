% EXPECT_NO_WARN: Aviso
% La aritmética de puntos. Se mide sola: si algo sale mal, usa una variable que no existe y aborta.
display_size 5 5
world_window 0 5 0 5
A = (1, 2)
B = (3, 1)
P = (A+B)/2
if abs(P[0]-2) + abs(P[1]-1.5) > 0.0001 { x = mitad_mal }
P = A + 0.5*(B-A)*2 - (0, 1)
if abs(P[0]-3) + abs(P[1]) > 0.0001 { x = cuenta_mal }
P = -A
if abs(P[0]+1) + abs(P[1]+2) > 0.0001 { x = signo_mal }
if abs(length((3, 4)) - 5) > 0.0001 { x = length_mal }
P = rotate((2, 0), 90) + xyz(1, 1, 0) + point_at({ A B }, 0)
if length(P - (2, 5)) > 0.0001 { x = devueltos_mal }
xs = [1, 2]
if len(xs) != 2 { x = len_mal }
dot(1) { A  (A+B)/2  A+B/2  1 2  xs }      % en un bloque, el espacio separa
path p = { A -A  2*B }
q = point_at(&p, 0)
if length(q - A) > 0.0001 { x = bloque_mal }
polyline(&p)
