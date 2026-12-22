% EXPECT_WARN: que va sin el signo igual: color "red"
% `color = "red"` crea una variable y no fija el color: la figura salía en negro sin
% decir nada. Aquí nadie lee `color`, y eso es lo que delata el desliz.
display_size 5 5
world_window 0 5 0 5
color = "red"
polyline { 1 1  4 4 }
