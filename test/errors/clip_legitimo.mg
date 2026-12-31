% EXPECT_NO_WARN: Aviso
% clip con formas escritas, con nombre y abiertas; anidado, en una struct, dentro de un plot
% lineal y de uno log, con líneas que se salen de la página, y `clip` como variable.
display_size 5 5
world_window 0 5 0 5
struct Rayado(&forma) { clip(&forma) { for y = 0 to 5 { polyline { -900 y  900 y } } } }
Rayado(circle(1) { 2 2 })
clip({ 0 0  4 0  2 4 }) { clip(rectangle { 1 1  3 3 }) { compound(fill="red") { circle(9) { 2 2 } } } }
plot(x=(0,1), y=(0,1), box=(1,1, 4,4)) { clip(rectangle { 0 0  1 1 }) { polyline { -9 -9  9 9 } } }
plot(x=(0,1), y=(1,100), yscale="log", box=(1,1, 4,4)) { clip(rectangle { 0 1  1 100 }) { polyline { -9 1  9 1e9 } } }
clip = 0.5
dot(clip) { clip clip }
