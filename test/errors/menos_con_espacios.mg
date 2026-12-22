% EXPECT: '-' con espacio es ambiguo
% Entre valores separados por espacio, `a-1` pegado es una resta y `a -1` son dos
% valores. Con espacio a los dos lados no se sabe cuál se quiso. Antes eran dos
% valores en silencio, y aquí la cuenta sale par: dibujaba otra línea sin avisar.
display_size 5 5
world_window 0 5 0 5
a = 3
polyline { a - 1  2 - 1 }
