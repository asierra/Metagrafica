/*
       File:  structures.h
              Definition of complex graphic items based on a list of primitive
              graphics items and a name as identifier.
MetaGrafica:  Human descriptive language to generate publication quality
              Display in PostScript.
Copyright (c) 1988-2026 Alejandro Aguilar Sierra (algsierra@gmail.com)
Antecedents: Version 0.0 1988 Pascal and Assembler, first published paper. 
			 Version 1.0 1991 C, first published book.
			 Version 2.0 1999-2024 C++ STL, EPS only, three published books. 
			 
 This file is part of MetaGrafica.
 Licensed under the GNU General Public License v3.0 (see LICENSE file).
*/
#if !defined(MG_H)
#define MG_H

#include <algorithm>
#include "version.h"
#include "text.h"


using GraphicsItemList = std::vector<std::unique_ptr<GraphicsItem>>;


/** 
    A structure is defined by a name and a list of GraphicsItems in order to draw complex objects. 
 */
class Structure {
public:
  Structure() { times_used = 0; defined_in_device = false; }
  virtual ~Structure() = default;

  void draw(Display &);

  std::string getName() const { return name; }

  int setName(std::string n, const std::map<std::string, std::unique_ptr<Structure>>& smap) {
    if (smap.count(n)) return -1;
    name = n;
    return 0;
  }

  static Structure* getStructure(std::string nombre, const std::map<std::string, std::unique_ptr<Structure>>& smap) {
    auto it = smap.find(nombre);
    return (it != smap.end()) ? it->second.get() : nullptr;
  }

  static void define_in_device(Display &g, const std::map<std::string, std::unique_ptr<Structure>>& smap);

  void setGraphicsItems(GraphicsItemList p) { prlist = std::move(p); }
 
  bool isDefinedInDevice() const { return defined_in_device; }


  void incUses() { times_used++; }

  void decUses() { times_used--; }

  void setDefinedInDevice() { defined_in_device = true; }

protected:
  std::string name;
  unsigned times_used;
  bool defined_in_device;
  GraphicsItemList prlist;
};


/** 
   The basic structure user has a reference to a structure and is displayed 
   using the structure matrix.
 */
class StructureUser : public GraphicsItem {
public:
  StructureUser() : GraphicsItem(GI_STRUCTURE_REF), structure(nullptr) { }
  
  ~StructureUser() { if (structure) structure->decUses(); }

  void setStructure(Structure *s) { structure = s; if (structure) structure->incUses(); }

  void draw(Display &) override = 0;
protected:
  Structure* structure;
};


/** 
   A rectangle structure user is displayed over a specific user defined rectangle.
*/
class StructureRectangle : public StructureUser {
public:
  void setPoints(point q1, point q2) {  llp = q1; rup = q2; }

  void draw(Display &) override;
private:
  point llp, rup;
};


/** 
   A line structure user is displayed with a line between two points and the
   referenced structure rotated according to the line inclination.
*/
class StructureLine : public StructureUser {
public:
  StructureLine() { both_sides = false; shift = 1; gap = 0; }
  void setScale(double sx, double sy) { scale.x = sx; scale.y = sy; }
  void setPoints(point q1, point q2) {  llp = q1; rup = q2; }
  void setShift(double p) {  shift = p; }
  void setGap(double p) {  gap = p; }
  void setBothSides(bool both=true) { both_sides = both; }
  void draw(Display &) override;
private:
  void draw_side(Display &g, bool side);
  point scale;
  point llp, rup;
  double shift;
  double gap;
  bool both_sides;
};


/** 
   An arc structure user is displayed with a circular arc and the
   referenced structure rotated according to the inclination.
*/
class StructureArc : public StructureUser {
public:
  StructureArc() { both_sides = false; shift = 1; }
  void setScale(double sx, double sy) { scale.x = sx; scale.y = sy; }
  void setRadius(double rr) { rx = ry = rr; }
  // §10.1 — locus ELÍPTICO: `r` era un solo radio, así que un struct solo se podía
  // colocar sobre un arco circular. Misma carencia que tenía `arc` (§4.5).
  void setRadii(double rrx, double rry) { rx = rrx; ry = rry; }
  void setAngles(double x, double y) { ai = x; af = y; }
  void setPoint(point q1) {  pos = q1; }
  void setShift(double p) {  shift = p; }
  void setBothSides(bool both=true) { both_sides = both; }
  // Ángulos PARAMÉTRICOS donde va una instancia (§10.1, `at=`). Si la lista no está
  // vacía manda ella y NO se dibuja el locus: el arco ya está trazado en otro lado
  // (mismo trato que el locus de path, que tampoco dibuja el path).
  void setStops(const std::vector<double> &a) { stops = a; }
  void draw(Display &) override;
private:
  void draw_side(Display &g, bool side);
  void place_at(Display &g, double ang, double dir);
  point scale;
  double rx, ry;
  double ai, af;
  point pos;
  double shift;
  bool both_sides;
  std::vector<double> stops;
};


