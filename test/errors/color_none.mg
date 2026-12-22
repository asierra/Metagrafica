% EXPECT: color "none" no existe: para un relleno sin contorno da `fill=` sin `color=`
display_size 5 5
world_window 0 5 0 5
circle(1, fill="red", color="none") { 2 2 }
