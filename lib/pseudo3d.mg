% =====================================================================
%  pseudo3d.mg — Piezas sólidas para simulación pseudo-3D en MetaGráfica V3.
%  Ver plan_pseudo3d.md.
%
%  ⚠️ REESCRITA EL 2026-07-31 SOBRE `plane3d`, y en el camino se RETIRÓ `plano`.
%
%  La versión anterior horneaba la proyección dentro de cada forma: `plano(w,h,k)`
%  con su propia cizalla y `prisma(w,h,d,a,f)` con su propio ángulo de escorzo.
%  Funcionaba, y su defecto se puede MEDIR: en `fig2-7b-v3` la pantalla (k=0.3)
%  recedía a 73.3° y el cristal (a=35) a 35.0°. Treinta y ocho grados de diferencia
%  entre dos piezas del mismo dibujo, que coincidían solo porque se habían colocado
%  a mano hasta verse bien. Eso es lo que arregla tener una cámara: las piezas dejan
%  de tener cada una su propia idea de la profundidad.
%
%  `plano` SE FUE porque ya existe y se llama `plane3d`:
%      { plane3d(at=[x,y,z], u=[…], v=[…])
%        rectangle(fill=gray(0.8), color="black") { 0 0  1 1 } }
%  Es más corto que invocarlo, no hereda una cizalla ajena, y encima un `circle`
%  dibujado ahí dentro sale como la elipse EXACTA de su proyección. Una struct que
%  solo envuelve una primitiva y le quita generalidad no se gana el sitio.
%
%  ⚠️ Sin z-buffer: el orden de PINTADO es el orden de escritura. Dibuja de atrás
%    hacia adelante (primero lo lejano).
%
%  ✅ YA HAY COMPUERTA: `examples/seccion_eficaz.mg` la incluye y está en el corpus
%    (2026-08-03), así que `cono` y `cilindro` se recompilan en cada `check`. Antes no
%    la miraba nadie y podía pudrirse en silencio.
%
%  ✅ LOS NOMBRES DE VARIABLE YA NO SE PISAN (arreglado el 2026-08-03). Este archivo
%    asigna nombres cortísimos —`qx qy ux uy vx vy dx dy dz cx cy cz aa bb dd g k`…— y
%    hasta esa fecha se llevaban por delante los del `.mg` que invocaba una pieza, sin
%    error y sin aviso. Ahora el cuerpo de una struct es FRONTERA para las escrituras,
%    así que estos nombres son de verdad internos y puedes usar los que quieras fuera.
%    ⚠️ `examples/seccion_eficaz.mg` colisiona con ellos A PROPÓSITO: es el guardián de
%    esa regresión, y ninguna otra cosa la cazaría.
% =====================================================================

% --- prisma(w, h, d): caja de w×h×d puesta en la ESCENA ----------------
% Las caras que miran a la cámara —tres, o menos si se la ve de frente—, cada una un
% plano del espacio. `frente`, `lado` y `techo` son los rellenos de cada pareja de
% caras opuestas.
%
% `pos` es la esquina inferior-izquierda-trasera, en coordenadas de la ESCENA, y la
% caja crece hacia +x (ancho), +y (alto) y +z (hacia el observador). Se llama `pos`
% y no `at` porque `at=` es palabra de COLOCACIÓN de una struct (§8): sigue
% disponible, y sirve para correr la pieza en la página DESPUÉS de proyectarla.
%
% QUÉ CARAS SE VEN lo decide la proyección, no el usuario: una cara mira a la cámara si
% sus dos aristas, ya proyectadas, giran en sentido antihorario. En un cuerpo convexo
% las visibles no se tapan entre sí, así que no hace falta z-buffer ni orden de pintado.
% Hasta el 2026-12-23 se dibujaban siempre techo, costado derecho y frente, y con
% azimut positivo la caja salía abierta.
% ⚠️ Eso vale DENTRO de una caja. Entre dos cajas sigue mandando el orden de escritura.
%
% ORIENTACIÓN: `ex`, `ey` y `ez` son las direcciones de las tres aristas, y por default
% son los ejes del mundo. Se dan como vectores —el mismo estilo con el que `plane3d`
% toma `u` y `v`— en vez de como un ángulo, porque un ángulo obliga a elegir alrededor
% de QUÉ, y la respuesta depende de la figura: una caja puede estar inclinada respecto
% del haz, respecto de la vertical o respecto de la línea de visión.
%
% ⚠️ NO se comprueba que sean ortonormales. Si no lo son sale un paralelepípedo
%   oblicuo, que a veces es justo lo que se quiere; la biblioteca no tiene por qué
%   decidir eso.
struct prisma_cara(o, u, v, relleno, contorno) {
    q0 = xyz(o[0], o[1], o[2])
    q1 = xyz(o[0]+u[0], o[1]+u[1], o[2]+u[2])
    q2 = xyz(o[0]+v[0], o[1]+v[1], o[2]+v[2])
    giro = (q1[0]-q0[0])*(q2[1]-q0[1]) - (q1[1]-q0[1])*(q2[0]-q0[0])
    if giro > 0.000001 {
        { plane3d(at=o, u=u, v=v)
          polygon(fill=relleno, color=contorno) { 0 0  1 0  1 1  0 1 } }
    }
}

