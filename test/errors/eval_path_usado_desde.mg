% …y la segunda línea dice desde dónde se usó.
% EXPECT:   en el path p, usado desde eval_path_usado_desde.mg:6:1
% (declarado en la 4, usado en la 6)
path p = { 0 0  1 hueco }
x = 1
polyline(&p)
