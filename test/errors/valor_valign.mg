% EXPECT: valign: "center" no es un valor válido; usa "baseline", "top", "middle" o "bottom"
% El centro vertical se llama "middle"; "center" es el de align y se aceptaba sin efecto.
display_size 5 5
world_window 0 5 0 5
valign "center"
text("x") { 1 1 }
