% Marcas de geometría — ángulo recto, ángulos, lados iguales y paralelas
%
% Cuatro figuras de libro de texto con las marcas de `lib/geometria.mg`, que se piden
% con los puntos: `AnguloRecto(A, C, B)` es el de vértice C. Los puntos se calculan
% —el pie de la altura, los de tangencia— y cada rótulo dice con `side` de qué lado
% del suyo va.
%
% NOTAS --------------------------------------------------------------------
% COBERTURA: es el único usuario de `lib/geometria.mg`. `Angulo` va llamado en los dos
% sentidos (los ángulos de la base del isósceles) y con `mayor=true` (su vértice): si se
% rompe la elección del menor, un arco sale por fuera del triángulo.
%
% Verificador: los cuadritos de 1 y 4 no se imponen, caen sobre ángulos que son rectos
% por construcción (Tales; radio y tangente). Si un punto se mueve, dejan de cerrar.

display_size 16 10
world_window 0 16 0 10
font_size 10
line_width 0.9
include "../lib/geometria.mg"

{ translate 0.7 6                              % 1. altura sobre la hipotenusa
    A = (0, 0)   B = (6, 0)   C = 6*cos(rad(35))*rotate((1, 0), 35)
    H = (C[0], 0)
    polyline(closed=true) { A B C }
    polyline(dash="dashed", line_width=0.6) { C H }
    AnguloRecto(A, C, B)   AnguloRecto(B, H, C)
    Angulo(B, A, C, r=0.8)
    text("$\theta$", side="right") { 0.8*rotate((1, 0), 17) }
    text("$A$", side="left") { A }   text("$B$", side="right") { B }
    text("$C$", side="top") { C }    text("$H$", side="bottom") { H }
}
{ translate 9.3 6                              % 2. isósceles
    A = (0, 0)   B = (4.4, 0)   C = (2.2, 3)   M = (A+B)/2
    polyline(closed=true) { A B C }
    polyline(line_width=0.6) { C M }
    Iguales(A, C)   Iguales(B, C)   Iguales(A, M, n=2)   Iguales(M, B, n=2)
    Angulo(B, A, C, n=2)   Angulo(A, B, C, n=2)   AnguloRecto(B, M, C)
    Angulo(A, C, B, r=0.35, mayor=true)
}
{ translate 0.7 0.9                            % 3. paralelas y una secante
    A = (0, 0.6)   B = (6, 0.6)   C = (0, 2.6)   D = (6, 2.6)
    P = (2, 0.6)   Q = (4, 2.6)   u = (Q-P)/length(Q-P)
    polyline { A B ; C D }
    polyline { P-1.1*u  Q+1.1*u }
    Paralelas(P, B, n=2)   Paralelas(Q, D, n=2)
    Angulo(B, P, Q)   Angulo(C, Q, P)
    text("$\alpha$", side="right") { P+0.5*rotate((1, 0), 22) }
    text("$\alpha$", side="left") { Q-0.5*rotate((1, 0), 22) }
}
{ translate 11.2 2                             % 4. tangentes a un círculo desde un punto
    O = (0, 0)   P = (3.8, 0)   r = 1.5
    g = deg(acos(r/P[0]))
    T = r*rotate((1, 0), g)   U = r*rotate((1, 0), -g)
    circle(r) { O }
    polyline { O T P U O }
    polyline(dash="dashed", line_width=0.5) { O P }
    AnguloRecto(O, T, P)   AnguloRecto(P, U, O)
    Iguales(T, P)   Iguales(U, P)
    dot(2.5) { O P T U }
    text("$O$", side="left") { O }   text("$P$", side="right") { P }
    text("$T$", side="top") { T }    text("$U$", side="bottom") { U }
}
