% Ejercicio 6: un polígono de n lados inscrito en un círculo
n = 7
r = 3

display_size 8 8
world_window -4 4 -4 4

path p = { }
for i = 0 to n-1 {
    a = rad(90 + 360*i/n)
    path p += { r*cos(a) r*sin(a) }
}
circle(r, color="gray", dash="dashed") { 0 0 }
polygon(&p, fill="lightblue", color="navy", line_width=1.5)
dot(&p, size=2.5)
text("n = " + str(n), align="center", valign="middle") { 0 0 }
