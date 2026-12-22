/* s5.c - walls you cannot cross   (stop 5: tile map) */
#include <SDL.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TILE 32
#define SIZE 20      /* the player is smaller than a tile */

static const char *const MAP[] = {
    "####################",
    "#..................#",
    "#..####....#####...#",
    "#..#..........#....#",
    "#..#..........#....#",
    "#.......##.........#",
    "#.......##.........#",
    "#..#..........#....#",
    "#..############....#",
    "#..................#",
    "####################",
};
static int width, height;
static bool *solid;

static bool blocked(float x, float y)
{
    int x0 = (int)floorf(x / TILE), x1 = (int)floorf((x + SIZE - 0.001f) / TILE);
    int y0 = (int)floorf(y / TILE), y1 = (int)floorf((y + SIZE - 0.001f) / TILE);
    for (int ty = y0; ty <= y1; ty++)
        for (int tx = x0; tx <= x1; tx++)
            if (tx < 0 || ty < 0 || tx >= width || ty >= height || solid[ty * width + tx])
                return true;
    return false;
}

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("s5", SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, 640, 360, 0);
    SDL_Renderer *ren = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (!ren) {
        fprintf(stderr, "window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    width = (int)strlen(MAP[0]);
    height = sizeof MAP / sizeof MAP[0];
    solid = malloc(sizeof(bool) * width * height);
    if (!solid) return 1;
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
            solid[y * width + x] = (MAP[y][x] == '#');

    Uint64 last = SDL_GetPerformanceCounter();
    float px = 40, py = 40;

    bool running = true;
    while (running) {
        /* 1. events */
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = false;
        }

        /* 2. update */
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)(now - last) / SDL_GetPerformanceFrequency();
        last = now;
        if (dt > 0.25f) dt = 0.25f;

        const Uint8 *held = SDL_GetKeyboardState(NULL);
        float dx = (held[SDL_SCANCODE_RIGHT] - held[SDL_SCANCODE_LEFT]) * 160 * dt;
        float dy = (held[SDL_SCANCODE_DOWN] - held[SDL_SCANCODE_UP]) * 160 * dt;
        px += dx; if (blocked(px, py)) px -= dx;     /* one axis at a time */
        py += dy; if (blocked(px, py)) py -= dy;

        /* 3. draw */
        SDL_SetRenderDrawColor(ren, 30, 30, 60, 255);
        SDL_RenderClear(ren);
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (!solid[y * width + x]) continue;
                SDL_Rect tile = { x * TILE, y * TILE, TILE - 1, TILE - 1 };
                SDL_SetRenderDrawColor(ren, 120, 125, 140, 255);
                SDL_RenderFillRect(ren, &tile);
            }
        }
        SDL_FRect square = { px, py, SIZE, SIZE };
        SDL_SetRenderDrawColor(ren, 255, 200, 60, 255);
        SDL_RenderFillRectF(ren, &square);
        SDL_RenderPresent(ren);
    }

    free(solid);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
