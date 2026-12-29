% EXPECT_NO_WARN: Aviso
% Sin `world_window` se dibuja en centímetros. Con la ventana de 0 a 1 que había antes, esta
% figura salía en blanco, y el aviso rompería la prueba.
display_size 16 10
plot(x=(0,1), y=(0,6), box=(2, 1.5, 15, 9.5)) {
    xaxis(step=0.1)
    yaxis(step=1)
    polyline { 0.1 0  0.5 4.4  1 5.45 }
}
