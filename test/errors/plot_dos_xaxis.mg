% EXPECT: este plot ya tiene un xaxis
% EXPECT_AT: 7:3
display_size 6 6
world_window 0 6 0 6
plot(x=(0, 3), y=(0, 3), box=(1,1, 5,5)) {
  xaxis(step=1)
  xaxis(label="t")
}
