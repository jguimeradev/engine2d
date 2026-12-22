# Understanding engine2d: a study guide

Dec 22, 2026

## The route

Read the engine in small stops, keep the hardest file for last, and change one thing at every stop. The whole engine is about 1,130 lines including comments, and only `renderer.c` is difficult.

1. Learn the seven C ideas below. Write the warm-up program yourself.
2. Learn the eight game ideas. No code needed yet.
3. Study the picture of one frame until you can redraw it on paper.
4. Walk the seven stops in order. At each one: read, answer the question, run the experiment, undo it, then do its two exercises.
5. Test yourself with the questions at the end.

Move on when you can explain a file without looking at it, not when you have finished reading it.

You do not need C++, 3D maths or any OpenGL before you start.

**Set up a safe playground first.** You will break things on purpose, so work on a separate branch:

```bash
cd ~/engine2d
git switch -c study    # a branch only for experiments
make run               # check that it works before you change anything
git restore src        # undo every experiment and start clean
```

## C you need first

Seven ideas cover most of the engine. Memory is the part that feels newest: JavaScript hides pointers from you, and both JavaScript and Go clean up memory for you.

| Idea | In plain words | Where you will meet it |
| --- | --- | --- |
| Whole and decimal division | `1 / 60` is 0, because both numbers are whole. `1.0f / 60.0f` is 0.0167. | `FIXED_DT` in `engine.c` |
| Structs | A bundle of named values, like an object with fixed fields. Passing one to a function makes a copy. | `Vec2` and `Rect` in `vmath.h` |
| Pointers | The address of a value. A function needs the address to change the original. `p->x` reads a field through a pointer. | `animation_update()` in `sprite.c` |
| Arrays and strings | Values side by side in memory. C does not store the length or check the limits. A string ends with a hidden 0. | `keys_now` in `input.c` |
| A grid in one array | Cell (x, y) lives at `y * width + x`. In a map 40 wide, cell (3, 2) is number 83. | `tilemap.c` |
| `malloc` and `free` | You ask for memory and you must give it back. Nothing cleans up for you. | `tilemap_load_ascii()` and `tilemap_free()` |
| Headers and `static` | The `.h` file says what a module offers, the `.c` file hides how. `static` keeps a name private to its file. | Every `.h` and `.c` pair |

### Warm-up program

Type this yourself instead of pasting it, and guess the output before you run it.

```c
#include <stdio.h>

typedef struct { float x, y; } Vec2;

void move_copy(Vec2 p)  { p.x += 10; }    /* changes a copy       */
void move_real(Vec2 *p) { p->x += 10; }   /* changes the original */

int main(void)
{
    Vec2 hero = { 0, 0 };
    move_copy(hero);   printf("%.0f\n", hero.x);   /* 0  */
    move_real(&hero);  printf("%.0f\n", hero.x);   /* 10 */
    printf("%d %f\n", 1 / 60, 1.0f / 60.0f);       /* 0 0.016667 */
    return 0;
}
```

Build and run it with `cc -std=c99 -Wall -Wextra warmup.c -o warmup && ./warmup`.

Then write these three from an empty file. If you can, you are ready for the engine:

- [ ] `Vec2 add(Vec2 a, Vec2 b)`, then compare yours with `vec2_add` in `vmath.h`
- [ ] A 5 × 4 grid made with `malloc`, where each cell holds its own number (0 to 19), printed as 4 rows and then freed
- [ ] `int count_char(const char *text, char c)`, which stops at the hidden 0. `count_char("engine2d", 'e')` gives 2

### Learn these when you meet them

| Idea | In plain words | Where |
| --- | --- | --- |
| Function pointers | A function stored in a variable, like a JavaScript callback | `GameDesc` in `engine.h` |
| `const` | A promise not to change something | Most function parameters |
| Named initialisers | `{ .title = "..." }` fills struct fields by name | `main()` in `main.c` |
| Bits | `(row_bits >> x) & 1` reads one bit, here one pixel of a letter | `font_init()` in `font.c` |
| `offsetof` and `void *` | How many bytes into a struct a field sits | `renderer_init()` in `renderer.c` |

You can ignore threads and complex macros. The engine’s own code does not use them.

## Game ideas you need first

A game is a program that redraws a picture many times per second and changes a few numbers in between. These eight ideas explain how engine2d does it.

