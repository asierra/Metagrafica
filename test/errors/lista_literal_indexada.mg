% `[10,20,30][1]` no existe: solo se indexa un nombre. Antes caía con «se esperaba un
% comando… pero se encontró '['», sin nombrar las listas.
% EXPECT: una lista literal no se puede indexar
% EXPECT_AT: 6:15
display_size 5 5
y = [10,20,30][1]
