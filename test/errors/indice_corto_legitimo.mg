% EXPECT_NO_WARN: en el índice
% El reverso de `indice_corto_largo`: un índice de un carácter seguido de algo que NO
% lo continúa. `x^2y` es una potencia por otra variable, y el espacio separa `a_n x`.

display_size 8 4
world_window 0 8 0 4

text("$x^2+1$, $x^2y$, $a_n x$, $x_a^2$, $x_a'$") { 0.5 3 }
text("$V_-$, $x^{10}$, $x_{ij}$, $10^{-6}$, $r^2$cm") { 0.5 2 }