| Idea | In plain words | In engine2d |
| --- | --- | --- |
| Game loop | Read keys, update, draw, repeat until the player quits | `engine_run()` in `engine.c` |
| Delta time (`dt`) | Speeds are per second, so each update moves speed × `dt` | 70 px/s × 1/60 s = 1.17 px per update |
| Fixed timestep | The game always advances in equal steps, however fast the screen is | 60 updates per second on every computer |
| World and screen | Screen position = world position − camera position. Y grows downwards. | Player at x = 336, camera at 184, so he is drawn at 152 |
| Virtual resolution | You draw on a small canvas and the engine enlarges it by a whole number | 320 × 180, shown 4 times bigger at 1280 × 720 |
| Sprites and tiles | Small pictures cut out of one big image. A map is a grid of tile numbers. | 16 × 16 px tiles, map of 40 × 25 |
| Collision boxes | Two rectangles touch only if they overlap on both x and y | `rect_overlaps()` in `vmath.h` |
| Game state | The game is in one mode at a time, and each mode has its own rules | `MODE_EXPLORE` and `MODE_DIALOGUE` in `main.c` |

### The maths is small

You need adding, subtracting and the length of an arrow, which is Pythagoras: `sqrt(x² + y²)`.

For example, holding Right and Down gives the direction (1, 1). Its length is 1.41, so the player would walk 41% faster on diagonals. `vec2_normalize()` shrinks the arrow back to length 1.

Try it: in `update_player()` in `main.c`, replace `vec2_normalize(input)` with `input` and walk diagonally.

## One frame, from keys to pixels

Everything the engine does happens inside this loop. A slow computer goes round the update loop several times per frame, and a fast one sometimes skips it, so the game runs at the same speed on both.

![One frame of engine2d: measure the time, read the keys, update while there is at least 1/60 s in the jar, then draw the world, draw the interface and show the frame](one-frame.png)

### Follow one key press

Open the code and find each of these functions as you read. This is what happens when you hold D:

1. SDL reports the key, and `input_handle_event()` sets `keys_now[D]` to true.
2. `update_player()` asks `input_key_down()` and builds the direction (1, 0).
3. `move_entity()` moves the player 1.17 px to the right, and undoes it if `is_blocked()` says there is a wall.
4. `camera_follow()` moves the view a little closer to the player.
5. `draw_entity()` picks the walking picture, and `renderer_draw_sprite()` adds its four corners to a list.
6. `flush()` sends the whole list to the graphics card, and `SDL_GL_SwapWindow()` shows it.

The engine never mentions the game. It only calls the four functions the game gave it: `init`, `update`, `draw` and `shutdown`.

## Seven stops through the code

At every stop, read the `.h` file first and the `.c` file second. The header tells you what the module promises, so the code is easier to follow. Guess the result of each experiment before you run it with `make run`.

### Stop 1: the vocabulary (`vmath.h`, `engine.h`) – easy

These two headers contain the words the rest of the code uses: `Vec2`, `Rect`, `Color` and `GameDesc`. Then skim part 4 of `main.c`, “ENGINE CALLBACKS”, to see a game fill in that `GameDesc`.

- **Question:** why does `vec2_add()` return a new `Vec2` instead of changing one of its inputs?
- **Experiment:** in `main.c`, change `PLAYER_SPEED` to `200.0f`. You changed the game without touching the engine.
- **Move on when** you can say what each of the four callbacks is for.

### Stop 2: the heartbeat (`engine.c`) – medium

Read only the `while (running)` loop first and compare it with the picture above. Leave `create_window()` for later: it is mostly setup.

- **Question:** what happens to the time left in the accumulator when it is less than 1/60 s?
- **Experiment A:** set `FIXED_DT` to `(1.0f / 10.0f)`. The player keeps the same speed but moves in 10 visible jumps of 7 px each second.
- **Experiment B:** set it to `(1 / 60)`. The window freezes, because whole-number division gives 0 and the update loop never ends. Stop it with Ctrl+C in the terminal.
- **Move on when** you can explain why experiment B freezes.

### Stop 3: the memory of keys (`input.c`) – easy

Only 26 lines. It keeps two photos of the keyboard, now and one update ago. “Pressed” means down now and up before.

