% EXPECT: rectangle no lleva valores sin nombre; sobran 2: el tamaño va en `w=` y `h=`
display_size 5 5
world_window 0 5 0 5
rectangle(2, 1) { 1 1  4 4 }
