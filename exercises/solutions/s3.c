/* s3.c - pressed against held   (stop 3: input) */
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool keys_now[SDL_NUM_SCANCODES];
static bool keys_before[SDL_NUM_SCANCODES];

static bool down(SDL_Scancode k)    { return keys_now[k]; }
static bool pressed(SDL_Scancode k) { return keys_now[k] && !keys_before[k]; }

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("s3", SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, 640, 360, 0);
    SDL_Renderer *ren = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (!ren) {
        fprintf(stderr, "window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    Uint64 last = SDL_GetPerformanceCounter();
    float x = 300, y = 160;
    int presses = 0;

    bool running = true;
    while (running) {
        /* 1. events */
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = false;
            if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP)
                keys_now[e.key.keysym.scancode] = (e.type == SDL_KEYDOWN);
        }

        /* 2. update */
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)(now - last) / SDL_GetPerformanceFrequency();
        last = now;
        if (dt > 0.25f) dt = 0.25f;

        if (down(SDL_SCANCODE_LEFT))  x -= 200 * dt;
        if (down(SDL_SCANCODE_RIGHT)) x += 200 * dt;
        if (down(SDL_SCANCODE_UP))    y -= 200 * dt;
        if (down(SDL_SCANCODE_DOWN))  y += 200 * dt;
        if (pressed(SDL_SCANCODE_SPACE)) printf("press number %d\n", ++presses);

        memcpy(keys_before, keys_now, sizeof keys_now);

        /* 3. draw */
        SDL_SetRenderDrawColor(ren, 30, 30, 60, 255);
        SDL_RenderClear(ren);
        SDL_FRect square = { x, y, 40, 40 };
        if (presses % 2 == 0) SDL_SetRenderDrawColor(ren, 255, 200, 60, 255);
        else                  SDL_SetRenderDrawColor(ren, 90, 200, 255, 255);
        SDL_RenderFillRectF(ren, &square);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
