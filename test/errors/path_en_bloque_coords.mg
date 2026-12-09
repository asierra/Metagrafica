% Un `&trayecto` dentro de un bloque de coordenadas: el bloque solo lleva números o puntos.
% EXPECT: no va después de otro argumento ni dentro de un bloque de coordenadas
% EXPECT_AT: 6:17
display_size 5 5
path p = { 1 1  4 4 }
polyline { 0 0  &p }
