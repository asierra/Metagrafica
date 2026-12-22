% EXPECT: el path 'n' está definido en términos de sí mismo
% EXPECT_AT: 7:1
% `path` es DIFERIDO: guarda la expresión, no los puntos, así que al dibujar `&n` se
% resuelve a esta misma línea. Hasta el 2026-12-22 agotaba la pila (exit 139, sin
% mensaje) con cualquier operación del álgebra.
path n = { 0 0  1 2  3 1  4 3 }
path n = smooth(&n)
bezier(&n)
