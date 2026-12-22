% EXPECT_WARN: polygon une con rectas los puntos de control
% `sine` y `smooth` devuelven puntos de CONTROL de Bézier; `polygon` los toma como
% vértices y sale una cometa en vez del lóbulo. Aquí la curva llega dando toda la
% vuelta por el álgebra (acumulada, reflejada y por parámetro de struct): el aviso
% depende de la procedencia y tiene que sobrevivir a todas.
display_size 8 6
world_window 0 4 -2 2
struct Relleno(&p) { polygon(&p, fill="gray") }
path onda = { 0 0 }
path onda += sine(half_cycles=2, amplitude=1) { 0 0  4 0 }
path espejo = concat(flip_y(&onda), { 0 0 })
Relleno(&espejo)
