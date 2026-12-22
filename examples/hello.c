/*
 * hello.c - the smallest useful engine2d program: a square you can move.
 *
 * Build and run:   sh examples/run.sh hello
 */
#include "engine/engine.h"
#include "engine/font.h"
#include "engine/input.h"
#include "engine/renderer.h"

static Vec2 pos = { 152, 82 };   /* x grows to the right, y grows DOWN */

static bool init(void)
{
    return font_init();          /* the engine does not do this for you */
}

static void update(float dt)     /* think: called 60 times per second */
{
    const float speed = 100;     /* pixels per second */
    if (input_key_down(SDL_SCANCODE_LEFT))  pos.x -= speed * dt;
    if (input_key_down(SDL_SCANCODE_RIGHT)) pos.x += speed * dt;
    if (input_key_down(SDL_SCANCODE_UP))    pos.y -= speed * dt;
    if (input_key_down(SDL_SCANCODE_DOWN))  pos.y += speed * dt;
    if (input_key_pressed(SDL_SCANCODE_ESCAPE)) engine_quit();
}

static void draw(void)           /* show: only draw here, never move things */
{
    renderer_draw_rect(rect(0, 0, 320, 180), rgba(30, 30, 60, 255));
    renderer_draw_rect(rect(pos.x, pos.y, 16, 16), rgba(255, 200, 60, 255));
    font_draw_text("Hello, engine2d!", 8, 8, COLOR_WHITE);
}

static void shutdown(void)
{
    font_shutdown();
}

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    GameDesc game = {
        .title = "hello",
        .window_w = 1280, .window_h = 720,   /* the real window            */
        .virtual_w = 320, .virtual_h = 180,  /* the pixels you draw with   */
        .init = init, .update = update, .draw = draw, .shutdown = shutdown,
    };
    return engine_run(&game);
}
