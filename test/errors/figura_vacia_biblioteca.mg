% EXPECT_NO_WARN: VACÍA
% Una biblioteca no fija su lienzo, y compilarla suelta no es un error de nadie.
struct Casa(w) { rectangle(w=w, h=1) { 1 1 } }
path p = { 1 1  4 4 }