/** 
   A path structure user is displayed over every point of the path.
*/
class StructurePath : public StructureUser {
public:
  void setPath(Path p) { path = std::move(p); }
  void setScale(double s) { scale = s; }
  // Si es true, cada instancia se rota para alinearse con la tangente local del
  // path (marker_orient="auto", spec §10.1). Por default no rota (marcador
  // "derecho", correcto para dispersión).
  void setOrient(bool o) { orient = o; }

  void draw(Display &) override;
private:
  Path path;
  // Lado de la caja unitaria de la struct, en unidades de mundo del espacio
  // donde se coloca. El front-end V1 lo usa para traducir su semántica
  // "caja = min(canvas)" a unidades de mundo (min de la ventana).
  double scale = 1;
  bool orient = false;
};

/**
 The main drawing is in this structure.
*/
class MetaGrafica : public Structure {
public:
  MetaGrafica();
  ~MetaGrafica();

  void draw(Display &);

  // Invariante de destrucción: cada StructureUser en `prlist` (heredado de
  // Structure) apunta con un puntero crudo a una Structure de este mapa y llama
  // structure->decUses() al morir. Como `prlist` vive en la base y se destruye
  // DESPUÉS que este mapa, ~MetaGrafica() vacía `prlist` explícitamente antes de
  // que el mapa libere las Structure (ver src/structure.cpp). No quitar ese clear().
  std::map<std::string, std::unique_ptr<Structure>> structure_map;

  int setName(std::string n) { name = n; return 0; }

  Structure* getStructure(std::string name) {
    return Structure::getStructure(name, structure_map);
  }

  void setDimension(double x, double y) {
    dcmx = x;
    dcmy = y;
    canvasSet = true;
    if (!windowSet && x > 0 && y > 0) { wwdx = x; wwdy = y; }   // sin ventana: centímetros
  }

  void getDimension(double &x, double &y) {
    x = dcmx;
    y = dcmy;
  }

  /// Ventana de mundo del documento (WW / world_window, §3.1).
  void setWindow(double x0, double y0, double dx, double dy) {
    wwx = x0; wwy = y0; wwdx = dx; wwdy = dy;
    windowSet = true;
    if (!canvasSet) {                      // sin lienzo: el de su proporción, lado mayor kLadoOmision
      const double u = kLadoOmision / std::max(dx, dy);
      dcmx = dx * u; dcmy = dy * u;
    }
  }
  
  void setDepth(int d) { maxDepth = d; }
  int getDepth() { return maxDepth; }

  void setFontSize(double d) { fontsize = d; }
//  int getFontSize() { return fontsize; }

  /// stretch=true: marco de datos (§13.7), escala por-eje. Se propaga al
  /// Display en draw(). Default false = isométrico *meet*.
  void setStretch(bool b) {
    stretch = b;
    if (b && !canvasSet) dcmx = dcmy = kLadoOmision;   // estirada, su proporción no dice nada
  }
  bool getStretch() const { return stretch; }
  void getWindow(double &x, double &y, double &dx, double &dy) const {
    x = wwx; y = wwy; dx = wwdx; dy = wwdy;
  }

private:
  /// Profundidad maxima de recursion
  int maxDepth;
  /// Dimensiones físicas en cm
  double dcmx, dcmy;
  /// Ventana de mundo. Sin `world_window` es el lienzo en centímetros; sin lienzo tampoco,
  /// el cuadrado unitario.
  bool windowSet = false;
  bool canvasSet = false;
  static constexpr double kLadoOmision = 10;   // cm; el de Display sin display_size
  double wwx = 0, wwy = 0, wwdx = 1, wwdy = 1;
  /// Marco de datos (§13.7): escala por-eje en vez de meet. Default false.
  bool stretch = false;
  /// Font size in points
  double fontsize;
};

#endif
