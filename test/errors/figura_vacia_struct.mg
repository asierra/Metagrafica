% EXPECT_WARN: figura_vacia_struct.mg:4:1: la struct `Casa` nunca se usa; se dibuja con Casa(…)
display_size 5 5
world_window 0 5 0 5
struct Casa(w) { rectangle(w=w, h=1) { 1 1 } }
