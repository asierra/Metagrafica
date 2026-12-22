% EXPECT: un eje logarítmico no llega a 0 ni a valores negativos, y aquí hay un 0
% EXPECT_AT: 7:3
display_size 6 6
world_window 0 6 0 6
plot(x=(1, 100), y=(0, 3), xscale="log", box=(1,1, 5,5)) {
  polyline { 1 1  10 2 }
  polyline { 0 1  10 2 }
}
