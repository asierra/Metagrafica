% EXPECT: '+' con espacio es ambiguo
% `+` no es signo en MetaGráfica: separado del valor anterior no puede empezar otro.
display_size 5 5
world_window 0 5 0 5
a = 3
polyline { 1 1  a +1 2 }
