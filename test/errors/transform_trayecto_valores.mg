% EXPECT: sqrt: argumento negativo: -8421.000000
% Los cuatro valores, uno por dígito: rotate da ancho 1; translate, 2; scale, 4; shear, 8.
display_size 5 5
path p = { 1 1  3 2 }
r = path_width(rotate(&p, 90))
t = path_width({ 1 0  translate({ 0 0 }, 3, 0) })
e = path_width(scale(&p, 2, 9))
s = path_width(shear(&p, 6, 0))
x = sqrt(-(r + 10*t + 100*e + 1000*s))
