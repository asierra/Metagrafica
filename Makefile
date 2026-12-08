#CXX = g++
CXX = clang++
CXXFLAGS = -g -std=c++14 -ffunction-sections -fdata-sections
LIBS = -lm -Wmultichar
# Descartar secciones muertas: GNU ld y el de MinGW usan --gc-sections; el de
# Apple NO lo conoce y aborta el enlace («ld: unknown options: --gc-sections»),
# ahí se llama -dead_strip. Lo destapó la primera corrida de CI en macOS: el
# proyecto nunca se había compilado en un Mac.
ifeq ($(shell uname -s),Darwin)
  GC_SECTIONS = -Wl,-dead_strip
else
  GC_SECTIONS = -Wl,--gc-sections
endif
LDFLAGS = -g -Wpedantic $(GC_SECTIONS)
# -D_USE_MATH_DEFINES: M_PI y compañía NO son de C++ estándar. glibc las da
# siempre, pero MinGW solo si la macro está definida ANTES de <cmath> — por eso
# va en la línea de compilación y no en un header. Sin ella el build cruzado a
# Windows muere en matrix.h:23. Inocua fuera de Windows.
CPPFLAGS = -I./include -I./third_party/libharu/include -fno-rtti -fno-exceptions -Wpedantic -Wall -Wsuggest-override -O3 -D_USE_MATH_DEFINES -DMG_LIBDIR='"$(LIBDIR)"'
# -Wno-deprecated-declarations: libharu es código VENDORIZADO que no mantenemos,
# y en clang/macOS suelta 11 avisos de `sprintf` por compilación. Callarlos no es
# relajar el estándar de «compilación limpia» —ese es para el código propio—:
# es que 11 líneas de ruido ajeno tapan un aviso nuestro cuando aparezca.
HARU_CFLAGS = -O2 -ffunction-sections -fdata-sections -Wno-deprecated-declarations -I$(HARUDIR)/include

# --- Compilación cruzada a Windows (MinGW) -----------------------------------
# Windows es el hueco que más usuarios cuesta: no hay compilador de sistema, así
# que lo que se reparte es un .exe ya hecho. Se cruza desde Linux con MinGW-w64,
# que es como se armó también la versión de 1999:
#
#   make CROSS=x86_64-w64-mingw32          # → bin/mg.exe (64 bits)
#   make CROSS=i686-w64-mingw32            # → bin/mg.exe (32 bits)
#
# Necesita el toolchain y zlib para MinGW (en Debian/Ubuntu: mingw-w64 y
# libz-mingw-w64-dev). Se enlaza ESTÁTICO a propósito: el .exe tiene que correr
# recién descomprimido, sin DLLs de gcc al lado ni instalador.
#
# ⚠️ La biblioteca de `include` (§15) no puede vivir en una ruta horneada como en
# Unix: en Windows el reparto es un .zip que se descomprime donde sea. El binario
# busca además `lib\` JUNTO AL .exe (parserv3.cpp, exeDir), así que el .zip lleva
# mg.exe y lib/ al mismo nivel y funciona sin instalar nada.
CROSS ?=
EXE   =
ifneq ($(CROSS),)
  CXX = $(CROSS)-g++
  CC  = $(CROSS)-gcc
  AR  = $(CROSS)-ar
  EXE = .exe
  # Los objetos del cruce van a SU PROPIO directorio. Si comparten obj/ con el
  # build nativo, `make` no los reconstruye —tienen fecha más nueva que el
  # fuente— y el enlace muere con «undefined reference» a símbolos que sí están:
  # son objetos ELF que el ld de MinGW no puede leer. Pasa en cuanto alternas
  # `make` y `make CROSS=…`, y el mensaje no dice nada de eso.
  OBJDIR = obj-win
  # -s (strip): el .exe se DESCARGA, no se depura. Sin esto son 15 MB de
  # símbolos que nadie va a leer.
  LDFLAGS += -static -static-libgcc -static-libstdc++ -s
endif

SHELL = /bin/sh
PREFIX = /usr/local
MANPREFIX ?= ${PREFIX}/share/man
# Datos de la herramienta bajo un solo árbol: la biblioteca §15 y los ejemplos, que
# se instalan JUNTOS para que el `include "../lib/x.mg"` de un ejemplo resuelva igual
# instalado (examples/../lib) que en el árbol de fuentes — por eso NO van bajo share/doc.
DATADIR = $(PREFIX)/share/metagrafica
# Biblioteca de .mg incluibles (§15): `include "x.mg"` la busca DESPUÉS de lo local.
# La ruta se hornea en el binario vía -DMG_LIBDIR (CPPFLAGS). Overridable para probar.
LIBDIR = $(DATADIR)/lib
# Documentación legible: referencia (es/en), galería y el ensayo. Solo lectura; nada
# de esto lo consume el compilador (bitácora y plans/ son de mantenedor, NO se instalan).
DOCDIR = $(PREFIX)/share/doc/metagrafica

SRCDIR = src
INCDIR = include
OBJDIR ?= obj
BINDIR = bin
MANDIR = man

