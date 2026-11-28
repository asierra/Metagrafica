/*
       File:  Display.cpp
              Device-independent part of the graphics state machine: the
              structure resolution shared by every backend.
MetaGrafica:  Human descriptive language to generate publication quality
              graphics.
     Author:  Alejandro Aguilar Sierra, UNAM
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "Display.h"

// Las razones comunes van en español; el resto, con strerror, que en el locale
// "C" sale en inglés. Mejor una razón en inglés que ninguna.
void abortOutputOpen(const std::string &filename, int err) {
  const char *why;
  switch (err) {
    case ENOENT: why = "no existe el directorio";       break;
    case EACCES: why = "sin permiso de escritura";      break;
    case EISDIR: why = "es un directorio";              break;
    case EROFS:  why = "el sistema de archivos es de solo lectura"; break;
    case ENOSPC: why = "no queda espacio en el disco";  break;
    default:     why = strerror(err);                   break;
  }
  fprintf(stderr, "mg: no se pudo escribir '%s': %s\n", filename.c_str(), why);
  exit(1);
}

// Aviso de lienzo en blanco. Ver el comentario de `inkPoint` en Display.h para
// qué mide la cobertura; aquí solo va la REGLA de cuándo hablar.
//
// Se avisa únicamente cuando la caja de la tinta NO TOCA la página. Es la
// condición segura: una caja que no intersecta el lienzo garantiza que no se
// pintó nada visible, así que no hay falsos positivos. Al revés no vale —una
// caja que sí toca puede seguir sin pintar nada dentro—, y esos casos se
// callan a propósito: en un aviso, un falso negativo cuesta mucho menos que
// enseñar a ignorarlo.
//
// Y NO se avisa cuando no hubo tinta ninguna: un .mg que no dibuja nada suele
// ser deliberado (`examples/curvas3.mg` es una biblioteca de datos y compila en
// blanco, y está en el corpus del golden). "No dibujé nada" es una decisión;
// "dibujé fuera del papel" es un accidente.
void Display::warnIfOffCanvas() const {
  if (!has_ink) return;
  if (inkx1 >= 0 && inkx0 <= dvx && inky1 >= 0 && inky0 <= dvy) return;

  // dvx/dvy y la cobertura están en puntos (los tres backends convierten en
  // start()); el mensaje va en cm, que es la unidad en la que el usuario
  // escribió `display_size`.
  const double k = point_to_cm;
  fprintf(stderr,
          "Aviso: la figura sale EN BLANCO — todo lo dibujado cae fuera del lienzo.\n"
          "  lienzo: x 0..%.2f, y 0..%.2f cm\n"
          "  dibujo: x %.2f..%.2f, y %.2f..%.2f cm\n"
          "  La ventana del mundo (world_window %g %g %g %g) es un recorte fijo: no se\n"
          "  ajusta a los datos. Si usas plot, su box= va en unidades de MUNDO, no en cm.\n",
          dvx * k, dvy * k,
          inkx0 * k, inkx1 * k, inky0 * k, inky1 * k,
          wwx, wwx + wwdx, wwy, wwy + wwdy);
}

// Aviso de ventana DESPROPORCIONADA: el error nº 1 de quien llega a MG es escribir
// world_window en las unidades de sus datos (`world_window 0.4 2.5 0 100`) creyendo
// que se ajusta como un plot. El motor es isométrico (§3.1), así que una ventana de
// proporción 1:48 en un lienzo 3:2 ocupa el 1.4 % del ancho y el resto sale en
// blanco. Compila limpio y nada lo veía; es además la única falla que sobrevivió a
// las tres variantes del Modelfile del agente (bitácora 2026-07-29 quinquies).
//
// La regla: avisar si la ventana puede ocupar MENOS DEL 20 % del lienzo en algún
// sentido. Medido el 2026-11-28 sobre el corpus: el más bajo es fig2-5 con 33 % (y
// es legítimo; lo fija test/errors/ventana_angosta_legitima.mg), el siguiente 52 %,
// y el resto 65 % o más; el error típico con unidades de datos da 1.4 %. Se empezó
// en 10 % y se subió porque el ejemplo que la REFERENCIA usa para este tropiezo
// (`world_window 0 1 0 6` en 12 × 8 cm: el eje x entero en 1.3 cm) ocupa el 11 % y
// se quedaba sin aviso. Dejar el 80 % del lienzo en blanco casi nunca es a propósito,
// y el aviso no es fatal.
// Con stretch no hay sobrante: no aplica.
void Display::warnIfWindowMismatch() const {
  if (stretch_mode || wwdx <= 0 || wwdy <= 0 || dvx <= 0 || dvy <= 0) return;
  const double wa = wwdx / wwdy, da = dvx / dvy;
  const bool narrow = wa < da;               // la ventana es más angosta que el lienzo
  const double fill = narrow ? wa / da : da / wa;
  if (fill >= 0.20) return;

  const double k = point_to_cm;              // dvx/dvy ya están en puntos (start())
  fprintf(stderr,
          "Aviso: la ventana del mundo solo puede ocupar el %.1f%% del %s del lienzo;\n"
          "  el resto sale en blanco. world_window %g %g %g %g mide %g × %g, y el\n"
          "  lienzo %.4g × %.4g cm. El motor no estira los ejes: la escala es la misma\n"
          "  en x y en y. ¿Son las unidades de tus datos? world_window va en unidades\n"
          "  de la página; el rango de los datos va en plot(x=…, y=…).\n",
          100 * fill, narrow ? "ancho" : "alto",
          wwx, wwx + wwdx, wwy, wwy + wwdy, wwdx, wwdy, dvx * k, dvy * k);
}

void Display::structure(const std::string &name) {
  Structure *strct = mg_context ? mg_context->getStructure(name) : nullptr;
  if (!strct) {
    fprintf(stderr, "Error: estructura '%s' no definida\n", name.c_str());
    return;
  }
  dsstack.push(dspstate);
  Matrix prevmtst = mtst;
  strct->draw(*this);
  dspstate = dsstack.top();
  dsstack.pop();
  mtst = prevmtst;
}
