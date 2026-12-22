% EXPECT: un `if` no va dentro de las coordenadas
% EXPECT_AT: 6:7
display_size 6 6
world_window 0 4 0 4
polyline {
  0 0 if 1 > 0 { 1 1 }
}
