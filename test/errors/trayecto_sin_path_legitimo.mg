% EXPECT_NO_WARN: Aviso
display_size 5 5
world_window 0 5 0 5
path = 3                       % `path` es ya un nombre como otro
struct S(&c) { p = 1   polyline(&c)   circle(p) { path path } }   % dentro, nombres aparte
p = { 1 1 }
for i = 2 to 4 { p += { i i } }
q = &p
r = rotate(&p, 10)
A = rotate((1, 0), 10)
s = smooth { 1 1  2 3  4 1 }
c = rectangle { 1 1  4 4 }
S(&q)   S(&r)   S(&c)
bezier(&s)
dot { A }