struct prisma(w, h, d, pos=[0,0,0], ex=[1,0,0], ey=[0,1,0], ez=[0,0,1],
              frente=gray(0.85), techo=gray(0.7), lado=gray(0.55),
              contorno="black", lw=0.6) {
    px = pos[0]   py = pos[1]   pz = pos[2]
    a = [w*ex[0], w*ex[1], w*ex[2]]      % arista de ancho
    b = [h*ey[0], h*ey[1], h*ey[2]]      % arista de alto
    c = [d*ez[0], d*ez[1], d*ez[2]]      % arista de profundidad
    % Con un triedro izquierdo las seis caras girarían al revés: se le da la vuelta a c.
    det = a[0]*(b[1]*c[2]-b[2]*c[1]) - a[1]*(b[0]*c[2]-b[2]*c[0]) + a[2]*(b[0]*c[1]-b[1]*c[0])
    if det < 0 {
        px = px+c[0]   py = py+c[1]   pz = pz+c[2]
        c = [0-c[0], 0-c[1], 0-c[2]]
    }
    o = [px, py, pz]
    line_width lw
    prisma_cara(o, a, c, techo, contorno)                                  % base
    prisma_cara([px+b[0], py+b[1], pz+b[2]], c, a, techo, contorno)        % techo
    prisma_cara(o, c, b, lado, contorno)                                   % costado izquierdo
    prisma_cara([px+a[0], py+a[1], pz+a[2]], b, c, lado, contorno)         % costado derecho
    prisma_cara(o, b, a, frente, contorno)                                 % atrás
    prisma_cara([px+c[0], py+c[1], pz+c[2]], a, b, frente, contorno)       % frente
}

% --- lamina(h, d): placa delgada perpendicular al eje x ----------------
% Una sola cara: la que se ve de una lámina puesta de canto al haz, que crece en
% alto (+y) y en profundidad (+z). Va aparte de `prisma` porque una lámina no tiene
% grosor que dibujar, y porque su uso normal es con TRAMA en vez de relleno liso.
struct lamina(h, d, pos=[0,0,0], angulo=45, paso=3, contorno="black", lw=0.6) {
    px = pos[0]   py = pos[1]   pz = pos[2]
    line_width lw
    { plane3d(at=[px, py, pz], u=[0, 0, d], v=[0, h, 0])
      polygon(hatch=angulo, hatch_gap=paso, color=contorno) { 0 0  1 0  1 1  0 1 } }
}

% --- cono(r, axis, pos) y cilindro(r, axis, pos): siluetas de revolución --------
%
% Un cono y un cilindro no son caras planas: lo que se dibuja de ellos es su SILUETA,
% y esa hay que calcularla. La receta salió de `examples/irradiancia.mg` y se extrajo
% aquí después de estar probada en los tres backends, no antes.
%
% CÓMO. La proyección restringida al plano de una base es una AFINIDAD, y la tangencia
% es invariante afín. Así que en vez de resolver «tangente a una elipse» en la página,
% se retro-proyecta al marco de la base —un 2x2— donde el borde vuelve a ser un CÍRCULO:
%   - cono: el ápice cae en (a,b) y los puntos de tangencia están en
%     atan2(b,a) ± acos(1/D), con D = hypot(a,b) medido en radios.
%   - cilindro: los dos círculos son iguales, así que las tangentes comunes tocan en
%     atan2(s) ± 90°, con s el desplazamiento entre centros retro-proyectado. Sin acos.
% Los puntos de tangencia vuelven al ESPACIO y las generatrices se trazan con `xyz()`
% en sus dos extremos, porque son rectas de verdad del cuerpo.
%
% ⚠️ `axis` es el vector del ápice (o de la base) al OTRO extremo: lleva dirección y
%   longitud juntas, así que no hace falta un parámetro de altura.
% ⚠️ Van en ALAMBRE, como el resto de esta biblioteca: se trazan los bordes, no se
%   rellena el cuerpo. Rellenarlo pide el arco lejano de la base, que es otra cuenta.

