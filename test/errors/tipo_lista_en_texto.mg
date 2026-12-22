% EXPECT: una lista no se convierte en texto
display_size 5 5
world_window 0 5 0 5
xs = [1, 2]
text("xs = " + xs) { 2 2 }
