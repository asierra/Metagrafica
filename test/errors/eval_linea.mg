% Un error de EVALUACIÓN dice dónde empieza la sentencia que falló.
% EXPECT: Error de evaluación en eval_linea.mg:5:1: variable no definida: zz
display_size 4 4
x = 1
polyline { 0 0  x zz }
