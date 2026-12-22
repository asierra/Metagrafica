% EXPECT: se esperaba un número y llegó el texto "true"; true y false van sin comillas
% Valía 0, o sea lo contrario de lo que dice.
display_size 5 5
world_window 0 5 0 5
polyline(closed="true") { 1 1  2 2  3 1 }
