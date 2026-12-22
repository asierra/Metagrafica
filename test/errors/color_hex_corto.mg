% EXPECT_WARN: la forma es #rrggbb
% `#f00` vale en CSS; aquí se leía como 0x000f00 y salía casi negro sin avisar.
display_size 5 5
world_window 0 5 0 5
polyline(color="#f00") { 1 1  4 4 }
