% Ejercicio 7: dos árboles, uno por ángulo
display_size 14 8
world_window -7 7 0 8

% Un tronco de altura 1 y, en su punta, dos copias menores de sí mismo.
struct Rama(nivel, ang) {
    polyline { 0 0  0 1 }
    if nivel > 0 {
        { translate 0 1  rotate ang   scale 0.7  Rama(nivel-1, ang) }
        { translate 0 1  rotate -ang  scale 0.7  Rama(nivel-1, ang) }
    }
}
Rama(8, 20, at=(-3.5, 0.5), scale=1.7)
Rama(8, 45, at=(3.5, 0.5), scale=1.7)
