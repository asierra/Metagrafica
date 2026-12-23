% EXPECT_NO_WARN: el PDF no puede dibujar
% En roman, incrustada, Ł ł ı salen; y el signo menos tiene aproximación en las demás.
display_size 4 2
world_window 0 4 0 2
text("Łuk ał ı −5") { 1 1 }
text("−5", font="sanserif") { 1 0.5 }
