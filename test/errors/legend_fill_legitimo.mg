% EXPECT_NO_WARN: rror
% El fondo de la leyenda mide sus rótulos: con fracción, multilínea, a la derecha y sin él.
display_size 12 8
world_window 0 12 0 8
plot(x=(0,10), y=(0,100), box=(1,1,5.5,7.5), grid=true) {
  legend(at="top-left", fill="white") {
    entry("Teoría $\frac{a}{b}$") { polyline { 0 0.5  1 0.5 } }
    entry("dos/nrenglones") { polyline { 0 0.5  1 0.5 } }
  }
}
plot(x=(0,10), y=(0,100), box=(6.5,1,11,7.5), grid=true) {
  rule(x=5, label="umbral", label_at="legend")
  legend(at="bottom-right", fill="none")
}
