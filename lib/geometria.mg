% =====================================================================
%  geometria.mg — Marcas de geometría: ángulo recto, ángulo, segmentos
%  iguales y rectas paralelas.
%
%  Se piden con los puntos, en el orden en que se nombran: AnguloRecto(A, V, B)
%  es el de vértice V, entre VA y VB. Los tamaños van en unidades de la figura
%  y están pensados para centímetros; con otra `world_window`, da `tam=` o `r=`.
%
%  Ejemplo:  AnguloRecto(A, C, B)
%            Angulo(B, A, C, r=0.8)      Angulo(B, A, C, n=2)
%            Iguales(A, C)               Paralelas(P, Q, n=2)
% =====================================================================

% Cuadrito en V, entre VA y VB.
struct AnguloRecto(A, V, B, tam=0.25) {
    a = tam*(A-V)/length(A-V)
    b = tam*(B-V)/length(B-V)
    polyline(line_width=0.5) { V+a  V+a+b  V+b }
}

% `n` arcos en V, entre VA y VB: el ángulo menor, o el que lo completa con mayor=true.
struct Angulo(A, V, B, r=0.5, n=1, mayor=false) {
    a = A-V
    b = B-V
    de = deg(atan2(a[1], a[0]))
    abre = deg(atan2(b[1], b[0])) - de
    if abre < 0 { abre = abre+360 }
    if (abre > 180) != mayor { de = de+abre   abre = 360-abre }
    for k = 0 to n-1 { arc(r*(1+0.16*k), from=de, to=de+abre, line_width=0.5) { V } }
}

% `n` rayitas a la mitad de AB: los segmentos con las mismas miden lo mismo.
struct Iguales(A, B, n=1, tam=0.2) {
    u = tam*(B-A)/length(B-A)
    v = rotate(u, 90)/2
    for k = 0 to n-1 {
        M = (A+B)/2 + 0.4*(k-(n-1)/2)*u
        polyline(line_width=0.5) { M-v  M+v }
    }
}

% `n` puntas a la mitad de AB: las rectas con las mismas son paralelas.
struct Paralelas(A, B, n=1, tam=0.16) {
    u = tam*(B-A)/length(B-A)
    for k = 0 to n-1 {
        M = (A+B)/2 + 0.6*(k-(n-1)/2)*u
        polyline(line_width=0.5) { M+rotate(u, 150)  M  M+rotate(u, -150) }
    }
}
