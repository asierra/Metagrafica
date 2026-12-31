% EXPECT_NO_WARN: Aviso
display_size 4 4
world_window 0 4 0 4
k = 1
f(x) = k*x^2                          % lee k al llamarla
medio(A, B) = (A+B)/2
P(t) = (1+cos(t), 1+sin(t))
x = 3
if f(1) != 1 { y = sqrt(-1) }
k = 2
if f(1) != 2 { y = sqrt(-1) }
if x != 3 { y = sqrt(-1) }            % el parámetro no toca la variable del mismo nombre
struct S(k) { dot(1) { k f(1) } }     % f usa la k del documento, no la de S
S(3)
polyline { P(0) medio(P(0), P(1)) 1 f(1) }
