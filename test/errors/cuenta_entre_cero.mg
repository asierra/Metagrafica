% EXPECT: división entre cero
% Dejaba `-nan` en la salida, con código 0.
display_size 5 5
world_window 0 5 0 5
circle(1/0) { 2 2 }
