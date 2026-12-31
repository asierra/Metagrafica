% EXPECT: el literal de path recibió un número impar de coordenadas
% EXPECT_AT: 4:14
display_size 5 5
p = { 0 0  1 }
polyline(&p)
