% Ejercicio 5: la misma onda, con ejes, unidades y leyenda
A   = 1
tau = 4
T   = 1.5

display_size 12 8
world_window 0 12 0 8

path onda  = { }
path arriba = { }
path abajo = { }
for i = 0 to 300 {
    t = 10*i/300
    env = A*exp(-t/tau)
    path onda   += { t env*cos(2*pi*t/T) }
    path arriba += { t env }
    path abajo  += { t -env }
}

% Los datos van en sus unidades (segundos y centímetros); box es el lugar en la página.
plot(x=(0, 10), y=(-1, 1), box=(1.6, 1.4, 11.5, 7.5)) {
    polyline(&arriba, dash="dashed", color="gray")
    polyline(&abajo, dash="dashed", color="gray")
    polyline(&onda, color="blue", line_width=1.5)
    xaxis(step=2, label="tiempo (s)")
    yaxis(step=0.5, label="desplazamiento (cm)")
    legend(at="top-right") {
        entry("onda")       { polyline(color="blue", line_width=1.5) { 0 0.5  1 0.5 } }
        entry("envolvente") { polyline(dash="dashed", color="gray") { 0 0.5  1 0.5 } }
    }
}
