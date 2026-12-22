% Ejercicio 3: un reloj que marca la hora escrita aquí arriba
hora   = 10
minuto = 9

display_size 8 8
world_window -1.2 1.2 -1.2 1.2

circle(1, line_width=2) { 0 0 }

% Los ángulos crecen en sentido contrario al reloj y el 0 apunta a la derecha:
% las 12 están en 90 grados y cada hora resta 30.
align "center"
valign "middle"
for h = 1 to 12 {
    a = rad(90 - 30*h)
    polyline { 0.92*cos(a) 0.92*sin(a)  cos(a) sin(a) }
    text(str(h), font_size=14) { 0.8*cos(a) 0.8*sin(a) }
}

am = rad(90 - 6*minuto)
ah = rad(90 - 30*(hora + minuto/60))      % la horaria avanza con los minutos
polyline(line_width=4) { 0 0  0.5*cos(ah) 0.5*sin(ah) }
polyline(line_width=2) { 0 0  0.72*cos(am) 0.72*sin(am) }
dot(4) { 0 0 }
