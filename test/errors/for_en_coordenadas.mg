% EXPECT: un `for` no va dentro de las coordenadas
% EXPECT_AT: 6:3
display_size 6 6
world_window 0 4 0 4
polyline {
  for x = 0 to 4 { x x*x/4 }
}
