% EXPECT: este plot ya tiene una legend
display_size 6 6
world_window 0 6 0 6
plot(x=(0, 3), y=(0, 3), box=(1,1, 5,5)) {
  polyline { 0 0  3 3 }
  legend(at="top-left") { entry("a") { polyline { 0 0  1 0 } } }
  legend(at="top-right") { entry("b") { polyline { 0 0  1 0 } } }
}
