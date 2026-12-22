% EXPECT_NO_WARN: Aviso
display_size 5 5
world_window 0 5 0 5
font "Times-Roman"
font "Sanserif Bold Italic"
font "helvetica"
text("a", font="italic bold") { 1 1 }
axis(from=0, to=4, step=1, label="x", label_font="courier", tick_label_font="italic") { 0 0  4 0 }
polyline(marker="circle", marker_size=3, marker_orient=30) { 1 1  4 4 }
polyline(marker="circle", marker_end="arrow", marker_start_shift=0.5) { 1 1  4 4 }
polyline(marker_mid="arrow", marker_color="red") { 1 1  2 3  4 4 }
arc(1, from=0, to=90, marker="arrow", marker_start_orient="reverse") { 2 2 }
arc(1, from=0, to=90, marker="arrow", marker_at=[45], marker_size=3) { 2 2 }
