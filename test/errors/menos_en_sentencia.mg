% EXPECT: '-' con espacio es ambiguo
% La regla vale también en las sentencias sin paréntesis, no solo en los bloques `{ }`.
display_size 5 5
world_window 0 5 0 5
x = 3
{ translate x - 1 0
  circle(1) { 1 1 } }
