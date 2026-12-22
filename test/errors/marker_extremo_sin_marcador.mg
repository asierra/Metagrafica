% EXPECT: `marker_start_orient=` solo ajusta el marcador de ese extremo; falta `marker_start=`
display_size 5 5
world_window 0 5 0 5
polyline(marker_end="arrow", marker_start_orient="reverse") { 1 1  4 4 }
