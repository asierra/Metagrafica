% Lo que plot evalúa por un `rule` señala al rule, no al plot.
% EXPECT: Error de evaluación en eval_en_rule.mg:5:3: variable no definida: zz
plot(x=(0,1), y=(0,1), box=(0,0, 1,1)) {
  polyline { 0 0  1 1 }
  rule(x=zz)
}
