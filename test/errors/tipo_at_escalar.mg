% EXPECT: at= tiene que ser un punto (x, y)
% El at se ignoraba y la struct caía en el origen.
display_size 5 5
world_window 0 5 0 5
struct C() { circle(1) { 0 0 } }
C(at=3)
