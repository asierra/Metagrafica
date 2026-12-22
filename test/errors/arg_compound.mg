% EXPECT: compound: `colour=` no existe
% compound no validaba ninguno de sus argumentos.
display_size 5 5
world_window 0 5 0 5
compound(colour="red") { circle(1) { 2 2 } }
