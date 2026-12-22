% EXPECT_NO_WARN: Aviso
% Lo que SÍ mezcla tipos y debe seguir valiendo, más la comparación de textos: cuando
% todos valían 0, `"red" == "blue"` era verdadero. Si vuelve a serlo, la rama
% equivocada pide un índice que no existe y esto deja de compilar.
display_size 5 5
world_window 0 5 0 5
xs = [1, 2, 3]
c = "red"
if c == "blue" { circle(xs[9]) { 2 2 } }
if c != "red" { circle(xs[9]) { 2 2 } }
if not (c == "red" and c != "blue") { circle(xs[9]) { 2 2 } }
text("n = " + 3) { 1 1 }
text(5) { 1 2 }
polyline(closed=true, color=gray(0.5)) { 1 1  2 2  3 1 }
circle(xs[1.7]) { 2 2 }
circle((-8)^2/64) { 2 2 }
