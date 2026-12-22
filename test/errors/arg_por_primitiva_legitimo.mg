% EXPECT_NO_WARN: Aviso
% Cada primitiva con todos los argumentos propios que admite: la tabla de `primArgs` no
% puede dejar fuera ninguno. Si se añade un argumento a una primitiva, va también aquí.
display_size 5 5
world_window 0 5 0 5
path nodos = { 1 1  2 2  3 1  4 2 }
polyline(closed=true, marker="circle", marker_start="arrow", marker_mid="x", marker_end="arrow",
         marker_size=3, marker_color="red", marker_fill="none", marker_orient="auto",
         marker_start_orient="reverse", marker_end_orient=30,
         marker_start_shift=0.9, marker_end_shift=0.9) { 1 1  2 2  3 1 }
polyline(sample(smooth(&nodos), 60, curve=true), marker_end="arrow")
polygon(closed=true, fill="gray") { 1 1  2 2  3 1 }
bezier(closed=true) { 1 1  2 2  3 2  4 1 }
smooth(closed=true) { 1 1  2 2  3 1 }
sine(half_cycles=2, amplitude=1, phase=0, squared=false, closed=true) { 1 3  4 3 }
rectangle(w=1, h=2, at=(2,2))
circle(r=1, marker="arrow", marker_at=[0, 90], marker_size=3, marker_orient="auto") { 2 2 }
circle(rx=1) { 2 2 }
ellipse(rx=1, ry=0.5, marker="arrow", marker_at=45, marker_color="red") { 2 2 }
ellipse(1, 0.5) { 2 2 }
ellipse(1, ry=0.5) { 2 2 }
arc(1, 0.5, from=0, to=90, marker_start="arrow", marker_end="arrow", marker_fill="blue",
    marker_start_orient="reverse", marker_end_orient="auto") { 2 2 }
arc(r=1, from=0, to=90) { 2 2 }
dot(size=2) { 1 1 }
marker(size=2, shape="arrow", marker_orient=90) { 1 1 }
polybar(width=0.4, dir="vertical") { 1 1  2 2 }
brace(depth=5, tip=0.3) { 1 1  1 4 }
compound(fill="orange", color="black", line_width=0.5) { circle(1) { 2 2 } }
ticks(3, mark=(0, 0.1), at=(1, 1), advance=(1, 0))
