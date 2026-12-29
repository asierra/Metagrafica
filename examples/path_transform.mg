% Transformar un trayecto: rotate, scale, translate y shear como operaciones.
%
% Cada una toma un trayecto y devuelve otro, que se puede soldar, rellenar o
% medir. Con una sola pieza se arma una onda que se apaga (scale), una flor de
% un solo trazo (rotate) y una banda entre una curva y su copia (translate).
% Con shear, la celda de una red cuadrada pasa a ser oblicua.
%
% NOTAS --------------------------------------------------------------------
% La sentencia `rotate 30` gira lo que se dibuja después; `rotate(&p, 30)` da el
% trayecto girado. Las dos giran alrededor del origen.
%
% Verificador: la flor cierra. Cada pétalo sale del origen y vuelve a él, así que
% al soldar los seis no puede quedar ningún hueco en el centro.
%
% ⚠ COBERTURA EXCLUSIVA: es el único ejemplo con las cuatro operaciones y con una
% operación escrita dentro de las llaves.

display_size 14 9
world_window 0 14 0 9

path lobulo = sine(half_cycles=1, amplitude=1) { 0 0  1 0 }

% scale: cada lóbulo es el mismo, más bajo y volteado
path onda = { 0 0 }
for k = 0 to 5 {
    path onda += scale(&lobulo, 1, 1.5*(-0.7)^k)
}
{ translate 0.5 6.6
  polyline(color="gray") { 0 0  6 0 }
  bezier(&onda, color="blue", line_width=1.2) }

% rotate: seis pétalos en un solo trayecto, que se rellena de una vez
path petalo = smooth { 0 0  0.9 0.45  1.7 0  0.9 -0.45  0 0 }
path flor = { 0 0 }
for k = 0 to 5 {
    path flor += rotate(&petalo, 60*k)
}
{ translate 10.7 6.6
  bezier(&flor, fill="gold", color="brown") }

% translate: la banda va por la curva y regresa por su copia
path borde = sample(&onda, 90, curve=true)
{ translate 0.5 1.9
  polygon(fill="lightblue", color="blue") { &borde  reverse(translate(&borde, 0, 0.8)) } }

% shear: la celda cuadrada y la oblicua
path celda = { 0 0  1.6 0  1.6 1.6  0 1.6 }
{ translate 8.9 1.1
  polyline(&celda, closed=true, color="gray", dash="dashed")
  polyline(shear(&celda, 0.6, 0), closed=true, color="red") }

font_size 11
text("scale",     align="center") { 3.5 4.4 }
text("rotate",    align="center") { 10.7 4.4 }
text("translate", align="center") { 3.5 0.3 }
text("shear",     align="center") { 10.2 0.3 }
