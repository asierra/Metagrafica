% Ejercicio 4: una onda amortiguada con su envolvente
A   = 1            % amplitud
tau = 4            % tiempo de decaimiento
T   = 1.5          % periodo

display_size 12 7
world_window -0.5 11.5 -3.5 3.5
k = 3              % unidades de la página por unidad de amplitud

path onda  = { }
path arriba = { }
path abajo = { }
for i = 0 to 300 {
    t = 10*i/300
    env = A*exp(-t/tau)
    path onda   += { t k*env*cos(2*pi*t/T) }
    path arriba += { t k*env }
    path abajo  += { t -k*env }
}
polyline { 0 0  10.8 0 }
polyline(&arriba, dash="dashed", color="gray")
polyline(&abajo, dash="dashed", color="gray")
polyline(&onda, color="blue", line_width=1.5)
