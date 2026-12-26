# Ejercicios cortos del taller

> Ocho ejercicios de 5 a 15 minutos para las sesiones 2 a 4 de `taller_temario_8sem.md`, entre ver la
> galería y trabajar en la figura propia. Los encargos grandes están en `taller_material.md` §3 y
> `taller_temario_8sem.md` §6.
>
> **Lo que va en cita se entrega; lo demás es para quien facilita.** Los enunciados no nombran
> comandos, así que también sirven en la sesión 1 sin estropear la medición.
>
> ⚠️ **Las soluciones están en `taller_ejercicios/soluciones/`. No las abras antes de intentarlo.** Son
> una manera de resolverlos, no la única. Se compilaron y miraron el 2026-12-22; ninguna compuerta las
> vigila, así que hay que volver a compilarlas antes del taller.
>
> Creado 2026-12-22.

## Cómo hacerlos

Con la referencia y la galería abiertas. Por cada ejercicio se anotan tres cosas, que son las de la hoja
de conteo (`taller_material.md` §4):

| Qué escribí primero | Qué dijo `mg` | Qué tuve que buscar, y si lo hallé |
|---|---|---|
|  |  |  |

## Los ejercicios

### 1. Una casa

> Dibuja una casa: paredes, techo y puerta, cada parte de un color. Escribe debajo su nombre, centrado.

*Practica:* el lienzo, las coordenadas, figuras con relleno, texto. *Tropiezo probable:* confundir los
centímetros del papel con las unidades del dibujo.

### 2. Una calle

> Pon cinco casas en fila, sobre una línea de suelo. Cada una tiene un ancho distinto. Dibuja la casa una
> sola vez en tu archivo.

*Practica:* una pieza con parámetros, colocarla, una lista y un lazo. *Tropiezo probable:* escalar la
casa en vez de darle el ancho, con lo que la puerta también se ensancha. Con el ancho ya variable, dos
más, que `mg` no puede avisar y solo se ven mirando la figura: la puerta y la ventana se salen de las casas
angostas, porque hay que decidir desde qué lado se mide cada parte; y si las casas se colocan con
`scale=`, el avance de una a otra también hay que multiplicarlo. Y si sobra media página,
compara las proporciones de `display_size` y `world_window`: si difieren mucho, `mg` tampoco avisa.

### 3. Un reloj

> Dibuja un reloj con sus doce números y sus dos manecillas. La hora y los minutos se escriben arriba del
> archivo: al cambiarlos, las manecillas se mueven solas. A las 10:30, la manecilla de las horas debe estar
> a medio camino entre el 10 y el 11.

*Practica:* ángulos, un lazo, un texto que sale de un número. *Tropiezo probable:* los ángulos crecen al
revés que las horas y empiezan a la derecha; `cos` y `sin` van en radianes, pero `rotate=` va en grados.
Si la manecilla casi no se mueve, recibió radianes: parece que `rotate=` no funciona, y `mg` no dice nada.

### 4. Una onda que se apaga

> Dibuja una oscilación cuya amplitud decae con el tiempo, y su envolvente con línea punteada. La
> amplitud, el periodo y el tiempo de decaimiento se escriben arriba del archivo.

*Practica:* una curva calculada punto por punto. *Tropiezo probable:* querer escribir el lazo dentro de
las coordenadas.

### 5. La misma onda, para publicarla

> Convierte la figura anterior en una gráfica: dos ejes con sus números, nombre y unidades, y una leyenda
> que diga cuál curva es cuál.

*Practica:* la gráfica con datos en sus propias unidades. *Tropiezo probable:* poner las unidades de los
datos en el lienzo, en vez de en la gráfica.

### 6. Un polígono de *n* lados

> Dibuja un polígono regular inscrito en un círculo, con sus vértices marcados. El número de lados se
> escribe una sola vez: cambiarlo de 5 a 12 debe bastar.

*Practica:* un trayecto que se usa dos veces, para rellenar y para marcar.

### 7. Un árbol

> Dibuja un tronco con dos ramas en la punta; cada rama es una copia menor del árbol entero. Haz dos
> árboles, uno estrecho y otro abierto, sin escribir el árbol dos veces.

*Practica:* una pieza que se contiene a sí misma. *Tropiezo probable:* olvidar cuándo parar, o que la
segunda rama herede el giro de la primera.

### 8. Cinco figuras rotas

> Estas cinco figuras tienen un error cada una. Compílalas y arréglalas guiándote solo por lo que diga
> `mg`. Si un mensaje no te basta, anota qué entendiste antes de abrir la referencia.

Se reparten los archivos de `taller_ejercicios/rotas/`. **Es el que llena la hoja 4.2**: que un mensaje
sale lo comprueban las pruebas; que se entiende no lo ha medido nadie.

| archivo | qué tiene | qué dice `mg` |
|---|---|---|
| `r1_coordenadas` | espacios en una suma, entre coordenadas | error: pégalo o usa paréntesis |
| `r2_puntos` | el radio de un punto con el nombre del de un círculo | error: va en `size=` |
| `r3_lazo` | un lazo dentro de las coordenadas | error: arma antes el trayecto y dibújalo después |
| `r4_vacia` | una pieza que se define y no se coloca | aviso: la figura sale vacía |
| `r5_datos` | el color escrito como variable | aviso: va sin el signo igual |

## Orden sugerido

| sesión | ejercicios |
|---|---|
| 2, tras el vocabulario | 1, 2 y 8 |
| tarea 2 → 3 | 3 y 4 |
| 3, antes de meter sus datos | 5 |
| tarea 3 → 4, para quien quiera más | 6 y 7 |
