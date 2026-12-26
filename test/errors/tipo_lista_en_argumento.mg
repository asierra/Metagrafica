% EXPECT: `amplitude=`: se esperaba un número y llegó una lista de 4
% Con varios argumentos en la sentencia, el error dice cuál venía mal.
display_size 12 9
world_window 0 12 0 9
amps = ( 1, .8, .6, .4 )
sine(half_cycles=8, amplitude=amps) { 1 3  11 3 }
