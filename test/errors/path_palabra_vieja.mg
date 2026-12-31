% EXPECT_WARN: `path` ya no hace falta y dejará de aceptarse: escribe p = { … } y p += { … } (sale 3 veces)
display_size 5 5
world_window 0 5 0 5
path p = { 1 1 }
path p += { 4 4 }
path q += { 1 4  4 1 }                    % la forma vieja sí lo creaba
polyline(&p)
polyline(&q)
