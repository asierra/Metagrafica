% EXPECT: se esperaba un número y llegó el texto "3"; los números van sin comillas
% Un texto valía 0 donde iba un número: el círculo salía de radio 0.
display_size 5 5
world_window 0 5 0 5
circle("3") { 2 2 }
