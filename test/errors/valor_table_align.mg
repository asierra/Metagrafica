% EXPECT: table: align: "middle" no es un valor válido
display_size 5 5
world_window 0 5 0 5
table(at=(1,4), col_widths=(20,20), align="middle") { row("a", 1) }
