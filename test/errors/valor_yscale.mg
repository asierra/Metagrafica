% EXPECT: yscale: "lgo" no es un valor válido; usa "linear" o "log"
% El peor de la familia: el eje salía LINEAL, una figura plausible y equivocada.
display_size 5 5
world_window 0 5 0 5
plot(x=(0,1), y=(1,100), yscale="lgo", box=(1,1, 4,4)) { yaxis() }
