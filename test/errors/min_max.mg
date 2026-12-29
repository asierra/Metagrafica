% EXPECT: sqrt: argumento negativo: -1.500000
% `min` y `max` con dos argumentos o más. El error de `sqrt` deja ver el resultado:
% max da -1.5 y min da 0, así que cualquiera de los dos que falle cambia el número.

display_size 2 2
world_window 0 2 0 2
a = sqrt(max(-4, -1.5, -3) + min(2, 0))
dot { a a }
