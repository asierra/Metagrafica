% Ejercicio 2: una calle de cinco casas de distinto ancho
display_size 16 5
world_window 0 16 0 5

% La esquina inferior izquierda de la casa es el origen; el ancho es un parámetro.
struct Casa(ancho, tono="wheat") {
    polygon(fill=tono, color="black") { 0 0  ancho 0  ancho 2  0 2 }
    polygon(fill="brown", color="black") { -0.2 2  ancho+0.2 2  ancho/2 3.2 }
    polygon(fill="saddlebrown", color="black") {
        ancho/2-0.3 0  ancho/2+0.3 0  ancho/2+0.3 1.2  ancho/2-0.3 1.2 }
}

anchos = [2, 3, 1.6, 2.6, 2]
tonos  = ["wheat", "lightblue", "pink", "lightyellow", "lightgreen"]
x = 0.8
for i = 0 to len(anchos)-1 {
    Casa(anchos[i], tonos[i], at=(x, 1))
    x = x + anchos[i] + 0.8
}
polyline(line_width=1.5) { 0 1  16 1 }
