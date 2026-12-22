% EXPECT: label= tiene que ser un texto, entre comillas
display_size 5 5
world_window 0 5 0 5
plot(x=(0,1), y=(0,1), box=(1,1,4,4)) { xaxis(label=5) }
