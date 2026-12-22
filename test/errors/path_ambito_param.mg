% EXPECT: variable no definida: w
% EXPECT_AT: 5:1
% Un path del documento no ve los parámetros de la struct que lo usa: se evalúa aquí.
display_size 4 4   world_window 0 9 0 9
path p = { 0 0  w 1 }
struct S(w) { polyline(&p) }
S(3)
