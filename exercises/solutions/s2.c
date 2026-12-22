/* s2.c - a square that keeps its speed   (stop 2: fixed timestep) */
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>

#define DT    (1.0f / 60.0f)
#define SPEED 200.0f            /* pixels per second */
#define SIZE  40

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("s2", SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, 640, 360, 0);
    SDL_Renderer *ren = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (!ren) {
        fprintf(stderr, "window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    Uint64 last = SDL_GetPerformanceCounter();
    float jar = 0, x = 0, direction = 1, crossing = 0;
    bool slow = false;

    bool running = true;
    while (running) {
        /* 1. events */
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = false;
            if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.scancode == SDL_SCANCODE_F) {
                slow = !slow;
                printf("slow computer: %s\n", slow ? "on" : "off");
            }
        }

        /* 2. update */
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)(now - last) / SDL_GetPerformanceFrequency();
        last = now;
        if (dt > 0.25f) dt = 0.25f;
        jar += dt;
        while (jar >= DT) {
            x += direction * SPEED * DT;
            crossing += DT;
            if (x < 0 || x > 640 - SIZE) {       /* bounce */
                x = x < 0 ? 0 : 640 - SIZE;
                direction = -direction;
                printf("crossed the window in %.2f s\n", crossing);
                crossing = 0;
            }
            jar -= DT;
        }
        if (slow) SDL_Delay(100);                /* pretend to be slow */

        /* 3. draw */
        SDL_SetRenderDrawColor(ren, 30, 30, 60, 255);
        SDL_RenderClear(ren);
        SDL_FRect square = { x, 160, SIZE, SIZE };
        SDL_SetRenderDrawColor(ren, 255, 200, 60, 255);
        SDL_RenderFillRectF(ren, &square);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
