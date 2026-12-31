% Potencial efectivo del hidrógeno, con lupa
%
% Cuatro curvas que se van a infinito cerca del origen: se calculan completas y `clip`
% las corta en el marco. La lupa dibuja el mismo `plot` cuatro veces más grande y lo
% recorta con un círculo, así que amplía las curvas sin engrosar las líneas. Las dos
% tangentes que la unen con su sitio salen de sumar puntos y girarlos.
%
% NOTAS --------------------------------------------------------------------
% V(r) = l(l+1)/(2 r^2) - 1/r, en unidades atómicas: el mínimo cae en r = l(l+1).
%
% COBERTURA: es la única figura con `clip`, y usa sus dos formas: un trayecto escrito ahí
% mismo dentro de un `plot`, y uno con nombre fuera de él. También la única que guarda un
% `circle` en un `path`. Si sale del corpus, la invariante de recortes de la Capa 3 se
% queda sin nada que mirar.
%
% Verificador: la lupa repite el `plot` con la caja ampliada alrededor de `c`. Si la cuenta
% se rompe, las curvas de la lupa dejan de coincidir con las del círculo chico.
display_size 17 8
world_window 0 17 0 8
font_size 10
line_width 0.8

colores = ["black", "steelblue", "firebrick", "seagreen"]

% La gráfica, en la caja que va de A a B: la misma para la figura y para la lupa.
struct Curvas(A, B) {
    plot(x=(0, 16), y=(-0.6, 0.4), box=(A[0], A[1], B[0], B[1])) {
        polyline(dash="dashed", line_width=0.4) { 0 0  16 0 }
        for l = 0 to 3 {
            path v = { }
            for i = 1 to 160 {
                r = i/10
                path v += { r l*(l+1)/(2*r^2)-1/r }
            }
            polyline(&v, color=colores[l])
        }
    }
}

A = (1.6, 1.2)
B = (11.2, 7.4)

clip(rectangle { A B }) { Curvas(A, B) }
plot(x=(0, 16), y=(-0.6, 0.4), box=(A[0], A[1], B[0], B[1]), frame=true) {
    xaxis(step=4, label="$r$")
    yaxis(step=0.2, decimals=1, label="$V(r)$")
}

% --- la lupa ---
c = (6.9, 4.55)                    % lo que se mira, en la página
L = (14.4, 4.55)                   % dónde se ve
aumento = 4
R = 2.2
path lente = circle(R) { L }

clip(&lente) { Curvas(L + aumento*(A-c), L + aumento*(B-c)) }

line_width 0.5
bezier(&lente)
circle(R/aumento) { c }
D = length(L-c)
giro = deg(acos((R/aumento - R)/D))
for s = -1 to 1 step 2 {
    n = rotate((L-c)/D, s*giro)
    polyline { c+R/aumento*n  L+R*n }
}

for l = 0 to 3 {
    text("$l = " + l + "$", color=colores[l]) { 6.2 3.1-0.45*l }
}
