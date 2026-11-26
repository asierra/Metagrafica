% Un error dentro de un `include` nombra el INCLUIDO y cuenta desde su línea 1.
% Antes decía «en 6:9»: sin archivo, y con el contador de flex siguiendo al principal.
% EXPECT: inc/linea2.mg:2:9:
polyline { 0 0  1 1 }
include "inc/linea2.mg"
