% El ejemplo con que docs/referencia.md (§2 y §15) cuenta el tropiezo de la
% proporción: el eje x entero acaba midiendo 1.3 cm de los 12. Ocupa el 11 %, y
% es lo que decidió el umbral del 20 %: con el 10 % original no avisaba.
% EXPECT_WARN: solo puede ocupar el 11.1% del ancho del lienzo
display_size 12 8
world_window 0 1 0 6
polyline { 0 0  0.5 3  1 6 }
