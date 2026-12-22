% EXPECT_NO_WARN: Aviso
% Un punto (x, y) vale en todo bloque de coordenadas salvo `bezier`. Si alguno deja de
% leer con `puntosDe`, vuelve a rechazarlo.
display_size 5 5
world_window 0 5 0 5
struct C() { circle(0.2) { 0 0 } }
path a = { (1,1) (2,3)  3 1 }
path a += { (4, 2) }
path c = { point_at(&a, 0.25)  point_at(&a, 0.75) }
path d = { xyz(0,0,0)  xyz(1,0,0)  xyz(1,1,0) }
path e = smooth { (1,1) (2,2) (3,1) }
polyline(&a)
polyline(&c)
polyline(&d)
bezier(&e)
bezier(sine(half_cycles=2) { (1,1) (4,1) })
place(C, count=3) { (1,1) (4,4) }
place(C) { (1,1) (2,2) (3,1) }
place(C, r=1, at=90) { (2,2) }
fit(C) { (1,1) (4,4) }
grid(xstep=1, ystep=1) { (1,1) (4,4) }
axis(from=0, to=3) { (1,1) (4,1) }
text("a") { (1,1) }
