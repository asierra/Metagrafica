% EXPECT_NO_WARN: Aviso
% Ventana sin lienzo: el lienzo toma su proporción, y los pt de un `plot` tienen con qué medirse.
world_window 0 20 0 5
plot(x=(0,1), y=(0,1), box=(3,1.5,19,4.5)) {
  xaxis(step=0.5, label="x")
  polyline { 0 0  1 1 }
}
