% EXPECT_NO_WARN: crea una variable que nadie usa
% Una variable puede llamarse como una sentencia. Basta con que alguien la lea: como
% argumento, indexada, dentro de una struct escrita ANTES de la asignación, o desde la
% propia sentencia. Un parámetro o un argumento con ese nombre no son asignaciones.
display_size 5 5
world_window 0 5 0 5
struct Marca(fill = "red") { circle(1, fill=fill) { 0 0 }
                             polyline(line_width=line_width) { 0 0  1 1 } }
color = "blue"
polyline(color=color) { 1 1  4 4 }
dash = ["dashed", "dotted"]
polyline(dash=dash[1]) { 1 2  4 4 }
line_width = 2
Marca(at=(2,2), fill="orange")
font_size = 8
font_size font_size
text("x") { 1 4 }
