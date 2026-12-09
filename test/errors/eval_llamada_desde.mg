% La segunda línea del mensaje: desde dónde se llamó, aquí por `place`.
% EXPECT:   en la struct Marca, llamada desde eval_llamada_desde.mg:5:1
include "inc/eval_struct.mg"
x = 1
place(Marca) { 0 0  1 1  2 2 }
