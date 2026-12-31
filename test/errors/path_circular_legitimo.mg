% EXPECT_NO_WARN: Aviso
% Un trayecto se puede redefinir a partir de sí mismo, directo o pasando por otro. Hasta
% el 2026-12-22 el trayecto guardaba la expresión y esto era un círculo.
display_size 8 6
world_window -4 4 -3 3
struct Gira(&p, n) {
    polyline(&p)
    if n > 0 {
        q = flip_y(reverse(&p))
        Gira(&q, n - 1)
    }
}
base = { 0 0  1 2  3 1 }
Gira(&base, 3)
base = reverse(&base)
m = flip_x(&base)
base = flip_y(&m)
polyline(&base)
base = smooth(&base)
bezier(&base)
