# engine2d - build with:  make        run with:  make run
#
# Every .c file under src/ is compiled to build/<same path>.o and then all
# objects are linked into one program. -MMD makes the compiler write .d files
# listing the headers each .c uses, so editing a header rebuilds what needs it.

CC      ?= cc
# SDL2: use the system's dev package if installed (libsdl2-dev). Otherwise
# use the headers bundled in vendor/SDL2 and link straight to the SDL2
# runtime library, which most Linux desktops already have. No root needed.
ifeq ($(shell pkg-config --exists sdl2 && echo yes),yes)
  SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2)
  SDL_LIBS   ?= $(shell pkg-config --libs sdl2)
else
  SDL_CFLAGS ?= -Ivendor/SDL2/include -Ivendor/SDL2/include/SDL2 -D_REENTRANT
  SDL_LIBS   ?= -l:libSDL2-2.0.so.0
endif

CFLAGS  += -std=c99 -Wall -Wextra -g -O0 -Isrc -Ivendor $(SDL_CFLAGS)
LDLIBS  += $(SDL_LIBS) -lGL -lm

SRC := $(wildcard src/engine/*.c) $(wildcard src/game/*.c)
OBJ := $(SRC:src/%.c=build/%.o)
BIN := build/rpg

.PHONY: all run assets clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDLIBS)

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Run from the project folder so "assets/..." paths resolve.
run: $(BIN)
	./$(BIN)

assets:
	python3 tools/make_assets.py

clean:
	rm -rf build

-include $(OBJ:.o=.d)