% --- cono ---
% ⚠️ Si el ápice cae DENTRO de la base proyectada (D <= 1) se está mirando el cono por
%   dentro y no hay silueta que trazar: se dibuja solo la base. Sin esa guarda `acos`
%   abortaría, que es correcto pero no es lo que una figura quiere aquí.
struct cono(r, axis=[0,1,0], pos=[0,0,0], base=true, contorno="black", lw=0.6) {
    axl = sqrt(axis[0]*axis[0] + axis[1]*axis[1] + axis[2]*axis[2])
    dx = axis[0]/axl   dy = axis[1]/axl   dz = axis[2]/axl
    cx = pos[0] + axis[0]   cy = pos[1] + axis[1]   cz = pos[2] + axis[2]

    % marco de la base: e1 ⊥ eje (horizontal si se puede), e2 = eje x e1
    hh = sqrt(dz*dz + dx*dx)
    e1x = 1   e1y = 0   e1z = 0
    if hh > 0.001 { e1x = dz/hh   e1z = -dx/hh }
    e2x = dy*e1z - dz*e1y   e2y = dz*e1x - dx*e1z   e2z = dx*e1y - dy*e1x

    line_width lw
    color contorno
    if base {
        { plane3d(at=[cx, cy, cz], u=[r*e1x, r*e1y, r*e1z], v=[r*e2x, r*e2y, r*e2z])
          circle(1) { 0 0 } }
    }

    pO = xyz(cx, cy, cz)
    pU = xyz(cx + r*e1x, cy + r*e1y, cz + r*e1z)
    pV = xyz(cx + r*e2x, cy + r*e2y, cz + r*e2z)
    pA = xyz(pos[0], pos[1], pos[2])
    ux = pU[0] - pO[0]   uy = pU[1] - pO[1]
    vx = pV[0] - pO[0]   vy = pV[1] - pO[1]
    dd = ux*vy - uy*vx
    qx = pA[0] - pO[0]   qy = pA[1] - pO[1]
    aa = ( qx*vy - qy*vx) / dd
    bb = (-qx*uy + qy*ux) / dd
    DD = sqrt(aa*aa + bb*bb)

    if DD > 1 {
        t0 = atan2(bb, aa)
        dt = acos(1/DD)
        g1 = t0 + dt   g2 = t0 - dt
        polyline { xyz(pos[0], pos[1], pos[2])
                   xyz(cx + r*(cos(g1)*e1x + sin(g1)*e2x),
                       cy + r*(cos(g1)*e1y + sin(g1)*e2y),
                       cz + r*(cos(g1)*e1z + sin(g1)*e2z)) }
        polyline { xyz(pos[0], pos[1], pos[2])
                   xyz(cx + r*(cos(g2)*e1x + sin(g2)*e2x),
                       cy + r*(cos(g2)*e1y + sin(g2)*e2y),
                       cz + r*(cos(g2)*e1z + sin(g2)*e2z)) }
    }
}

% --- cilindro ---
% `pos` es el centro de una base y `axis` lleva a la otra. Se trazan las dos tangentes
% comunes, la tapa que MIRA al observador entera, y de la otra solo la media luna que
% asoma: un cilindro con los dos bordes completos se lee como DOS PLATOS, no como un
% cuerpo. (Así lo resolvía ya el `detector` de la fig. 20.5 de IMQ en 1998: medio arco
% en la tapa que se oculta, círculo entero en la que se ve.)
struct cilindro(r, axis=[0,1,0], pos=[0,0,0], contorno="black", lw=0.6) {
    axl = sqrt(axis[0]*axis[0] + axis[1]*axis[1] + axis[2]*axis[2])
    dx = axis[0]/axl   dy = axis[1]/axl   dz = axis[2]/axl
    c2x = pos[0] + axis[0]   c2y = pos[1] + axis[1]   c2z = pos[2] + axis[2]

