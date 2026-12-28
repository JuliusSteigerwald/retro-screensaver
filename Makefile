CXX ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra
CPPFLAGS += $(shell pkg-config --cflags sdl2 libpng x11 xrandr) -MMD -MP
LDLIBS_SDL := $(shell pkg-config --libs sdl2 libpng) -lGL
LDLIBS_X11 := $(shell pkg-config --libs x11 xrandr libpng) -lGL

ALL_SRC := $(wildcard src/*.cpp)
SDL_SRC := $(filter-out src/xmain.cpp,$(ALL_SRC))
X11_SRC := $(filter-out src/main.cpp,$(ALL_SRC))

SDL_OBJ := $(SDL_SRC:.cpp=.o)
DEP := $(SDL_OBJ:.o=.d)

BIN := screensaver
HACK_BIN := maze-xscreensaver

all: $(BIN) $(HACK_BIN)

$(BIN): $(SDL_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(SDL_OBJ) $(LDLIBS_SDL)

# The hack links no SDL: App and everything below it is toolkit-agnostic.
# Sources are compiled directly (no shared objects with the SDL binary).
$(HACK_BIN): $(X11_SRC)
	$(CXX) $(CXXFLAGS) $(filter-out -MMD -MP,$(CPPFLAGS)) -o $@ $(X11_SRC) $(LDLIBS_X11)

clean:
	rm -f $(SDL_OBJ) $(DEP) $(BIN) $(HACK_BIN)

-include $(DEP)

.PHONY: all clean
