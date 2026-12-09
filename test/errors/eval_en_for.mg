% Dentro de un bloque y un for, señala la sentencia interior, no el lazo.
% EXPECT: Error de evaluación en eval_en_for.mg:5:3: variable no definida: zz
% EXPECT_AT: 5:3
for i = 1 to 3 {
  circle(r=zz) { i 0 }
}
