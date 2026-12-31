% EXPECT_NO_WARN: Aviso
% Dentro de un plot, sample, point_at y angle_at reparten por la longitud en la página.
% La prueba se mide sola: si algo sale mal, usa una variable que no existe y aborta.
display_size 9 7
path ele = { 0 0  6 0  6 1000 }
plot(x=(0,6), y=(0,1000), box=(1,1, 7,5)) {
    % 6 cm a la derecha y 4 hacia arriba: la mitad cae a 5 cm, sobre el tramo horizontal.
    p = point_at(&ele, 0.5)
    if abs(p[0]-5) + abs(p[1]) > 0.0001 { x = point_at_midio_en_datos }
    path m = sample(&ele, 11)
    q = point_at(&m, 0.5)
    if abs(q[0]-5) + abs(q[1]) > 0.0001 { x = sample_midio_en_datos }
    % El ángulo sigue en datos: el plot ya se lo aplica a rotate y a marker_orient.
    path r = { 0 0  6 1000 }
    if abs(angle_at(&r, 0.5) - atan2(1000, 6)*180/pi) > 0.0001 { x = angulo_de_la_pagina }
    if abs(angle_at(&ele, 0.55)) > 0.0001 { x = angle_at_midio_en_datos }
    polyline(&m)
}
% En logaritmo nadie convierte el ángulo, y tiene que ser el de la página.
plot(x=(0,6), y=(1,1000), yscale="log", box=(1,1, 7,5)) {
    path r = { 0 1  6 1000 }
    if abs(angle_at(&r, 0.5) - atan2(4, 6)*180/pi) > 0.0001 { x = angulo_log_en_datos }
    p = point_at(&r, 1/3)
    if abs(p[1]-10) > 0.0001 { x = point_at_log_en_datos }
    marker(size=5, shape="arrow", marker_orient=angle_at(&r, 0.5)) { point_at(&r, 0.5) }
}
