% EXPECT_NO_WARN: Aviso
% Una sentencia de estado acepta su valor en una variable, también si es una cadena.
% Antes la convertía a número: `color c` con c = "red" dibujaba en negro. Si volviera a
% hacerlo, `align a` y `dash d` abortarían aquí por valor inválido; el color, no.
display_size 5 5
world_window 0 5 0 5
c = "steelblue"   d = "dashed"   a = "center"   v = "middle"   h = "crosshatch"
estilos = ["dotted", "dashdot"]
color c   dash d   align a   valign v
polyline { 1 1  4 4 }
dash estilos[1]
polyline { 1 2  4 4 }
text("x") { 2 3 }
{ hatch h 3   rectangle { 1 3  2 4 } }
plot(x=(0,1), y=(0,1), yscale="linear", box=(1,1, 4,4)) { xaxis(ticks="both") }
