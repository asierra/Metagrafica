% La parábola y = x*x/4
display_size 8 6
world_window -4 4 0 6
polyline {
    for x = -4 to 4 step 0.5 {
        x x*x/4
    }
}
