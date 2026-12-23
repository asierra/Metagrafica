% EXPECT_WARN: \text no existe, se descarta; las palabras van fuera de $…$
% `\text{}` es lo primero que prueba quien viene de LaTeX. El aviso era «Warning: symbol
% name unknown text»: en otro idioma y sin salida. Un modelo de lenguaje lo recibió tres
% veces seguidas sin poder corregirlo (2026-12-23).
display_size 6 4
world_window 0 6 0 4
text("$L_{\text{tot}}$") { 1 2 }
