% `;` es el comentario de Lisp y el fin de sentencia de C. En MG solo corta
% subtrayectos, y el error tiene que decir las dos cosas.
% EXPECT: los comentarios empiezan con '%'
% EXPECT_AT: 5:7
x = 3 ; tres
polyline { 0 0  x x }