- **Question:** why is `input_end_update()` called after each update and not once per frame?
- **Experiment:** delete the `memcpy` line, stand next to a villager and hold Space. The conversation races through its pages and starts again and again.
- **Challenge:** there is a real bug here. A key pressed and released within one frame is never noticed. Try to fix it before you open the solution.

<details>
<summary>Solution to the lost key press</summary>

Remember the press itself, not only the two photos:

```c
static bool went_down[SDL_NUM_SCANCODES];   /* pressed since the last update */

/* in input_handle_event(), inside the key < SDL_NUM_SCANCODES check: */
if (event->type == SDL_KEYDOWN && !event->key.repeat)
    went_down[key] = true;

/* in input_end_update(), after the memcpy: */
memset(went_down, 0, sizeof went_down);

/* and the question becomes: */
bool input_key_pressed(SDL_Scancode key) { return went_down[key]; }
```

The `if` in `input_handle_event()` now guards two statements, so it needs braces. In a test with 10 instant taps, the original noticed 0 and this version noticed 10.

</details>

### Stop 4: movement that feels good (`sprite.c`, `camera.c`) – easy

An animation is a timer that counts to the next picture. The camera covers about 15% of the remaining distance on each update, so it starts fast and arrives gently.

- **Question:** a sheet has 4 pictures per row. Which column and row is picture number 6?
- **Experiment:** in `game_update()` in `main.c`, change the camera value `10.0f` to `2.0f`. The camera becomes lazy, at about 3% per update.
- **Rebuild it:** delete the body of `camera_follow()` and write it again. Start by centring on the player, then add the map limits, then the smoothing.

### Stop 5: the map (`tilemap.c`) – medium

This file has the engine’s only `malloc` calls, so it is the place to practise memory. Follow `map->tiles` from the moment it is created until it is freed.

- **Question:** the feet box is 10 × 6 px and a tile is 16 × 16. What is the largest number of tiles the feet can touch at once?
- **Experiment:** in `tilemap_draw()`, just before the two `for` loops, add `first_x += 2; last_x -= 2;`. Black strips appear at both sides: the engine only draws the tiles you can see, and now you can see where it stops.
- **Move on when** you can explain `y * map->width + x` to someone else.

### Stop 6: pictures and letters (`texture.c`, `font.c`) – easy to medium

A picture is an array of bytes, 4 per pixel: red, green, blue and alpha (how solid it is). Text is only many small pictures, one per letter.

- **Question:** the letter A is number 65, and the font image has 16 letters per row, each 8 × 8 px. At which pixel does A start?
- **Experiment:** in `texture.c`, change the `GL_TEXTURE_MAG_FILTER` value from `GL_NEAREST` to `GL_LINEAR`. The art becomes blurry and thin lines appear between tiles.

### Stop 7: the renderer (`renderer.c`) – hard

Do not read this file from top to bottom. The setup code comes first and it is the least interesting part. Read it in this order:

1. `Vertex`: what the graphics card knows about one corner.
2. `renderer_draw_sprite()`: turns one rectangle into 4 corners and adds them to a list.
3. `flush()`: sends the list in one go.
4. `upload_projection()`: converts pixels to the card’s own range.
5. `renderer_begin()`: the enlarged canvas and the black borders.
6. The two shaders, then `renderer_init()`.

The matrix in step 4 looks advanced, but with the camera at 0 it only does this for x:

```
result = 2 * x / 320 - 1

x = 0    ->  -1   left edge
x = 160  ->   0   centre
x = 320  ->   1   right edge
```

- **Question:** why does `renderer_draw_sprite()` call `flush()` *before* it changes `R.batch_texture`?
- **Experiment A:** press F1 at the start of the game: about 7 draws. Now add `flush();` after `R.quad_count++;` and look again: about 328. That is what batching saves.
- **Experiment B:** in the fragment shader, replace the `frag_color` line with `"    frag_color = vec4(v_uv, 0.0, 1.0);\n"`. You see the texture coordinates as colours: more red means further right in the image, more green means further down.
- **You are done when** you can say what a batch is and name three things that end one.

## Exercises, without and with SDL

Each stop has two exercises about the same idea. The **terminal** one is plain C and prints text, so you can concentrate on the logic. The **SDL** one opens a window, so you can see that logic move.

