% Mosaico de Penrose — rombos por subdivisión de triángulos de Robinson
%
% Cada rombo es la unión de dos triángulos de Robinson, y cada triángulo se parte
% en dos o tres triángulos menores, semejantes a los originales en la razón
% áurea. La struct recibe los VÉRTICES como parámetros y se llama a sí misma con
% los puntos de corte: no hay `rotate` ni `scale`, y las reflexiones salen solas
% del orden en que se pasan los vértices. Seis niveles desde una rueda de diez
% triángulos dan 1165 rombos, ninguno puesto a mano.
%
% NOTAS --------------------------------------------------------------------
% Método: la descomposición de Robinson del cap. 3 de F. D'Andrea, «A Guide to
% Penrose Tilings», Springer 2023 (doi:10.1007/978-3-031-28428-1), con el
% etiquetado de vértices de J. Preshing, «Penrose Tiling Explained» (2011).
%
% Convención: c = 0 es medio rombo DELGADO (36° en A), c = 1 medio rombo GRUESO
% (108° en A); BC es siempre el lado que comparte con su mitad gemela.
%
% Cada rombo se dibuja UNA vez, desde una de sus dos mitades: las gemelas son
% imágenes especulares una de otra, así que tienen orientación opuesta, y solo
% dibuja la que gira en sentido antihorario. Su cuarto vértice es B + C − A (un
% rombo es un paralelogramo). Verificador: salen exactamente la mitad de rombos
% que de triángulos (1165 de 2330); si el etiquetado de una regla se rompe, las
% gemelas dejan de ser especulares y aparecen huecos y rombos encimados. Dibujar
% las mitades por separado, con dos de sus tres lados, da la misma figura con
% cuatro veces más trazos (549 KB de SVG contra 160).
%
% El borde dentado es honesto: el triángulo de la orilla cuya gemela quedaría
% fuera de la rueda dibuja el rombo completo o no dibuja nada.

display_size 14 14
world_window -1.1 1.1 -1.1 1.1
line_width 0.4

phi = (1 + sqrt(5))/2

struct Robinson(c, ax, ay, bx, by, cx, cy, n) {
    if n == 0 {
        if (bx-ax)*(cy-ay) - (by-ay)*(cx-ax) > 0 {
            dx = bx + cx - ax
            dy = by + cy - ay
            if c == 0 { polygon(fill="#e8a33d", color="black") { ax ay  bx by  dx dy  cx cy } }
            else      { polygon(fill="#3d6fb0", color="black") { ax ay  bx by  dx dy  cx cy } }
        }
    } else {
        if c == 0 {
            % el delgado se parte en un delgado y un grueso
            px = ax + (bx-ax)/phi
            py = ay + (by-ay)/phi
            Robinson(0, cx, cy, px, py, bx, by, n-1)
            Robinson(1, px, py, cx, cy, ax, ay, n-1)
        } else {
            % el grueso, en dos gruesos y un delgado
            qx = bx + (ax-bx)/phi
            qy = by + (ay-by)/phi
            rx = bx + (cx-bx)/phi
            ry = by + (cy-by)/phi
            Robinson(1, rx, ry, cx, cy, ax, ay, n-1)
            Robinson(1, qx, qy, rx, ry, bx, by, n-1)
            Robinson(0, rx, ry, qx, qy, ax, ay, n-1)
        }
    }
}

% La rueda: diez triángulos delgados alrededor del origen, alternando la
% orientación para que cada par vecino sea especular.
for i = 0 to 9 {
    t1 = (2*i - 1)*pi/10
    t2 = (2*i + 1)*pi/10
    if mod(i, 2) == 0 {
        Robinson(0, 0, 0, cos(t2), sin(t2), cos(t1), sin(t1), 6)
    } else {
        Robinson(0, 0, 0, cos(t1), sin(t1), cos(t2), sin(t2), 6)
    }
}
