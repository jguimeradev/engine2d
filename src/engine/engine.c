/*
 * engine.c - window creation, OpenGL context and the main loop.
 */
#include "engine.h"
#include "gl.h"
#include "input.h"
#include "renderer.h"

#include <SDL.h>
#include <stdio.h>

#define FIXED_DT       (1.0f / 60.0f)  /* game logic runs at 60 updates/sec   */
#define MAX_FRAME_TIME 0.25f           /* avoid the "spiral of death", below */

static SDL_Window   *window;
static SDL_GLContext gl_context;
static bool          running;
static float         time_since_start;
static float         fps;

void engine_quit(void) { running = false; }
float engine_time(void) { return time_since_start; }
float engine_fps(void) { return fps; }

void engine_toggle_fullscreen(void)
{
    bool is_fullscreen = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_SetWindowFullscreen(window, is_fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

/* Create the window and an OpenGL 3.3 "core profile" context.
 * Core profile = modern OpenGL only: shaders and buffers, no old glBegin(). */
static bool create_window(const GameDesc *game)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    window = SDL_CreateWindow(game->title,
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              game->window_w, game->window_h,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE |
                              SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return false;
    }

    gl_context = SDL_GL_CreateContext(window);
    if (!gl_context) {
        fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_GL_SetSwapInterval(1);  /* vsync: wait for the monitor refresh */
    printf("OpenGL %s | %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    return true;
}

static void destroy_window(void)
{
    if (gl_context) SDL_GL_DeleteContext(gl_context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

int engine_run(const GameDesc *game)
{
    if (!create_window(game)) {
        destroy_window();
        return 1;
    }
    if (!renderer_init(game->virtual_w, game->virtual_h)) {
        destroy_window();
        return 1;
    }
    if (game->init && !game->init()) {
        fprintf(stderr, "game init failed\n");
        renderer_shutdown();
        destroy_window();
        return 1;
    }

    /*
     * THE MAIN LOOP (fixed timestep with an accumulator)
     *
     * Each frame we measure how much real time passed and add it to an
     * "accumulator". Then we run as many fixed 1/60 s updates as fit into it.
     * Leftover time stays for the next frame.
     *
     *   - fast PC (144 Hz): some frames run 0 updates, some run 1
     *   - slow PC (30 Hz):  each frame runs ~2 updates
     *   Either way the game advances at exactly 60 updates per real second.
     *
     * MAX_FRAME_TIME caps a huge hitch (e.g. dragging the window), otherwise
     * we'd try to run hundreds of updates at once and fall further behind.
     */
    running = true;
    Uint64 last_counter = SDL_GetPerformanceCounter();
    double counter_freq = (double)SDL_GetPerformanceFrequency();
    float accumulator = 0.0f;

    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        float frame_time = (float)((now - last_counter) / counter_freq);
        last_counter = now;
        if (frame_time > MAX_FRAME_TIME) frame_time = MAX_FRAME_TIME;
        accumulator += frame_time;
        if (frame_time > 0.0f) fps = fps * 0.95f + (1.0f / frame_time) * 0.05f;

        /* 1. Input: let SDL tell us what happened since last frame. */
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            input_handle_event(&event);
        }

        /* 2. Update: fixed steps. */
        while (accumulator >= FIXED_DT) {
            game->update(FIXED_DT);
            input_end_update();  /* "pressed this update" resets here */
            time_since_start += FIXED_DT;
            accumulator -= FIXED_DT;
        }

        /* 3. Draw: once per frame, then show it on screen. */
        int w, h;
        SDL_GL_GetDrawableSize(window, &w, &h);
        renderer_begin(w, h);
        game->draw();
        renderer_end();
        SDL_GL_SwapWindow(window);
    }

    if (game->shutdown) game->shutdown();
    renderer_shutdown();
    destroy_window();
    return 0;
}
