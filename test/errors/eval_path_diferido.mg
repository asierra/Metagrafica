% Un path se evalúa al usarse: el error señala su DECLARACIÓN.
% EXPECT: Error de evaluación en eval_path_diferido.mg:4:1: variable no definida: hueco
% EXPECT_AT: 4:1
path p = { 0 0  1 hueco }
x = 1
polyline(&p)
