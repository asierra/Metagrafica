% Un path se evalúa donde se ESCRIBE: el error señala su declaración aunque nadie lo use.
% EXPECT: Error de evaluación en eval_path_declaracion.mg:4:1: variable no definida: hueco
% EXPECT_AT: 4:1
path p = { 0 0  1 hueco }
x = 1
