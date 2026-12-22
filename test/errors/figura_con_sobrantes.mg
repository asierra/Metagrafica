% EXPECT_NO_WARN: Aviso
% Con algo dibujado, lo definido sin usar no se menciona.
display_size 5 5
world_window 0 5 0 5
struct Casa(w) { rectangle(w=w, h=1) { 1 1 } }
path p = { 1 1  4 4 }
dot { 2 2 }
