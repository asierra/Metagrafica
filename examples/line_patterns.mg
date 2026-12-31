% Patrones y anchos de línea — lámina de referencia.
%
% Los seis estilos de `dash` a la izquierda y una escala de `line_width` en
% puntos tipográficos a la derecha, generados con un `for` sobre una lista. Abajo,
% los tres extremos (`cap`) y las tres uniones (`join`) sobre un trazo grueso.
% Hermana de primitives.mg y fill_styles.mg.

display_size 14 9
font_size 8
world_window -1 13 -2.5 6.5

% marco
rectangle { -0.95 -2.45  12.95 6.45 }

% Patrones de línea: los alias de dash.
% dash por primitiva: cada línea usa uno distinto; line_width compartido como estado.

text("Line Patterns with dash") { 1 6.0 }
{
    align "center"
    text("Line Widths with /tline_width") { 8.5 6.0 }
    font_size 6
    text("(units of typographic points)") { 8.5 5.7 }
}
line_width 0.2
pattern = [ "solid", "longdashed", "dashed", "dotted", "dashdot", "dashdotdot" ]
for i = 0 to 5 {
  polyline(dash=pattern[i])      { 0 i  5 i }
  text("Pattern " + pattern[i]) { 0 i+0.1 }

  % Anchos de línea 
  polyline(line_width=0.2*i) { 6 i  11 i }
  text("Width " + str(0.2*i, 1)) { 6 i+0.1 }
}

% Extremos y uniones. La línea blanca marca los nodos: "square" sobresale, "butt" no.
extremo = [ "butt", "round", "square" ]
union   = [ "miter", "round", "bevel" ]
for i = 0 to 2 {
  x = 2*i
  polyline(line_width=9, cap=extremo[i]) { x+0.1 -1.5  x+1.2 -1.5 }
  polyline(color="white")                { x+0.1 -1.5  x+1.2 -1.5 }
  text("cap " + extremo[i]) { x -2.2 }
  x = 2*i + 6
  polyline(line_width=9, join=union[i])  { x+0.1 -1.7  x+0.7 -1.0  x+1.3 -1.7 }
  polyline(color="white")                { x+0.1 -1.7  x+0.7 -1.0  x+1.3 -1.7 }
  text("join " + union[i]) { x -2.2 }
}
