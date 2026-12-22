% EXPECT: bezier no usa `marker_end=`: las curvas no llevan marcadores
% Salía la curva sin flecha y sin aviso. La salida que ofrece el mensaje se comprueba en
% `arg_por_primitiva_legitimo.mg`.
display_size 5 5
world_window 0 5 0 5
bezier(marker_end="arrow") { 1 1  2 2  3 2  4 1 }
