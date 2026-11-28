% Una extensión de salida que no es .eps/.svg/.pdf es error fatal. Antes caía en
% silencio a EPS: `out.sgv` salía como un EPS que ningún visor abría.
% OUTPUT: out.sgv
% EXPECT: la salida debe terminar en .eps, .svg o .pdf
polyline { 0 0  1 1 }
