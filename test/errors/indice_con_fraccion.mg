% EXPECT_WARN: sale a tamaño completo y sin subir ni bajar
% `\frac`, `\hat` y `\vec` son ítems 2-D que todavía no saben de índices: se dibujan,
% pero a tamaño completo y en la línea base. Mientras sea así hay que decirlo, con
% llaves y sin ellas. (El aviso anterior recomendaba las llaves, que no lo arreglan.)

display_size 6 4
world_window 0 6 0 4

text("$x^{\frac{p}{q}}$") { 0.5 2 }
