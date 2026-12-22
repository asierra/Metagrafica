% EXPECT_NO_WARN: une con rectas
% El reverso de `polygon_curva_generada.mg` y `polyline_curva_generada.mg`: vértices de verdad. El de cuatro puntos es
% el caso que descarta la heurística de contar 3k+1; `sample` devuelve puntos SOBRE la
% curva, así que rellenarlos con polygon es correcto; y `bezier` es la forma buena.
display_size 8 6
world_window 0 4 -2 2
path cuatro = { 0 0  1 1  2 1  3 0 }
polygon(&cuatro)
polygon(reverse(&cuatro), fill="gray")
path curva = smooth(&cuatro)
polygon(sample(&curva, 30, curve=true), fill="red")
bezier(&curva, fill="blue")
path acum = { 0 0 }
for k = 1 to 4 { path acum += { (k) (sin(k)) } }
polygon(&acum)
polyline(&acum)
polyline(sample(&curva, 30, curve=true))
