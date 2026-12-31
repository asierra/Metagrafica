% EXPECT_NO_WARN: Aviso
display_size 5 5
align "right"   side = 2
text("$\frac{a}{b}$/ndos", side="bottom", side_gap=0) { 2 2 }
text("a", side="top-left", side_gap=side, color="red") { 2 2  3 3 }
text("b") { 4 4 }
