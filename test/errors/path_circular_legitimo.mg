% EXPECT_NO_WARN: en términos de sí mismo
% El reverso de `path_circular.mg`. Una struct recursiva que transforma el trayecto que
% recibe y se lo pasa a sí misma evalúa `q` DENTRO de `q`, pero en otro ámbito: cada nivel
% llega al `p` de su llamador y la cadena termina. Fija que la guarda compare también el
% ámbito y no solo el nombre.

display_size 8 6
world_window -4 4 -3 3
struct Gira(&p, n) {
    polyline(&p)
    if n > 0 {
        path q = flip_y(reverse(&p))
        Gira(&q, n - 1)
    }
}
path base = { 0 0  1 2  3 1 }
Gira(&base, 3)
polyline(&base)
polyline(&base)
