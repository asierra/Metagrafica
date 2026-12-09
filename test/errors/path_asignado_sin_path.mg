% `q = &p`: la asignación simple guarda números o listas; un trayecto se nombra con `path`.
% EXPECT: un trayecto se nombra con 'path': path q = …
% EXPECT_AT: 6:5
display_size 5 5
path p = { 1 1  4 4 }
q = &p
