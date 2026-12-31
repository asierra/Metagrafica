% Dispersión de Rutherford — cuatro partículas alfa de la misma energía
%
% Cada trayectoria es una hipérbola con foco en el núcleo, y se calcula de una sola
% cosa: el ángulo que se desvía. Un `for` arma la curva punto por punto. En la primera,
% el parámetro de impacto b y las asíntotas salen de la misma fórmula, y el ángulo se
% marca con `lib/geometria.mg`.
%
% NOTAS --------------------------------------------------------------------
% RECONSTRUCCIÓN de la Fig. 1.3 de de la Peña, «Introducción a la mecánica cuántica»,
% 3ª ed.; por eso no lleva número. La original tecleaba unos 80 puntos por curva, 349
% líneas de datos. Ajustados, son hipérbolas exactas con la misma `a` y desvíos de 30°,
% 59°, 91° y 150°; aquí van 60° y 90°. Salía además estirada en vertical, y los 30° se
% veían como unos 50°.
%
% r(f) = l/(e cos f - 1), e = 1/sen(theta/2), l = a(e^2-1), b = a cot(theta/2). `f` se
% mide desde el eje de la hipérbola.
%
% Verificador: las asíntotas de la primera se trazan aparte, con b y el centro de la
% hipérbola. Si la fórmula se rompe, la curva deja de pegarse a ellas.

display_size 16 4.6
world_window 0 16 -0.7 3.9
font_size 9
include "../lib/geometria.mg"

a = 0.25           % media distancia mínima, cm: la fija la energía
R = 3.4            % hasta dónde se sigue cada trayectoria

% La hipérbola de foco en el núcleo que desvía `theta` grados a quien llega por la izquierda.
struct Trayectoria(theta) {
    e = 1/sin(rad(theta/2))                    % excentricidad
    l = a*(e^2-1)
    eje = 90+theta/2                           % hacia dónde mira el vértice
    abre = deg(acos((1+l/R)/e))                % donde r = R
    t = { }
    for i = 0 to 60 {
        f = abre-2*abre*i/60
        t += { rotate((l/(e*cos(rad(f))-1), 0), eje+f) }
    }
    polyline(&t, marker_end="arrow", marker_size=5)
    polyline(dash="dashed", line_width=0.4) { -2.7 0  0.5 0 }
    dot(2) { 0 0 }
    text("$" + str(theta) + "\degree$", side="bottom", side_gap=6) { 0 0 }
}

x = [3.1, 7.9, 11.7, 15.4]
angulos = [30, 60, 90, 150]
for i = 0 to 3 { Trayectoria(angulos[i], at=(x[i], 0)) }

% En la primera: parámetro de impacto y ángulo de dispersión
b = a/tan(rad(angulos[0]/2))
N = (x[0], 0)
V = N + (-a, b)                                % donde se cruzan las asíntotas
u = rotate((1, 0), angulos[0])
polyline(dash="dashed", line_width=0.4) { V+(-2.9, 0)  V+(1.6, 0) ; V  V+3*u }
polyline(dash="dotted", line_width=0.6) { N  N+(0, b) }
Angulo(V+(1, 0), V, V+u, r=0.9)
text("$\theta$", side="right") { V+0.9*rotate((1, 0), angulos[0]/2) }
text("$b$", side="right") { N+(0, b/2) }
