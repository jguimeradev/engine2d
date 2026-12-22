/*
 * coins.c - a complete small game: collect every coin, then press R to replay.
 *
 * It uses every module of the engine once:
 *     texture  load the art            sprite   walk animation
 *     tilemap  the level and walls     camera   follow the player
 *     input    keys held / pressed     font     score and messages
 *     renderer sprites and rectangles
 *
 * Build and run:   sh examples/run.sh coins
 */
#include "engine/camera.h"
#include "engine/engine.h"
#include "engine/font.h"
#include "engine/input.h"
#include "engine/renderer.h"
#include "engine/sprite.h"
#include "engine/tilemap.h"

#include <stdio.h>

#define VIEW_W 320
#define VIEW_H 180
#define SPEED  80.0f       /* pixels per second */
#define MAX_COINS 32

/* ---- 1. DATA: the level is text. Edit it and rebuild! -------------------
 * 'o' is grass with a coin on it, 'P' is where the player starts. */
static const TileDef LEGEND[] = {
    /* symbol, tile number in tileset.png, solid? */
    { '.', 0, false },   /* grass  */
    { 'o', 0, false },   /* grass + coin (the coin is added in start_game) */
    { 'P', 0, false },   /* grass + player start */
    { ',', 2, false },   /* path   */
    { '~', 3, true  },   /* water  */
    { 'T', 4, true  },   /* tree   */
    { '#', 5, true  },   /* wall   */
};

static const char *const LEVEL[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
    "T.......o....T.......o.....T",
    "T..P.........T.............T",
    "T........T.......~~~~......T",
    "T.....o..T......~~~~~~..o..T",
    "T........T.......~~~~......T",
    "T,,,,,,,,,,,,,,,,,,,,,,,,,,T",
    "T..........................T",
    "T..####.####......TT.......T",
    "T..#.......#......TT....o..T",
    "T..#...o...#...............T",
    "T..#.......#.....o.........T",
    "T..#########...............T",
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
};
#define LEVEL_ROWS ((int)(sizeof LEVEL / sizeof LEVEL[0]))

/* ---- 2. STATE: everything that can change while playing. ---------------- */
typedef struct { Vec2 pos; bool taken; } Coin;

static Texture tileset, characters;
static Tilemap map;
static Camera  camera;

static Vec2      player;          /* top-left of the 16x16 sprite */
static int       facing;          /* 0 down, 1 up, 2 left, 3 right */
static bool      moving;
static Animation walk;

static Coin  coins[MAX_COINS];
static int   coin_count, coins_taken;
static float clock_seconds;

/* Only the feet collide, so the head can overlap a wall behind. */
static Rect feet(void) { return rect(player.x + 3, player.y + 10, 10, 6); }

static void follow_player(float smoothing, float dt)
{
    camera_follow(&camera, rect_center(feet()), tilemap_pixel_width(&map),
                  tilemap_pixel_height(&map), smoothing, dt);
}

static void start_game(void)
{
    coin_count = coins_taken = 0;
    clock_seconds = 0;
    facing = 0;
    moving = false;
    walk = animation_make(0, 4, 0.12f);   /* 4 frames, 0.12 s each */

    for (int y = 0; y < map.height; y++) {
        for (int x = 0; x < map.width; x++) {
            Vec2 here = vec2(x * TILE_SIZE, y * TILE_SIZE);
            if (LEVEL[y][x] == 'P') player = here;
            if (LEVEL[y][x] == 'o' && coin_count < MAX_COINS)
                coins[coin_count++] = (Coin){ here, false };
        }
    }
    follow_player(0, 0);                  /* smoothing 0 = jump there now */
}

/* ---- 3. CALLBACKS ------------------------------------------------------- */
static bool init(void)
{
    /* Textures can only be loaded from here on: OpenGL is ready now. */
    if (!font_init()) return false;
    tileset = texture_load("assets/tileset.png");
    characters = texture_load("assets/characters.png");
    if (!tileset.id || !characters.id) return false;

    if (!tilemap_load_ascii(&map, LEVEL, LEVEL_ROWS, LEGEND,
                            (int)(sizeof LEGEND / sizeof LEGEND[0]), &tileset))
        return false;

    camera.view_w = VIEW_W;
    camera.view_h = VIEW_H;
    start_game();
    return true;
}