Do the terminal one first. The SDL ones use SDL’s own simple drawing instead of OpenGL, and they do not use engine2d: you rebuild small pieces of it yourself.

Write them in their own folder. The names `t1.c` to `t7.c` are terminal, `s1.c` to `s7.c` are SDL:

```bash
mkdir -p ~/engine2d/exercises && cd ~/engine2d/exercises

# terminal
cc -std=c99 -Wall -Wextra t1.c -o t1 -lm && ./t1

# SDL
cc -std=c99 -Wall -Wextra s1.c -o s1 $(pkg-config --cflags --libs sdl2) -lm && ./s1
```

Try for a while before you open a hint. Complete solutions are in [`exercises/solutions/`](../exercises/solutions). Run one with `sh exercises/solutions/run.sh s5` to see the goal without reading its code.

### Stop 1: structs and a first window

- [ ] **Terminal:** write a `Rect` struct and `overlaps(Rect a, Rect b)`.

  Test the box (0, 0, 10, 10) against (5, 5, 10, 10), (10, 0, 10, 10) and (50, 50, 10, 10). Expected: 1, 0, 0. The second pair only shares an edge, so it does not count.
- [ ] **SDL:** open a dark blue window of 640 × 360 that closes with Esc or the X button.

  Type the starter below and explain each block aloud. Every later SDL exercise begins as a copy of this file.

```c
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("s1", SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, 640, 360, 0);
    SDL_Renderer *ren = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (!ren) {
        fprintf(stderr, "window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    bool running = true;
    while (running) {
        /* 1. events */
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = false;
        }

        /* 2. update: nothing yet */

        /* 3. draw */
        SDL_SetRenderDrawColor(ren, 30, 30, 60, 255);
        SDL_RenderClear(ren);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
```

### Stop 2: the time jar

- [ ] **Terminal:** simulate the accumulator with invented frame times.

  Use frames of 0.040, 0.005, 0.008 and 0.030 seconds and steps of 1/60 s. Print how many updates each frame runs. Expected: 2, 0, 1, 1.
- [ ] **SDL:** make a 40 px square cross the window at 200 px per second and bounce at both sides.

  Print how long each crossing takes: 3.00 s. Then let the F key add `SDL_Delay(100)` to every frame, to imitate a slow computer. The movement gets jumpy, but a crossing must still take 3.00 s.

<details>
<summary>Hint for stop 2</summary>

The terminal version is this loop and little else. In SDL, `frame` comes from the clock:

```c
jar += frame;
while (jar >= DT) {
    /* one update */
    jar -= DT;
}

/* SDL: seconds since the last frame */
Uint64 now = SDL_GetPerformanceCounter();
float frame = (float)(now - last) / SDL_GetPerformanceFrequency();
last = now;
```

</details>

### Stop 3: pressed or held

- [ ] **Terminal:** read the string `"..###..#."` as a keyboard, one character per update, where `#` means the key is down.

  Print when the key is pressed and when it is released. Expected: pressed at 2, released at 5, pressed at 7, released at 8.
- [ ] **SDL:** move a square while the arrow keys are held, and change its colour once for each press of Space.

  Hold Space for two seconds. The colour must change only once.

<details>
<summary>Hint for stop 3</summary>

Compare now with before, and copy now into before at the very end of the update:

```c
bool now = (key[i] == '#');
if (now && !before) printf("update %d: pressed\n", i);
before = now;
```

In SDL, do the same with two arrays of `SDL_NUM_SCANCODES` bools, as `input.c` does.

</details>

### Stop 4: a smooth camera

- [ ] **Terminal:** a camera at 0 wants to reach 100. Print its position after each update until less than 1 px is missing.

  With smoothing 10 it starts 15.4, 28.3, 39.3 and arrives after 28 updates. With smoothing 2 it needs 139.
- [ ] **SDL:** build a world 1600 px wide with coloured stripes, seen through a window 640 px wide.

  The camera follows the player smoothly and never shows anything outside the world. Keys 1 and 2 choose smoothing 2 or 10, so you can feel the difference.

<details>
<summary>Hint for stop 4</summary>

Move a fraction of what is missing. When you draw, subtract the camera from every world position:

```c
camera += (goal - camera) * (1 - expf(-smoothing * dt));
screen_x = world_x - camera;
```

The goal is the player’s centre minus half the window, limited to between 0 and 1600 − 640. `expf` needs `#include <math.h>`.

