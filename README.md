# engine2d - feat

A small 2D game engine in C99, built on **SDL2** for the window, input and
OpenGL context, and **OpenGL 3.3** for drawing. It comes with **Mossbrook**,
a tiny top-down RPG demo.

The goal is to learn how engines work, so the code favours clarity over
cleverness, and every file explains itself in comments.

## Build and run

```sh
make run      # build and start the game
```

No root is needed. The SDL2 headers are bundled in `vendor/SDL2`, and the game
links against the SDL2 runtime that Debian/Ubuntu desktops already ship
(`libSDL2-2.0.so.0`). If `libsdl2-dev` is installed, the Makefile uses that
instead.

Other targets: `make` (build only), `make clean`, and `make assets`, which
regenerates the placeholder art.

**Controls:** WASD or the arrow keys to move · Space, Enter, E or Z to talk and
advance text · F1 debug view · F11 fullscreen · Esc quit

## Project layout

```
src/engine/       the reusable engine (knows nothing about RPGs)
  engine.c/.h       window, OpenGL context, main loop (fixed timestep)
  input.c/.h        keyboard: held / pressed / released
  renderer.c/.h     shaders, sprite batching, camera, virtual resolution
  texture.c/.h      load PNGs onto the GPU (via stb_image)
  font.c/.h         8x8 bitmap text
  tilemap.c/.h      tile grids from ASCII maps, tile collision
  sprite.c/.h       spritesheets and frame animation
  camera.c/.h       follow a target, clamp to the world
  vmath.h           Vec2, Rect, Color, AABB overlap
  gl.h              the single place OpenGL is included
src/game/main.c   the RPG: map, player, NPCs, dialogue
assets/           tileset.png, characters.png (generated placeholders)
tools/            make_assets.py, the placeholder art generator
vendor/           stb_image.h, font8x8_basic.h (public domain)
```

## Suggested reading order

1. **`engine.h` and `engine.c`**: the main loop. Understand the fixed-timestep
   accumulator before anything else.
2. **`src/game/main.c`**: see how a game uses the engine through 4 callbacks.
3. **`input.c`**: the "pressed this update" trick.
4. **`renderer.c`**: the core of the engine: shaders, vertex buffers,
   batching and the orthographic projection matrix.
5. **`tilemap.c`**: culling, and how tile collision works.
6. `texture.c`, `font.c`, `sprite.c` and `camera.c`: short and self-contained.

## Concepts you will meet

| Concept | Where |
|---|---|
| Game loop, fixed timestep | `engine.c` |
| Edge-triggered input | `input.c` |
| Shaders, VBO/VAO/EBO | `renderer.c` |
| Sprite batching (fewer draw calls) | `renderer.c`, check the F1 overlay |
| Virtual resolution, integer scaling | `renderer_begin()` |
| Orthographic camera | `upload_projection()`, `camera.c` |
| Tilemaps, culling | `tilemap.c` |
| AABB collision, axis-separated response | `move_entity()` in `main.c` |
| Feet hitboxes | `hitbox()` in `main.c` |
| Y-sorting (painter's algorithm) | `game_draw()` in `main.c` |
| Game state machine | `GameMode` in `main.c` |
| Spritesheet animation | `sprite.c`, `draw_entity()` |

## Exercises (roughly easiest first)

1. Change the map, add an NPC, or write new dialogue in `main.c`.
2. Draw your own `tileset.png` or `characters.png`, keeping the same grid layout.
3. Make the player run while Shift is held.
4. Add a second tile layer, so trees and flowers sit on top of grass and
   paths without being baked into the tile.
5. Make doors work: walking into a `D` loads a different map (an interior).
6. Load maps from text files instead of C strings.
7. Add sound with `SDL_OpenAudioDevice`, or pull in SDL_mixer.
8. Add an inventory or menu as a new `GameMode`.
9. Interpolate rendering between fixed updates, for smoothness on 144 Hz screens.
10. Port `gl.h` to use the glad loader, so the engine builds on Windows.

## Notes

- Only Linux is supported for now. `gl.h` relies on Mesa exporting modern GL
  functions. See the comment there for what Windows or macOS would need.
- Run the game from the project folder (`make run` does this), so that
  `assets/...` paths resolve.
