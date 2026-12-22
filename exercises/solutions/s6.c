/* s6.c - a picture made by code   (stop 6: textures) */
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>

#define N 16

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("s6", SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, 640, 360, 0);
    SDL_Renderer *ren = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (!ren) {
        fprintf(stderr, "window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    /* One number per pixel: 0xRRGGBBAA. */
    static Uint32 pixels[N * N];
    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            float dx = x - 7.5f, dy = y - 7.5f, far = dx * dx + dy * dy;
            Uint32 color = 0x00000000;                         /* see-through */
            if (far < 60) color = 0x7A4A10FF;                  /* brown edge  */
            if (far < 44) color = 0xFFD23CFF;                  /* yellow face */
            if (y == 6 && (x == 5 || x == 10)) color = 0x202020FF;     /* eyes  */
            if (y == 10 && x >= 5 && x <= 10) color = 0x202020FF;      /* mouth */
            pixels[y * N + x] = color;
        }
    }
    SDL_Texture *face = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888,
                                          SDL_TEXTUREACCESS_STATIC, N, N);
    SDL_UpdateTexture(face, NULL, pixels, N * sizeof(Uint32));  /* bytes per row */
    SDL_SetTextureBlendMode(face, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(face, SDL_ScaleModeNearest);
    bool smooth = false;

    bool running = true;
    while (running) {
        /* 1. events */
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = false;
            if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.scancode == SDL_SCANCODE_L) {
                smooth = !smooth;
                SDL_SetTextureScaleMode(face, smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
            }
        }

        /* 2. update: nothing yet */

        /* 3. draw */
        SDL_SetRenderDrawColor(ren, 30, 30, 60, 255);
        SDL_RenderClear(ren);
        SDL_Rect big = { 160, 20, 320, 320 };                  /* 20 times bigger */
        SDL_RenderCopy(ren, face, NULL, &big);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyTexture(face);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
