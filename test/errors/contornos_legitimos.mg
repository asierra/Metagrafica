% EXPECT_NO_WARN: Aviso
% circle, ellipse, rectangle y smooth(closed=true) como trayectos. Se mide sola: si algo sale
% mal, usa una variable que no existe y aborta.
display_size 5 5
world_window 0 5 0 5
path c = circle(2) { 1 1 }
for t = 0 to 1 step 0.1 {
  if abs(length(point_at(&c, t, curve=true) - (1, 1)) - 2) > 0.001 { x = circulo_mal }
}
if length(point_at(&c, 0.25, curve=true) - (1, 3)) > 0.001 { x = sentido_mal }
path e = ellipse(rx=2, ry=1) { 0 0 }
if length(point_at(&e, 0.25, curve=true) - (0, 1)) > 0.001 { x = elipse_mal }
path r = rectangle { 0 0  3 1 }
if length(point_at(&r, 0.5) - (3, 1)) + length(point_at(&r, 1)) > 0.0001 { x = rectangulo_mal }
path q = rectangle(w=2, at=(1, 1))
if path_width(&q) != 2 or length(point_at(&q, 0)) > 0.0001 { x = centro_mal }
path n = { 1 1  3 1  3 3  1 3 }
path m = smooth(&n, closed=true)
if length(point_at(&m, 0, curve=true) - point_at(&m, 1, curve=true)) > 0.0001 { x = no_cierra }
path k = smooth(closed=true) { 1 1  3 1  3 3  1 3 }
bezier(&k)
polyline { 0 0  rectangle { 1 1  2 2 }  4 4 }
bezier(rotate(circle(1) { 1 0 }, 90))
circle = 0.5                               % y como nombre de variable sigue valiendo
dot(circle*4) { circle circle }