    hh = sqrt(dz*dz + dx*dx)
    e1x = 1   e1y = 0   e1z = 0
    if hh > 0.001 { e1x = dz/hh   e1z = -dx/hh }
    e2x = dy*e1z - dz*e1y   e2y = dz*e1x - dx*e1z   e2z = dx*e1y - dy*e1x

    % La retro-proyección va ANTES de dibujar, porque el signo de su determinante es
    % lo que decide cuál tapa se dibuja entera.
    pO = xyz(pos[0], pos[1], pos[2])
    pU = xyz(pos[0] + r*e1x, pos[1] + r*e1y, pos[2] + r*e1z)
    pV = xyz(pos[0] + r*e2x, pos[1] + r*e2y, pos[2] + r*e2z)
    pB = xyz(c2x, c2y, c2z)
    ux = pU[0] - pO[0]   uy = pU[1] - pO[1]
    vx = pV[0] - pO[0]   vy = pV[1] - pO[1]
    dd = ux*vy - uy*vx
    qx = pB[0] - pO[0]   qy = pB[1] - pO[1]
    aa = ( qx*vy - qy*vx) / dd
    bb = (-qx*uy + qy*ux) / dd
    ga = deg(atan2(bb, aa))       % dirección pos → otra base, en el marco de la base

    line_width lw
    color contorno

    % --- las dos tapas ---
    % ⚠️ CUÁL mira al observador lo dice el SIGNO de `dd`, sin profundidad y sin
    % z-buffer: `(e1, e2, eje)` es un triedro DERECHO, así que su proyección conserva
    % la orientación —`dd > 0`— exactamente cuando el eje apunta hacia acá. Es la
    % información de un back-face culling, sacada del determinante 2x2 que la
    % retro-proyección ya tenía calculado. 📌 Y por eso esto NO contradice la regla de
    % `prisma` («qué cara queda detrás es MODELADO»): allí hay tres caras planas y la
    % respuesta depende de cuál se quiera creer opaca; aquí el cuerpo se tapa a sí
    % mismo, y eso sí lo decide la geometría.
    % La media luna visible es la que va de tangente a tangente por el lado de FUERA,
    % o sea la centrada en la dirección que se aleja de la tapa cercana.
    if dd > 0 {
        { plane3d(at=[pos[0], pos[1], pos[2]], u=[r*e1x, r*e1y, r*e1z], v=[r*e2x, r*e2y, r*e2z])
          arc(1, from=ga + 90, to=ga + 270) { 0 0 } }
        { plane3d(at=[c2x, c2y, c2z], u=[r*e1x, r*e1y, r*e1z], v=[r*e2x, r*e2y, r*e2z])
          circle(1) { 0 0 } }
    } else {
        { plane3d(at=[c2x, c2y, c2z], u=[r*e1x, r*e1y, r*e1z], v=[r*e2x, r*e2y, r*e2z])
          arc(1, from=ga - 90, to=ga + 90) { 0 0 } }
        { plane3d(at=[pos[0], pos[1], pos[2]], u=[r*e1x, r*e1y, r*e1z], v=[r*e2x, r*e2y, r*e2z])
          circle(1) { 0 0 } }
    }

    % Las tangentes comunes de dos círculos IGUALES son perpendiculares a la línea de
    % centros: no hay nada que resolver, solo girar 90°.
    for k = 0 to 1 {
        g = atan2(bb, aa) + rad(90 - 180*k)
        polyline { xyz(pos[0] + r*(cos(g)*e1x + sin(g)*e2x),
                       pos[1] + r*(cos(g)*e1y + sin(g)*e2y),
                       pos[2] + r*(cos(g)*e1z + sin(g)*e2z))
                   xyz(c2x + r*(cos(g)*e1x + sin(g)*e2x),
                       c2y + r*(cos(g)*e1y + sin(g)*e2y),
                       c2z + r*(cos(g)*e1z + sin(g)*e2z)) }
    }
}
