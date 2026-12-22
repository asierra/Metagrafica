% EXPECT: align: "centre" no es un valor válido; usa "left", "center" o "right"
% Un valor fuera de la lista caía al default en silencio: el texto salía a la izquierda.
display_size 5 5
world_window 0 5 0 5
text("x", align="centre") { 1 1 }
