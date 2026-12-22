/*
 * engine.h - the entry point of the engine.
 *
 * A game describes itself with a GameDesc (window size + 4 callbacks) and
 * hands it to engine_run(). The engine then owns the main loop:
 *
 *     init()                      once, after the window and OpenGL are ready
 *     loop:
 *         read input events
 *         update(dt)              0..N times, always with the same dt (1/60 s)
 *         draw()                  once per screen refresh
 *     shutdown()                  once, before closing
 *
 * Why is update() called with a FIXED dt? Because game logic (movement,
 * collisions, timers) behaves the same on a fast or slow computer, and bugs
 * are reproducible. See engine.c for the "accumulator" that makes it work.
 */
#ifndef ENGINE_H
#define ENGINE_H

#include <stdbool.h>

typedef struct {
    const char *title;
    int window_w, window_h;    /* initial window size in real pixels         */
    int virtual_w, virtual_h;  /* the game's own low resolution (pixel art)  */

    bool (*init)(void);        /* return false to abort start-up             */
    void (*update)(float dt);  /* advance the game by dt seconds             */
    void (*draw)(void);        /* render the current state                   */
    void (*shutdown)(void);
} GameDesc;

int   engine_run(const GameDesc *game);  /* returns the process exit code */
void  engine_quit(void);                 /* ask the main loop to stop     */
void  engine_toggle_fullscreen(void);
float engine_time(void);                 /* seconds since start            */
float engine_fps(void);                  /* frames per second (smoothed)   */

#endif
