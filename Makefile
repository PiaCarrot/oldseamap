DESTDIR =
PREFIX = /usr/local

polishedmap = oldseamap
polishedmapd = oldseamapd

CXX ?= g++
LD = $(CXX)
RM = rm -rf

srcdir = src
resdir = res
tmpdir = tmp
debugdir = tmp/debug
bindir = bin

fltk-config = $(bindir)/fltk-config

# Optional workspace-local XPM package; normal installations use pkg-config.
XPM_CFLAGS := $(shell pkg-config --cflags xpm 2>/dev/null)
XPM_LIBS := $(shell pkg-config --libs xpm 2>/dev/null)
ifeq ($(strip $(XPM_LIBS)),)
ifneq ($(wildcard lib/deps/usr/lib/x86_64-linux-gnu/libXpm.a),)
XPM_CFLAGS := -Ilib/deps/usr/include
XPM_LIBS := lib/deps/usr/lib/x86_64-linux-gnu/libXpm.a
endif
endif

CXXFLAGS := $(XPM_CFLAGS) -std=c++17 -I$(srcdir) -I$(resdir) $(shell $(fltk-config) --use-images --cxxflags) $(CXXFLAGS)
LDFLAGS := $(XPM_LIBS) $(shell $(fltk-config) --use-images --ldstaticflags) $(LDFLAGS)

RELEASEFLAGS = -DNDEBUG -O3 -flto
DEBUGFLAGS = -DDEBUG -D_DEBUG -O0 -g -ggdb3 -Wall -Wextra -pedantic -Wno-unknown-pragmas -Wno-sign-compare -Wno-unused-parameter

COMMON = $(wildcard $(srcdir)/*.h) $(wildcard $(resdir)/*.xpm) $(resdir)/help.html
SOURCES = $(wildcard $(srcdir)/*.cpp)
OBJECTS = $(SOURCES:$(srcdir)/%.cpp=$(tmpdir)/%.o)
DEBUGOBJECTS = $(SOURCES:$(srcdir)/%.cpp=$(debugdir)/%.o)
TARGET = $(bindir)/$(polishedmap)
DEBUGTARGET = $(bindir)/$(polishedmapd)
DESKTOP = "$(DESTDIR)$(PREFIX)/share/applications/oldseamap.desktop"

.PHONY: all $(polishedmap) $(polishedmapd) release debug clean install uninstall

.SUFFIXES: .o .cpp

all: $(polishedmap)

$(polishedmap): release
$(polishedmapd): debug

release: CXXFLAGS := $(RELEASEFLAGS) $(CXXFLAGS)
release: $(TARGET)

debug: CXXFLAGS := $(DEBUGFLAGS) $(CXXFLAGS)
debug: $(DEBUGTARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(@D)
	$(LD) -o $@ $^ $(CXXFLAGS) $(LDFLAGS)

$(DEBUGTARGET): $(DEBUGOBJECTS)
	@mkdir -p $(@D)
	$(LD) -o $@ $^ $(CXXFLAGS) $(LDFLAGS)

$(tmpdir)/%.o: $(srcdir)/%.cpp $(COMMON)
	@mkdir -p $(@D)
	$(CXX) -c $(CXXFLAGS) -o $@ $<

$(debugdir)/%.o: $(srcdir)/%.cpp $(COMMON)
	@mkdir -p $(@D)
	$(CXX) -c $(CXXFLAGS) -o $@ $<

clean:
	$(RM) $(TARGET) $(DEBUGTARGET) $(OBJECTS) $(DEBUGOBJECTS)

install: release
	mkdir -p "$(DESTDIR)$(PREFIX)/bin"
	cp $(TARGET) "$(DESTDIR)$(PREFIX)/bin/$(polishedmap)"
	mkdir -p "$(DESTDIR)$(PREFIX)/share/pixmaps"
	cp $(resdir)/app.xpm "$(DESTDIR)$(PREFIX)/share/pixmaps/oldseamap48.xpm"
	cp $(resdir)/app-icon.xpm "$(DESTDIR)$(PREFIX)/share/pixmaps/oldseamap16.xpm"
	mkdir -p "$(DESTDIR)$(PREFIX)/share/applications"
	echo "[Desktop Entry]" > "$(DESKTOP)"
	echo "Name=oldseamap" >> "$(DESKTOP)"
	echo "Comment=Edit pokecrystal maps and tilesets" >> "$(DESKTOP)"
	echo "Icon=$(PREFIX)/share/pixmaps/oldseamap48.xpm" >> "$(DESKTOP)"
	echo "Exec=$(PREFIX)/bin/$(polishedmap)" >> "$(DESKTOP)"
	echo "Type=Application" >> "$(DESKTOP)"
	echo "Terminal=false" >> "$(DESKTOP)"

uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/bin/$(polishedmap)"
	rm -f "$(DESTDIR)$(PREFIX)/share/pixmaps/oldseamap48.xpm"
	rm -f "$(DESTDIR)$(PREFIX)/share/pixmaps/oldseamap16.xpm"
	rm -f "$(DESKTOP)"

# Tests never save into the game checkout.
PROJECT ?= ../IslandWalker
.PHONY: test test-ui
test:
	@mkdir -p $(bindir)
	$(CXX) -std=c++17 -Isrc tests/island-project-test.cpp src/island-project.cpp -o $(bindir)/island-project-test
	$(bindir)/island-project-test "$(PROJECT)"

test-ui: debug
	$(CXX) $(CXXFLAGS) tests/editor-test.cpp $(filter-out $(debugdir)/main.o,$(DEBUGOBJECTS)) $(LDFLAGS) -o $(bindir)/editor-test
	$(bindir)/editor-test "$(abspath $(PROJECT))"

.PHONY: test-weather
test-weather:
	@mkdir -p $(bindir)
	$(CXX) -std=c++17 -O2 -Isrc tests/weather-test.cpp src/weather-simulation.cpp -o $(bindir)/weather-test
	$(bindir)/weather-test "$(PROJECT)"

.PHONY: test-items
test-items: debug
	$(CXX) $(CXXFLAGS) tests/item-balls-test.cpp $(filter-out $(debugdir)/main.o,$(DEBUGOBJECTS)) $(LDFLAGS) -o $(bindir)/item-balls-test
	$(bindir)/item-balls-test "$(abspath $(PROJECT))"
