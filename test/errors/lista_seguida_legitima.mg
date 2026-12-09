% Dos puntos-lista SEPARADOS por un espacio son dos términos, no un índice: la pista de
% `lista_literal_indexada` solo salta con el `[` PEGADO.
% EXPECT_NO_WARN: lista
display_size 5 5
world_window 0 5 0 5
polyline { [1,1] [4,4] }