</details>

### Stop 5: a map with walls

- [ ] **Terminal:** make a treasure hunt. Load the map below into memory from `malloc`, and move `@` with the letters w, a, s, d and Enter.

  Walls (`#`) stop you, and reaching `$` wins. Typing `ddssddwwddd` must find the treasure in 11 steps. Free the memory at the end.

```
##########
#@..#...$#
#.#.#.##.#
#.#...#..#
##########
```

- [ ] **SDL:** draw a map of 20 × 11 tiles, 32 px each, and walk through it with a square of 20 px.

  Walk diagonally into a wall: you must slide along it and not stop.

<details>
<summary>Hint for stop 5</summary>

Copy the map once, cell by cell, and test the next cell before you move:

```c
char *cells = malloc((size_t)width * height);
cells[y * width + x] = MAP[y][x];

if (cells[ny * width + nx] != '#') { px = nx; py = ny; }
```

For sliding in SDL, move one axis at a time and undo only the one that hits:

```c
px += dx; if (blocked(px, py)) px -= dx;
py += dy; if (blocked(px, py)) py -= dy;
```

</details>

### Stop 6: pictures are numbers

- [ ] **Terminal:** print a letter from its bits. These 8 bytes are the A of the engine’s font, one byte per row: `0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00`.

  Print `#` for 1 and `.` for 0. The first two rows are `..##....` and `.####...`. Then design a letter of your own.
- [ ] **SDL:** make a 16 × 16 picture with code, without any image file, and show it 20 times bigger.

  A yellow face is a good start. Let the L key switch between sharp and blurry scaling, which is `GL_NEAREST` against `GL_LINEAR` in `texture.c`.

<details>
<summary>Hint for stop 6</summary>

Bit 0 is the leftmost pixel, so count `x` upwards:

```c
putchar((letter[y] >> x) & 1 ? '#' : '.');
```

In SDL, a pixel is one number, `0xRRGGBBAA`. These calls turn your array into a picture:

```c
static Uint32 pixels[16 * 16];
SDL_Texture *face = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888,
                                      SDL_TEXTUREACCESS_STATIC, 16, 16);
SDL_UpdateTexture(face, NULL, pixels, 16 * sizeof(Uint32));
SDL_SetTextureBlendMode(face, SDL_BLENDMODE_BLEND);
SDL_SetTextureScaleMode(face, SDL_ScaleModeNearest);   /* or SDL_ScaleModeLinear */

SDL_Rect big = { 160, 20, 320, 320 };
SDL_RenderCopy(ren, face, NULL, &big);
```

</details>

### Stop 7: one call for many squares

- [ ] **Terminal:** write the renderer’s two ideas as small functions.

  `to_clip(x, camera, width)` gives −1 for (0, 0, 320), 0 for (160, 0, 320) and −0.05 for (336, 184, 320). `count_draws("TTTTCCFTT")` counts runs of equal letters and gives 4. Try `"TCTCTCTCF"` too: 9 draws, which is why order matters.
- [ ] **SDL:** draw 1,000 moving squares with a single call to `SDL_RenderGeometry()`.

  Fill one array with 4 corners per square and another with 6 numbers per square, just as `renderer.c` does.

<details>
<summary>Hint for stop 7</summary>

The conversion is `2 * (x - camera) / width - 1`. For the squares, each one is two triangles that share corners:

```c
static SDL_Vertex vertices[1000 * 4];
static int indices[1000 * 6];

int first = quad_count * 4;                  /* this square's first corner */
const int corner[6] = { 0, 1, 2, 2, 3, 0 };  /* same order as renderer.c   */
for (int i = 0; i < 6; i++)
    indices[quad_count * 6 + i] = first + corner[i];

SDL_RenderGeometry(ren, NULL, vertices, quad_count * 4, indices, quad_count * 6);
```

</details>

### Three small projects to finish

These have no solution on purpose. Choose the one you like most.

- [ ] **Terminal:** add a key, a locked door and a second room to your treasure hunt.
- [ ] **SDL:** make Pong, with two paddles, a ball and a score. You already have the loop, the keys, the bounce and the overlap test.
- [ ] **engine2d:** rebuild your SDL map from stop 5 with the engine, then compare how much code each version needs.

## Tools for reading code you did not write

