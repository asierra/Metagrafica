% El error nº 1 de quien llega: world_window en las unidades de los DATOS. El motor
% es isométrico, así que esta ventana (1:48) solo ocupa el 1.4 % del ancho de un
% lienzo 3:2. Compila, pero tiene que avisar.
% EXPECT_WARN: solo puede ocupar el 1.4% del ancho del lienzo
display_size 12 8
world_window 0.4 2.5 0 100
polyline { 0.4 0  1 60  2.5 100 }
