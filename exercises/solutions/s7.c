/* s7.c - 1000 squares in one call   (stop 7: batching) */
#include <SDL.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define COLS 40
#define ROWS 25
#define QUADS (COLS * ROWS)

static SDL_Vertex vertices[QUADS * 4];   /* 4 corners per square    */
static int indices[QUADS * 6];           /* 2 triangles of 3 corners */
static int quad_count;

static void add_square(float x, float y, float size, SDL_Color color)
{
    int first = quad_count * 4;
    float px[4] = { x, x + size, x + size, x };
    float py[4] = { y, y, y + size, y + size };
    for (int i = 0; i < 4; i++) {
        vertices[first + i].position.x = px[i];
        vertices[first + i].position.y = py[i];
        vertices[first + i].color = color;
    }
    const int corner[6] = { 0, 1, 2, 2, 3, 0 };   /* same order as renderer.c */
    for (int i = 0; i < 6; i++) indices[quad_count * 6 + i] = first + corner[i];
    quad_count++;
}

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("s7", SDL_WINDOWPOS_CENTERED,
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

        /* 2. update */
        float t = SDL_GetTicks() / 1000.0f;
        quad_count = 0;                                /* empty the batch */
        for (int y = 0; y < ROWS; y++) {
            for (int x = 0; x < COLS; x++) {
                SDL_Color color = { (Uint8)(x * 6), (Uint8)(y * 10), 160, 255 };
                float wave = sinf(t * 3 + x * 0.3f + y * 0.2f);
                add_square(x * 16 + 2, y * 14 + 6, 8 + wave * 4, color);
            }
        }

        /* 3. draw */
        SDL_SetRenderDrawColor(ren, 30, 30, 60, 255);
        SDL_RenderClear(ren);
        SDL_RenderGeometry(ren, NULL, vertices, quad_count * 4, indices, quad_count * 6);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
