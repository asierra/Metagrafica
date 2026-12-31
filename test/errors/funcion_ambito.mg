% EXPECT: variable no definida: q
display_size 4 4
world_window 0 4 0 4
f(x) = q*x
struct S(q) { dot { 1 f(1) } }
S(2)