static void update(float dt)
{
    if (input_key_pressed(SDL_SCANCODE_ESCAPE)) engine_quit();
    if (input_key_pressed(SDL_SCANCODE_R)) start_game();
    if (coins_taken == coin_count) { moving = false; return; }   /* won */

    clock_seconds += dt;

    /* Read the keys into a direction. */
    Vec2 dir = vec2(0, 0);
    if (input_key_down(SDL_SCANCODE_UP)    || input_key_down(SDL_SCANCODE_W)) { dir.y -= 1; facing = 1; }
    if (input_key_down(SDL_SCANCODE_DOWN)  || input_key_down(SDL_SCANCODE_S)) { dir.y += 1; facing = 0; }
    if (input_key_down(SDL_SCANCODE_LEFT)  || input_key_down(SDL_SCANCODE_A)) { dir.x -= 1; facing = 2; }
    if (input_key_down(SDL_SCANCODE_RIGHT) || input_key_down(SDL_SCANCODE_D)) { dir.x += 1; facing = 3; }

    /* Move one axis at a time and undo the one that hits a wall. */
    moving = dir.x != 0 || dir.y != 0;
    Vec2 step = vec2_scale(vec2_normalize(dir), SPEED * dt);
    player.x += step.x;
    if (tilemap_collides(&map, feet())) player.x -= step.x;
    player.y += step.y;
    if (tilemap_collides(&map, feet())) player.y -= step.y;

    if (moving) animation_update(&walk, dt);
    else        animation_reset(&walk);

    /* Pick up coins. */
    Rect body = rect(player.x + 2, player.y + 2, 12, 14);
    for (int i = 0; i < coin_count; i++) {
        Rect box = rect(coins[i].pos.x + 4, coins[i].pos.y + 4, 8, 8);
        if (!coins[i].taken && rect_overlaps(body, box)) {
            coins[i].taken = true;
            coins_taken++;
        }
    }

    follow_player(10, dt);
}

static void draw(void)
{
    /* World: everything here scrolls with the camera. */
    renderer_set_camera(camera.position);
    tilemap_draw(&map, camera_view(&camera));

    for (int i = 0; i < coin_count; i++) {
        if (coins[i].taken) continue;
        float bob = floorf(sinf(engine_time() * 4 + i) * 2);   /* float up and down */
        Vec2 p = coins[i].pos;
        renderer_draw_rect(rect(p.x + 4, p.y + 4 + bob, 8, 8), rgba(150, 95, 10, 255));
        renderer_draw_rect(rect(p.x + 5, p.y + 5 + bob, 6, 6), rgba(255, 210, 60, 255));
    }

    /* characters.png: 4 frames per row, one row per direction. */
    Rect src = sprite_frame_rect(&characters, 16, 16, facing * 4 + (moving ? animation_frame(&walk) : 0));
    renderer_draw_sprite(&characters, src,
                         rect(floorf(player.x), floorf(player.y), 16, 16), COLOR_WHITE);

    /* UI: camera at (0,0) means "stay fixed on the screen". */
    renderer_set_camera(vec2(0, 0));
    char text[64];
    snprintf(text, sizeof text, "Coins %d/%d   Time %.1f", coins_taken, coin_count, clock_seconds);
    renderer_draw_rect(rect(0, 0, VIEW_W, 12), rgba(0, 0, 0, 150));
    font_draw_text(text, 4, 2, COLOR_WHITE);

    if (coins_taken == coin_count) {
        const char *msg = "You found them all! Press R";
        float w = font_text_width(msg);
        renderer_draw_rect(rect((VIEW_W - w) / 2 - 8, 78, w + 16, 24), rgba(20, 24, 60, 235));
        font_draw_text(msg, (VIEW_W - w) / 2, 86, rgba(255, 220, 90, 255));
    }
}

static void shutdown(void)      /* free what init created */
{
    tilemap_free(&map);
    texture_free(&tileset);
    texture_free(&characters);
    font_shutdown();
}

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;
    GameDesc game = {
        .title = "Coins - engine2d example",
        .window_w = VIEW_W * 4, .window_h = VIEW_H * 4,
        .virtual_w = VIEW_W, .virtual_h = VIEW_H,
        .init = init, .update = update, .draw = draw, .shutdown = shutdown,
    };
    return engine_run(&game);
}
