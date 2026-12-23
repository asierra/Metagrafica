% Una caja y seis cámaras — view3d con la misma escena.
%
% La misma caja de 3 × 2 × 2 y la misma placa, dibujadas seis veces; lo único que cambia
% es la sentencia view3d. El acimut gira la escena, la elevación levanta la cámara y la
% proyección oblicua deja la cara del frente sin deformar, para poder medirla. La
% biblioteca pseudo3d.mg decide qué caras se ven.
%
% NOTAS ————————————————————————————————————————————————————————————————
%
% COBERTURA EXCLUSIVA: es la única figura que usa `prisma` y `lamina`, y la única con
% `view3d(type="oblique")`. Hasta el 2026-12-23 `prisma` pintaba siempre las mismas
% tres caras y con acimut positivo la caja salía abierta: ninguna compuerta lo veía,
% porque nadie la dibujaba.
%
% VERIFICADOR INCORPORADO: en cada panel la caja tiene que leerse CERRADA. El acimut
% positivo enseña el costado izquierdo, el negativo el derecho y la elevación negativa
% la base. Las caras de una pareja comparten gris, así que si se cuela una trasera se
% ve como un hueco.
%
% La placa va del lado que la cámara no tapa con la caja (`px`), porque entre piezas
% sigue mandando el orden de escritura.

include "../lib/pseudo3d.mg"

display_size 13 9
world_window 0 13 0 9
font_size 9
align "center"

struct Escena(px) {
    % centrada en el origen, para que girar la cámara no la mueva del panel
    lamina(2, 2, pos=[px, -1, -1])
    prisma(3, 2, 2, pos=[-1.5, -1, -1])
}

az = [-30, 30, -60, 30]
el = [ 20, 20,  35, -20]
for i = 0 to 3 {
    col = mod(i, 3)
    x = 2.2+4.3*col
    y = 6.6-4.4*(i-col)/3
    lado = -2.2
    if az[i] < 0 { lado = 2.2 }
    { translate x y
      scale 0.72
      view3d(azimuth=az[i], elevation=el[i])
      Escena(lado) }
    text("acimut $" + str(az[i]) + "\degree$, elevación $" + str(el[i]) + "\degree$") { x y-2.0 }
}

{ translate 6.5 2.2
  scale 0.72
  view3d(type="oblique", angle=45, foreshorten=0.5)
  Escena(2.2) }
text("oblicua, 45\degree") { 6.5 0.2 }

{ translate 10.8 2.2
  scale 0.72
  view3d(azimuth=0, elevation=0)
  Escena(2.2) }
text("de frente") { 10.8 0.2 }
