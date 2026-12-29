% Árboles fractales — una estructura que se contiene a sí misma.
%
% Los dos árboles son la misma estructura de cuatro líneas —un tronco con dos
% copias menores de sí mismo en la punta— invocada con ángulos de rama distintos;
% cada uno son 511 segmentos. La condición de paro es un `if` corriente, y
% `max_depth` es la red de seguridad.
%
% NOTAS --------------------------------------------------------------------
% Reconstrucción de la Fig. 4 de: Alejandro Aguilar Sierra, «Metagrafic: hacia un
% lenguaje para la graficación por computadora», Ciencias 21, enero 1991,
% pp. 29-33 (docs/11195-10937-0-PB.pdf), a partir del listado impreso en su
% apéndice. El artículo no da los ángulos: están MEDIDOS, ajustando el árbol al
% escaneo de la figura (razón 0.605, ángulos 60.0/-60.0 y 65.2/-35.1, ancho
% reducido a 0.60 en los dos). Superpuesto al impreso, coincide hasta las ramas
% finas. Es la figura que demuestra la afirmación central del artículo:
% «Lo que hace realmente poderoso a MG es el uso de estructuras. […]
% Recursividad. Una estructura puede contenerse a sí misma, permitiendo
% sorprendentes efectos.»
%
% Aquel listado NO tenía condición de paro —no había condicionales en el lenguaje
% de 1991—, así que el límite de profundidad era lo ÚNICO que detenía el árbol:
% era infraestructura de carga, no una guarda defensiva.

% --- Procedencia y advertencia -----------------------------------------------
% El Apéndice 1 del artículo IMPRIME el listado V0 de esta figura, así que esto
% es un port y no una invención. El PDF es un ESCANEO sin capa de texto y el
% listado trae erratas (O por 0, "AS" por "AF", y "STST THETA / AF 0.6 0.6" donde
% se lee "SCST 0.6 0.6"; la razón medida apoya esa lectura), de modo
% que lo de abajo es una RECONSTRUCCIÓN, no una transcripción. Lo que el listado
% fija sin ambigüedad —y es todo lo que hace falta— es la geometría:
%
%   OPST AF            % abre la estructura
%   VAR THETA PHI      % ¡structs parametrizadas, en 1991!
%   PL 0 0 0 0.5 NL    % el tronco: un segmento de (0,0) a (0,0.5)
%   SCST 0.6 0.6       % las ramas van a 0.6 de la escala
%   RTST THETA         % ...giradas theta...
%   AF 0 0.5 NL        % ...y colocadas en la PUNTA del tronco
%   RTST PHI           % la segunda rama, con el OTRO ángulo
%   AF 0 0.5 NL
%   CLST
%
% El mapeo a V3 es casi 1:1 (VAR → parámetros de struct; SCST/RTST → scale y
% rotate como sentencias; la colocación por lista de puntos → translate).

% --- Lo que este archivo cubre en exclusiva ----------------------------------
% ⚠ Es el ÚNICO ejemplo del corpus donde una struct se invoca a sí misma
% (recursión). Verificado por barrido de examples/ y lib/ el
% 2026-07-22: cero recursión en todo el árbol antes de este archivo.
%
% 🔎 Y el listado de arriba es lo que motivó implementar `max_depth`: NO
% TIENE CONDICIÓN DE PARO. No podía tenerla: no había condicionales. El límite de profundidad era lo ÚNICO que detenía
% este árbol: infraestructura de carga, no una red de seguridad. De ahí el tope
% por default de 32 niveles, `max_depth n` para cambiarlo, y un error con mensaje
% —no un volcado— al pasarse.
%
% Aquí el paro es explícito, con `if`, que es el idioma V3 correcto: `max_depth`
% es la red, no el freno. Con 8 niveles la profundidad de anidamiento es 9, muy
% por debajo del tope; súbelo si quieres un árbol más profundo.

display_size 14.1 10

% La ventana tiene las proporciones del lienzo, así que no sobran bandas.
world_window 0 1.72 -0.03 1.19

% --- La estructura recursiva -------------------------------------------------
% Un tronco vertical y, en su punta, DOS copias de sí misma: más chicas y con
% ángulos distintos. Todo el detalle del dibujo sale de eso.
%
%   theta, phi  ángulos de las dos ramas (grados; el signo abre a cada lado)
%   n           niveles que faltan por dibujar = la condición de paro
%   s           razón de escala entre un nivel y el siguiente
struct arbol(theta, phi, n, s) {
    polyline { 0 0  0 0.5 }            % el tronco

    if n > 0 {
        % Cada rama se arma en su propio bloque: `rotate` y `scale` son estado
        % con ámbito, así que la segunda rama no hereda el giro de la
        % primera. Componen en orden de escritura (T·S·R): el giro ocurre en la
        % base de la rama, la escala la encoge, y la traslación la lleva a la
        % punta del tronco.
        { translate 0 0.5   scale s   rotate theta
          arbol(theta, phi, n-1, s) }

        { translate 0 0.5   scale s   rotate phi
          arbol(theta, phi, n-1, s) }
    }
}

% --- Los dos árboles de la Fig. 4 --------------------------------------------
% MISMA estructura, mismo número de niveles, misma escala: solo cambian dos
% ángulos y el resultado no se parece.
%
% `scale 0.6 1` angosta el árbol completo, como salió impreso en 1991.

% Izquierdo: ángulos simétricos (theta = -phi) → copa equilibrada.
{ translate 0.445 0   scale 0.6 1   arbol(60, -60, 8, 0.6) }

% Derecho: «ángulos distintos de rotación», como dice el texto del artículo.
% La asimetría se propaga a todas las escalas: el árbol se recuesta.
{ translate 1.318 0   scale 0.6 1   arbol(65, -35, 8, 0.6) }