Reading alone is not enough. Watch the program run, and make the compiler find your mistakes.

**Find who uses a function.** This shows every place that draws a sprite:

```bash
grep -rn "renderer_draw_sprite" src
```

**Stop the game and look inside it.** Install the debugger once with `sudo apt install gdb`, then type the commands one at a time (the words on the right only explain them):

```
gdb ./build/rpg
(gdb) break tilemap_load_ascii     stop when the map is loaded
(gdb) run
(gdb) next                         run one line; repeat as you like
(gdb) finish                       run until the function returns
(gdb) print G.map.width            prints 40
(gdb) continue
```

**Catch memory mistakes.** This build stops with a report if you read outside an array or use freed memory. The last line returns you to the normal build:

```bash
make clean
CFLAGS=-fsanitize=address LDLIBS=-fsanitize=address make
ASAN_OPTIONS=detect_leaks=0 ./build/rpg
make clean && make
```

**Three habits that help most:**

- Write down your guess before each experiment. A wrong guess shows you exactly what to study.
- Change one thing at a time, then run `git restore src`.
- After each stop, write three sentences in your own words about what the file does.

## Check yourself

Answer each stop’s question first, then open it here.

<details>
<summary>Stop 1: why does vec2_add() return a new Vec2?</summary>

The inputs are copies, so changing them would have no effect outside the function. Returning a new value also lets you nest calls, such as `vec2_add(a, vec2_scale(b, 2))`.

</details>

<details>
<summary>Stop 2: what happens to leftover time in the accumulator?</summary>

It stays there and is added to the next frame’s time. Nothing is lost, so the game keeps exact time.

</details>

<details>
<summary>Stop 3: why call input_end_update() after each update?</summary>

A slow frame can run two updates. If the photo were taken once per frame, both updates would see the same press and one tap would count twice.

</details>

<details>
<summary>Stop 4: where is picture number 6 in a sheet with 4 per row?</summary>

Column 6 % 4 = 2 and row 6 / 4 = 1, counting from 0. This is another use of whole-number division.

</details>

<details>
<summary>Stop 5: how many tiles can the feet touch at once?</summary>

Four. The feet are smaller than a tile in both directions, so at most they cross one vertical and one horizontal border.

</details>

<details>
<summary>Stop 6: at which pixel does the letter A start?</summary>

At (8, 32). Column 65 % 16 = 1 gives x = 8, and row 65 / 16 = 4 gives y = 32.

</details>

<details>
<summary>Stop 7: why flush before changing the texture?</summary>

The sprites already in the list belong to the old texture. If you changed it first, they would be drawn with the wrong picture. Four things end a batch: a new texture, a full list, a camera change and the end of the frame.

</details>

### You understand the engine when you can do these

- [ ] Redraw the picture of one frame from memory
- [ ] Fix the lost key press without looking at the solution
- [ ] Explain why 328 draws become 7
- [ ] Load the map from a text file instead of C strings (exercise 6 in the README)
- [ ] Add a second tile layer, so trees stand on top of the grass (exercise 4 in the README)

## Resources

All of these can be read online for free. Open each one when you reach its stop, not before.

| Resource | Use it for |
| --- | --- |
| [Beej’s Guide to C Programming](https://beej.us/guide/bgc/html/) | The C section. It is written for people who already know another language. Start with [Pointers](https://beej.us/guide/bgc/html/split/pointers.html) and [Structs](https://beej.us/guide/bgc/html/split/structs.html). |
| [Game Programming Patterns: Game Loop](https://www.gameprogrammingpatterns.com/game-loop.html), Robert Nystrom | The frame picture and stop 2. The [State and Update Method chapters](https://gameprogrammingpatterns.com/contents.html) match `GameMode` and `update()`. |
| [Fix Your Timestep!](https://gafferongames.com/post/fix_your_timestep/), Glenn Fiedler | Stop 2. The accumulator in `engine.c` is the same idea. |
| [LearnOpenGL: Hello Triangle](https://learnopengl.com/Getting-started/Hello-Triangle), Joey de Vries | Stop 7: vertices, buffers and shaders. |
| [LearnOpenGL: Coordinate Systems](https://learnopengl.com/Getting-started/Coordinate-Systems) | Stop 7: the projection matrix. Read only the orthographic part, because engine2d is 2D. |