HARUDIR = third_party/libharu
HARU_SRCS = $(wildcard $(HARUDIR)/src/*.c)
HARU_OBJS = $(patsubst $(HARUDIR)/src/%.c, $(OBJDIR)/haru/%.o, $(HARU_SRCS))
HARU_LIB = $(OBJDIR)/haru/libharu.a

SRCS = $(addprefix $(SRCDIR)/, Display.cpp EPSDisplay.cpp PDFDisplay.cpp SVGDisplay.cpp main.cpp structure.cpp matrix.cpp \
	primitives.cpp text.cpp text_parser.cpp splines.cpp)

OBJS = $(patsubst $(SRCDIR)/%.cpp, $(OBJDIR)/%.o, $(SRCS))

# La página de manual necesita `pandoc`, que es una dependencia de DOCUMENTACIÓN y no
# del compilador. Si está, `make` la genera como siempre; si no, produce el binario y
# avisa, en vez de fallar. Motivo: quien llega nuevo quiere `bin/mg`, y un `make` que
# se detiene por una herramienta que no va a usar es el primer obstáculo que se lleva
# por delante su interés (y en Windows/macOS pandoc es un instalador aparte).
PANDOC := $(shell command -v pandoc 2>/dev/null)

ifeq ($(PANDOC),)
all: $(BINDIR)/mg$(EXE)
	@echo "aviso: pandoc no encontrado; no se generó $(MANDIR)/mg.1 (el binario sí está en $(BINDIR)/mg)"
else
all: $(BINDIR)/mg$(EXE) $(MANDIR)/mg.1
endif

$(MANDIR)/mg.1: $(MANDIR)/mg.1.md
	pandoc $< -s -t man -o $@

$(MANDIR)/mg.1.pdf: $(MANDIR)/mg.1.md
	pandoc $< -s -t pdf -o $@

# Lexer V3: src/lexer.l -> src/lexv3.cpp. El generado VA EN GIT para que compilar no
# exija flex. Sin flex, si lexer.l parece más nuevo (un clon puede escribir los dos con
# horas que no respetan el orden), se usa el generado con un aviso en vez de abortar:
# quien de verdad editó lexer.l lo verá, y quien solo clonó no se queda sin binario.
FLEX := $(shell command -v flex 2>/dev/null)
$(SRCDIR)/lexv3.cpp: $(SRCDIR)/lexer.l
ifeq ($(FLEX),)
	@echo "aviso: flex no encontrado; uso el $@ del repositorio (si editaste $<, instala flex)"
	@touch $@
else
	flex -o $@ $<
endif

# -MMD -MP: el compilador escribe obj/X.d con los headers de los que depende X.cpp,
# y esos .d se incluyen abajo. Sin esto la regla no tenía NINGUNA dependencia de
# header, así que tocar include/ no recompilaba nada: es lo que ya había pasado con
# version.h (parcheado a mano solo en el enlace de bin/mg, ver abajo) y volvió a
# morder el 2026-07-20 al regenerar las fuentes vendorizadas —los tres backends
# siguieron con la fuente vieja y el golden pasaba midiendo un binario rancio—.
# -MP añade targets falsos para que borrar un header no rompa el build.
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	$(CXX) -c $(CXXFLAGS) $(CPPFLAGS) -MMD -MP $< -o $@

$(OBJDIR)/haru/%.o: $(HARUDIR)/src/%.c | $(OBJDIR)/haru
	$(CC) -c $(HARU_CFLAGS) $< -o $@

$(HARU_LIB): $(HARU_OBJS)
	$(AR) rcs $@ $(HARU_OBJS)

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(OBJDIR)/haru:
	mkdir -p $(OBJDIR)/haru

$(BINDIR):
	mkdir -p $(BINDIR)

# --- Cutover (§22.6): bin/mg ES el compilador V3 -----------------------------
# main.cpp es el entry point V3 (parserv3.h: buildFromSource/g_baseDir/g_flags).
# Objetos del motor reutilizados por el parser V3 (incluye PDF/haru para paridad
# de backends con el V1). El front-end V1 se BORRÓ del árbol el 2026-07-27, ya
# cerrado el traductor; sigue completo en la rama v1-legacy.
V3_ENGINE_OBJS = $(addprefix $(OBJDIR)/, Display.o EPSDisplay.o SVGDisplay.o PDFDisplay.o structure.o \
	matrix.o primitives.o text.o text_parser.o splines.o)

# La ruta de la biblioteca (-DMG_LIBDIR) se HORNEA al compilar, así que el binario tiene
# que rehacerse cuando cambia LIBDIR. Sin esto, `make && make install PREFIX=~/.local`
# instalaba un binario que buscaba `include` en /usr/local: en una máquina sin una
# instalación previa ahí, `include "satellite.mg"` fallaba (ensayo de revisor,
# 2026-12-08). El sello guarda la ruta y solo se reescribe si cambia, para no relinkar
# en cada `make`.
LIBDIR_STAMP = $(OBJDIR)/libdir.stamp
$(LIBDIR_STAMP): FORCE | $(OBJDIR)
	@echo '$(LIBDIR)' | cmp -s - $@ || echo '$(LIBDIR)' > $@
.PHONY: FORCE
FORCE:

# main.cpp, lexv3.cpp y parserv3.cpp se compilan DIRECTO en este enlace (no pasan por
# obj/*.o), así que sus headers tienen que estar aquí: no hay un obj/main.o al que
# colgarle dependencias. Faltaba version.h → cambiar la versión no recompilaba nada
# y `mg -v` seguía mintiendo hasta un `make clean` (bug encontrado 2026-07-16).
$(BINDIR)/mg$(EXE): $(SRCDIR)/main.cpp $(SRCDIR)/lexv3.cpp $(SRCDIR)/parserv3.cpp $(V3_ENGINE_OBJS) $(HARU_LIB) \
              $(INCDIR)/ast.h $(INCDIR)/tokens.h $(INCDIR)/parserv3.h $(INCDIR)/version.h \
              $(INCDIR)/structures.h $(INCDIR)/EPSDisplay.h $(INCDIR)/PDFDisplay.h $(INCDIR)/SVGDisplay.h \
              $(LIBDIR_STAMP) | $(BINDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(SRCDIR)/main.cpp $(SRCDIR)/lexv3.cpp $(SRCDIR)/parserv3.cpp $(V3_ENGINE_OBJS) -o $@ -L$(OBJDIR)/haru -lharu $(LDFLAGS) $(LIBS) -lz

# Alias histórico: v3test == mg (mismo compilador V3).
v3test: $(BINDIR)/mg$(EXE) | $(BINDIR)
	cp -f $(BINDIR)/mg$(EXE) $(BINDIR)/v3test$(EXE)

# Sin pandoc no hay man/mg.1, e `install` lo exigía (Error 127) aunque `make` lo trata
# como opcional: se instala todo lo demás y se avisa.
ifeq ($(PANDOC),)
INSTALL_MAN = @echo "aviso: pandoc no encontrado; se instala todo salvo la página de manual"
else
INSTALL_MAN = install -d ${MANPREFIX}/man1 && install -m 644 $(MANDIR)/mg.1 ${MANPREFIX}/man1/
install: $(MANDIR)/mg.1
endif

install: $(BINDIR)/mg$(EXE)
	install -d $(PREFIX)/bin
	install -m 755 $(BINDIR)/mg $(PREFIX)/bin
	$(INSTALL_MAN)
	install -d $(LIBDIR)
	install -m 644 lib/*.mg $(LIBDIR)
	install -d $(DATADIR)/examples
	install -m 644 examples/*.mg $(DATADIR)/examples
	# El skill del agente va bajo $(DATADIR), hermano de examples/ y lib/, porque es
	# material que se COPIA a otro proyecto (a su .claude/skills/), no doc que se lee.
	install -d $(DATADIR)/skills/figuras-mg/references
	install -m 644 skills/figuras-mg/SKILL.md $(DATADIR)/skills/figuras-mg
	install -m 644 skills/figuras-mg/references/*.md $(DATADIR)/skills/figuras-mg/references
	install -d $(DOCDIR) $(DOCDIR)/img
	install -m 644 docs/referencia.md docs/reference.md docs/calcular_en_vez_de_medir.md $(DOCDIR)
	install -m 644 docs/galeria.html docs/gallery.html $(DOCDIR)
	install -m 644 docs/img/*.svg $(DOCDIR)/img

uninstall:
	rm $(PREFIX)/bin/mg
	rm -f ${MANPREFIX}/man1/mg.1
	rm -f $(LIBDIR)/*.mg
	-rmdir $(LIBDIR)
	rm -f $(DATADIR)/examples/*.mg
	-rmdir $(DATADIR)/examples
	rm -f $(DATADIR)/skills/figuras-mg/references/*.md $(DATADIR)/skills/figuras-mg/SKILL.md
	-rmdir $(DATADIR)/skills/figuras-mg/references
	-rmdir $(DATADIR)/skills/figuras-mg
	-rmdir $(DATADIR)/skills
	-rmdir $(DATADIR)
	rm -f $(DOCDIR)/img/*.svg $(DOCDIR)/referencia.md $(DOCDIR)/reference.md \
	      $(DOCDIR)/calcular_en_vez_de_medir.md $(DOCDIR)/galeria.html $(DOCDIR)/gallery.html
	-rmdir $(DOCDIR)/img
	-rmdir $(DOCDIR)

# NO borra src/lexv3.cpp: está en git, y borrarlo dejaba el árbol sucio y sin forma de
# recompilar a quien no tiene flex. Para regenerarlo: `touch src/lexer.l && make`.
clean:
	rm -rf obj obj-win $(BINDIR) $(MANDIR)/mg.1
# Dependencias de headers: AUTOMÁTICAS (los obj/*.d que genera -MMD, ver arriba).
# Sustituyen a la lista que mantenía `makedepend` aquí abajo, que se había podrido:
# decía que EPSDisplay.o depende de font_cmmi.h y NO de font_lmmath_eps.h, que es
# posterior. Una lista de dependencias a mano solo es correcta el día que se genera.
-include $(OBJS:.o=.d)