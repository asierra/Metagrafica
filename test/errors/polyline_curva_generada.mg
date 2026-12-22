% EXPECT_WARN: polyline une con rectas los puntos de control
% El mismo tropiezo que `polygon_curva_generada.mg`, trazando en vez de rellenar: sale
% una quebrada por los puntos de control y no la curva. La forma buena es `bezier(&p)`.
display_size 8 6
world_window 0 4 -2 2
path curva = smooth { 0 0  1 1  2 -1  4 0 }
polyline(&curva)
