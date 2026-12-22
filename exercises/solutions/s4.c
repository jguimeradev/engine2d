/* s4.c - a camera that follows   (stop 4: camera) */
#include <SDL.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define WORLD_W 1600
#define VIEW_W  640

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("s4", SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, 640, 360, 0);
    SDL_Renderer *ren = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (!ren) {
        fprintf(stderr, "window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    Uint64 last = SDL_GetPerformanceCounter();
    float player = 100, camera = 0, smoothing = 10;

    bool running = true;
    while (running) {
        /* 1. events */
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_1) smoothing = 2;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_2) smoothing = 10;
        }

        /* 2. update */
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)(now - last) / SDL_GetPerformanceFrequency();
        last = now;
        if (dt > 0.25f) dt = 0.25f;

        const Uint8 *held = SDL_GetKeyboardState(NULL);
        if (held[SDL_SCANCODE_LEFT])  player -= 400 * dt;
        if (held[SDL_SCANCODE_RIGHT]) player += 400 * dt;
        player = clampf(player, 0, WORLD_W - 40);

        float goal = clampf(player + 20 - VIEW_W / 2, 0, WORLD_W - VIEW_W);
        camera += (goal - camera) * (1 - expf(-smoothing * dt));

        /* 3. draw */
        SDL_SetRenderDrawColor(ren, 30, 30, 60, 255);
        SDL_RenderClear(ren);
        for (int i = 0; i < WORLD_W / 100; i++) {          /* the world: 16 stripes */
            SDL_FRect stripe = { i * 100 - camera, 0, 100, 360 };
            SDL_SetRenderDrawColor(ren, 40 + i * 8, i % 2 ? 90 : 120, 90, 255);
            SDL_RenderFillRectF(ren, &stripe);
        }
        SDL_FRect square = { player - camera, 160, 40, 40 };  /* world - camera */
        SDL_SetRenderDrawColor(ren, 255, 200, 60, 255);
        SDL_RenderFillRectF(ren, &square);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
