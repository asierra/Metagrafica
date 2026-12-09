% Una recursión sin paro no imprime un renglón por nivel.
% EXPECT:   en la struct R, llamada desde eval_recursion_resumida.mg:5:3 (y 30 veces más)
% max_depth queda en su default, 32.
struct R(n) {
  R(n + 1)
}
R(0)
