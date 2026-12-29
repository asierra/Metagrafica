% EXPECT: sqrt: argumento negativo: -9421.000000
% Un punto transformado, cada valor en un dígito, y las formas que deben valer.
display_size 5 5
A = (3, 0)
r = rotate(A, 90)
t = translate(A, 1, 0)
e = scale(A, 3, 1)
s = shear(rotate((1, 0), 90), 1, 0)
polyline { A rotate(A, 45) rotate(point_at({ 0 0  2 0 }, 0.5), 30) xyz(1, 0, 0) }
z = sqrt(-(s[0] + 10*t[0]/2 + 100*(r[1]+1) + 1000*e[0]))
