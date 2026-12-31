% EXPECT: clip no va dentro de compound
display_size 5 5
world_window 0 5 0 5
compound(fill="red") { clip(circle(1) { 1 1 }) { circle(2) { 1 1 } } }
