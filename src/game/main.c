/*
 * main.c - a small top-down RPG built on the engine.
 *
 * Walk around a village, bump into walls and trees, and talk to people.
 * Read this file top to bottom: it is organised as
 *
 *     1. data      (tiles, the map, dialogue)
 *     2. entities  (the player and NPCs: movement, collision, AI)
 *     3. modes     (exploring vs. talking)
 *     4. callbacks (init / update / draw / shutdown, called by the engine)
 */
#include "engine/camera.h"
#include "engine/engine.h"
#include "engine/font.h"
#include "engine/input.h"
#include "engine/renderer.h"
#include "engine/sprite.h"
#include "engine/tilemap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define VIRTUAL_W 320   /* the game's resolution: 20 x 11.25 tiles */
#define VIRTUAL_H 180

#define PLAYER_SPEED  70.0f  /* pixels per second */
#define NPC_SPEED     25.0f
#define WANDER_RADIUS 40.0f  /* how far a wandering NPC strays from home */
#define TEXT_SPEED    45.0f  /* dialogue characters revealed per second */
#define MAX_ENTITIES  16

/* =========================================================================
 * 1. DATA
 * ========================================================================= */

/* Tile numbers = position of each tile in assets/tileset.png. */
enum { TILE_GRASS, TILE_FLOWERS, TILE_PATH, TILE_WATER,
       TILE_TREE, TILE_WALL, TILE_ROOF, TILE_DOOR };

static const TileDef LEGEND[] = {
    /* symbol  tile           solid */
    { '.',     TILE_GRASS,    false },
    { '*',     TILE_FLOWERS,  false },
    { ',',     TILE_PATH,     false },
    { '~',     TILE_WATER,    true  },
    { 'T',     TILE_TREE,     true  },
    { '#',     TILE_WALL,     true  },
    { '^',     TILE_ROOF,     true  },
    { 'D',     TILE_DOOR,     true  },
};

/* The world, 40 x 25 tiles. Edit it and rebuild: that's level design! */
static const char *const WORLD_MAP[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
    "T.....*...........,,........*......*...T",
    "T.................,,......^^^^^^^^.....T",
    "T...^^^^^^^..TT...,,......^^^^^^^^.....T",
    "T.*.^^^^^^^..T....,,......####D###...*.T",
    "T...###D###.......,,..........,........T",
    "T......,..........,,..........,........T",
    "T......,..........,,...TT.....,..*.....T",
    "T......,...*......,,..........,........T",
    "T..T...,.......*..,,..........,....TT..T",
    "T......,..........,,.....*....,........T",
    "T......,..........,,..........,........T",
    "T,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,T",
    "T,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,T",
    "T.................,,................T..T",
    "T..*..............,,....*..............T",
    "T....^^^^^^....*..,,........~~~~~..*...T",
    "T....^^^^^^.......,,.......~~~~~~~.....T",
    "T....##D###.......,,.......~~~~~~~.....T",
    "T......,..........,,..T....~~~~~~~.....T",
    "T......,....TT....,,.......~~~~~~~..T..T",
    "T.TT...,.*...T....,,........~~~~~......T",
    "T.................,,*...T......*.......T",
    "T.................,,...................T",
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
};
#define WORLD_ROWS ((int)(sizeof WORLD_MAP / sizeof WORLD_MAP[0]))

/* Dialogue: one string per page, NULL marks the end. The dialogue box fits
 * 3 lines of 36 characters per page; use '\n' to break lines. */
static const char *const ELDER_TALK[] = {
    "Welcome to Mossbrook, traveler.\nIt is quiet here... perhaps too\nquiet.",
    "Every tree, every wall, every word\nyou read is a sprite drawn by\nrenderer.c.",
    "Open src/game/main.c and change\nwhat I say. Then rebuild!",
    NULL,
};
static const char *const VILLAGER_TALK[] = {
    "Lovely day! I like to wander\naround the village square.",
    "Did you know? I only move because\nupdate_npc() picks a random\ndirection every few seconds.",
    NULL,
};
static const char *const GUARD_TALK[] = {
    "Halt! ...Oh, it's you. Carry on.",
    "The pond is marked solid in the\ntile legend, so nobody can walk\non water. Not even me.",
    "Maybe one day someone will add\nboats. Or swimming.",
    NULL,
};

/* =========================================================================
 * 2. ENTITIES
 * ========================================================================= */

/* The order matches the rows of each character in characters.png. */
typedef enum { DIR_DOWN, DIR_UP, DIR_LEFT, DIR_RIGHT } Direction;

static const Vec2 DIR_VECTORS[] = { { 0, 1 }, { 0, -1 }, { -1, 0 }, { 1, 0 } };
static const Direction OPPOSITE[] = { DIR_UP, DIR_DOWN, DIR_RIGHT, DIR_LEFT };

typedef struct {
    const char *name;
    Vec2 pos;              /* top-left of the 16x16 sprite, world pixels */
    Direction dir;         /* which way it faces                         */
    int character;         /* which character in characters.png          */
    Animation walk;
    bool moving;

    /* NPC-only fields */
    const char *const *dialogue;
    bool  wanders;
    Vec2  home;
    Vec2  wander_dir;
    float wander_timer;
} Entity;

typedef enum { MODE_EXPLORE, MODE_DIALOGUE } GameMode;

/* All game state in one place. */
static struct {
    Texture tileset, characters;
    Tilemap map;
    Camera camera;

    Entity entities[MAX_ENTITIES];  /* entities[0] is always the player */
    int entity_count;

    GameMode mode;
    Entity *talking_to;
    int page;
    float chars_shown;

    bool debug;
} G;

#define PLAYER (&G.entities[0])

static Entity *spawn(const char *name, int character, int tile_x, int tile_y)
{
    if (G.entity_count == MAX_ENTITIES) return NULL;
    Entity *e = &G.entities[G.entity_count++];
    memset(e, 0, sizeof *e);
    e->name = name;
    e->character = character;
    e->pos = vec2(tile_x * TILE_SIZE, tile_y * TILE_SIZE);
    e->home = e->pos;
    e->dir = DIR_DOWN;
    e->walk = animation_make(0, 4, 0.15f);
    return e;
}

/* The hitbox covers only the FEET, not the whole sprite. That is the usual
 * RPG trick: a character's head can overlap a wall behind it, which looks
 * right from a top-down 3/4 view. Press F1 in game to see hitboxes. */
static Rect hitbox(const Entity *e)
{
    return rect(e->pos.x + 3, e->pos.y + 10, 10, 6);
}

static Direction direction_from_vector(Vec2 v)
{
    if (fabsf(v.x) > fabsf(v.y)) return v.x < 0 ? DIR_LEFT : DIR_RIGHT;
    return v.y < 0 ? DIR_UP : DIR_DOWN;
}

static bool is_blocked(const Entity *self, Rect box)
{
    if (tilemap_collides(&G.map, box)) return true;
    for (int i = 0; i < G.entity_count; i++) {
        const Entity *other = &G.entities[i];
        if (other != self && rect_overlaps(box, hitbox(other))) return true;
    }
    return false;
}

/* Collision response: move one axis at a time and undo the axis that hits
 * something. Walking diagonally into a wall therefore still slides you
 * along it, instead of stopping dead. */
static void move_entity(Entity *e, Vec2 delta)
{
    e->pos.x += delta.x;
    if (is_blocked(e, hitbox(e))) e->pos.x -= delta.x;

    e->pos.y += delta.y;
    if (is_blocked(e, hitbox(e))) e->pos.y -= delta.y;
}

static void update_player(float dt)
{
    Vec2 input = vec2(0, 0);
    if (input_key_down(SDL_SCANCODE_LEFT)  || input_key_down(SDL_SCANCODE_A)) input.x -= 1;
    if (input_key_down(SDL_SCANCODE_RIGHT) || input_key_down(SDL_SCANCODE_D)) input.x += 1;
    if (input_key_down(SDL_SCANCODE_UP)    || input_key_down(SDL_SCANCODE_W)) input.y -= 1;
    if (input_key_down(SDL_SCANCODE_DOWN)  || input_key_down(SDL_SCANCODE_S)) input.y += 1;

    Entity *p = PLAYER;
    p->moving = input.x != 0 || input.y != 0;
    if (p->moving) {
        p->dir = direction_from_vector(input);
        move_entity(p, vec2_scale(vec2_normalize(input), PLAYER_SPEED * dt));
        animation_update(&p->walk, dt);
    } else {
        animation_reset(&p->walk);
    }
}

/* A tiny "AI": every 1-3 seconds pick a random direction or stand still.
 * If too far from home, walk back towards it. */
static void update_npc(Entity *npc, float dt)
{
    if (!npc->wanders) return;

    npc->wander_timer -= dt;
    if (npc->wander_timer <= 0) {
        int choice = rand() % 8;
        npc->wander_dir = choice < 4 ? DIR_VECTORS[choice] : vec2(0, 0);
        npc->wander_timer = 1.0f + (rand() % 100) / 50.0f;

        Vec2 to_home = vec2_sub(npc->home, npc->pos);
        if (vec2_length(to_home) > WANDER_RADIUS)
            npc->wander_dir = DIR_VECTORS[direction_from_vector(to_home)];
    }

    npc->moving = npc->wander_dir.x != 0 || npc->wander_dir.y != 0;
    if (npc->moving) {
        Vec2 before = npc->pos;
        npc->dir = direction_from_vector(npc->wander_dir);
        move_entity(npc, vec2_scale(npc->wander_dir, NPC_SPEED * dt));
        if (npc->pos.x == before.x && npc->pos.y == before.y)
            npc->wander_timer = 0;  /* bumped into something: choose again */
        animation_update(&npc->walk, dt);
    } else {
        animation_reset(&npc->walk);
    }
}

/* The point just in front of the player, used to find who to talk to. */
static Vec2 interaction_point(void)
{
    return vec2_add(rect_center(hitbox(PLAYER)), vec2_scale(DIR_VECTORS[PLAYER->dir], 8));
}

static Entity *find_npc_in_front(void)
{
    Vec2 point = interaction_point();
    for (int i = 1; i < G.entity_count; i++) {
        Entity *npc = &G.entities[i];
        Rect area = rect(npc->pos.x - 4, npc->pos.y - 4, 24, 24);  /* a bit generous */
        if (npc->dialogue && rect_contains(area, point)) return npc;
    }
    return NULL;
}

static void draw_entity(const Entity *e)
{
    /* Each character uses 4 rows (one per direction) of 4 frames. */
    int row = e->character * 4 + e->dir;
    int column = e->moving ? e->walk.current : 0;
    Rect src = sprite_frame_rect(&G.characters, 16, 16, row * 4 + column);
    /* floorf: draw on whole pixels so pixel art doesn't wobble. */
    Rect dst = rect(floorf(e->pos.x), floorf(e->pos.y), 16, 16);
    renderer_draw_sprite(&G.characters, src, dst, COLOR_WHITE);
}

/* "Painter's algorithm": draw entities from top of the screen to bottom,
 * so someone standing lower (closer to the viewer) covers those behind. */
static int compare_by_y(const void *a, const void *b)
{
    const Entity *ea = *(const Entity *const *)a;
    const Entity *eb = *(const Entity *const *)b;
    return (ea->pos.y > eb->pos.y) - (ea->pos.y < eb->pos.y);
}

/* =========================================================================
 * 3. MODES
 *
 * A simple state machine: the game is either EXPLORING (you can walk) or in
 * a DIALOGUE (the world is frozen and keys advance the text). Menus,
 * battles and cutscenes would be more modes.
 * ========================================================================= */

static bool confirm_pressed(void)
{
    return input_key_pressed(SDL_SCANCODE_SPACE) || input_key_pressed(SDL_SCANCODE_RETURN) ||
           input_key_pressed(SDL_SCANCODE_E) || input_key_pressed(SDL_SCANCODE_Z);
}

static void start_dialogue(Entity *npc)
{
    G.mode = MODE_DIALOGUE;
    G.talking_to = npc;
    G.page = 0;
    G.chars_shown = 0;
    npc->dir = OPPOSITE[PLAYER->dir];  /* turn to face the player */
    npc->moving = false;
    PLAYER->moving = false;
}

static void update_explore(float dt)
{
    update_player(dt);
    for (int i = 1; i < G.entity_count; i++) update_npc(&G.entities[i], dt);

    if (confirm_pressed()) {
        Entity *npc = find_npc_in_front();
        if (npc) start_dialogue(npc);
    }
}

static void update_dialogue(float dt)
{
    const char *text = G.talking_to->dialogue[G.page];
    int length = (int)strlen(text);

    G.chars_shown += TEXT_SPEED * dt;

    if (confirm_pressed()) {
        if (G.chars_shown < length) {
            G.chars_shown = (float)length;     /* still typing: show it all */
        } else {
            G.page++;                          /* next page, or finish */
            G.chars_shown = 0;
            if (G.talking_to->dialogue[G.page] == NULL) {
                G.mode = MODE_EXPLORE;
                G.talking_to = NULL;
            }
        }
    }
}

static void draw_dialogue_box(void)
{
    const Color fill = rgba(20, 24, 60, 235);
    const Rect box = rect(8, VIRTUAL_H - 60, VIRTUAL_W - 16, 52);

    /* name tag */
    const char *name = G.talking_to->name;
    Rect tag = rect(box.x + 6, box.y - 11, font_text_width(name) + 8, 12);
    renderer_draw_rect(tag, fill);
    renderer_draw_rect_outline(tag, 1, COLOR_WHITE);
    font_draw_text(name, tag.x + 4, tag.y + 2, rgba(255, 220, 90, 255));

    /* box and text */
    renderer_draw_rect(box, fill);
    renderer_draw_rect_outline(box, 1, COLOR_WHITE);
    const char *text = G.talking_to->dialogue[G.page];
    font_draw_text_n(text, (int)G.chars_shown, box.x + 8, box.y + 9, COLOR_WHITE);

    /* blinking arrow once the page is fully shown */
    if (G.chars_shown >= (float)strlen(text) && fmodf(engine_time(), 0.8f) < 0.5f)
        font_draw_text("v", box.x + box.w - 14, box.y + box.h - 11, COLOR_WHITE);
}

/* =========================================================================
 * 4. ENGINE CALLBACKS
 * ========================================================================= */

static bool game_init(void)
{
    srand((unsigned)time(NULL));

    if (!font_init()) return false;

    G.tileset = texture_load("assets/tileset.png");
    G.characters = texture_load("assets/characters.png");
    if (!G.tileset.id || !G.characters.id) {
        fprintf(stderr, "Missing assets. Run 'make assets', and start the game\n"
                        "from the project folder (e.g. with 'make run').\n");
        return false;
    }

    if (!tilemap_load_ascii(&G.map, WORLD_MAP, WORLD_ROWS, LEGEND,
                            (int)(sizeof LEGEND / sizeof LEGEND[0]), &G.tileset))
        return false;

    /*                 name        character  tile x, y */
    spawn("You", 0, 21, 6);  /* must be first: entities[0] is the player */

    Entity *elder = spawn("Elder Rowan", 2, 9, 6);
    elder->dialogue = ELDER_TALK;

    Entity *villager = spawn("Mira", 1, 23, 10);
    villager->dialogue = VILLAGER_TALK;
    villager->wanders = true;

    Entity *guard = spawn("Guard", 3, 25, 17);
    guard->dialogue = GUARD_TALK;

    G.camera.view_w = VIRTUAL_W;
    G.camera.view_h = VIRTUAL_H;
    camera_follow(&G.camera, rect_center(hitbox(PLAYER)),
                  tilemap_pixel_width(&G.map), tilemap_pixel_height(&G.map), 0, 0);

    G.mode = MODE_EXPLORE;
    return true;
}

static void game_update(float dt)
{
    if (input_key_pressed(SDL_SCANCODE_ESCAPE)) engine_quit();
    if (input_key_pressed(SDL_SCANCODE_F1)) G.debug = !G.debug;
    if (input_key_pressed(SDL_SCANCODE_F11)) engine_toggle_fullscreen();

    switch (G.mode) {
    case MODE_EXPLORE:  update_explore(dt);  break;
    case MODE_DIALOGUE: update_dialogue(dt); break;
    }

    camera_follow(&G.camera, rect_center(hitbox(PLAYER)),
                  tilemap_pixel_width(&G.map), tilemap_pixel_height(&G.map), 10.0f, dt);
}

static void game_draw(void)
{
    /* --- World layer: scrolls with the camera --- */
    renderer_set_camera(G.camera.position);
    tilemap_draw(&G.map, camera_view(&G.camera));

    Entity *order[MAX_ENTITIES];
    for (int i = 0; i < G.entity_count; i++) order[i] = &G.entities[i];
    qsort(order, G.entity_count, sizeof order[0], compare_by_y);
    for (int i = 0; i < G.entity_count; i++) draw_entity(order[i]);

    if (G.debug) {
        for (int i = 0; i < G.entity_count; i++)
            renderer_draw_rect(hitbox(&G.entities[i]), rgba(255, 0, 0, 110));
        Vec2 p = interaction_point();
        renderer_draw_rect(rect(p.x - 1, p.y - 1, 2, 2), rgba(255, 255, 0, 255));
    }

    /* --- UI layer: fixed on screen --- */
    renderer_set_camera(vec2(0, 0));

    if (G.mode == MODE_EXPLORE) {
        renderer_draw_rect(rect(0, 0, VIRTUAL_W, 12), rgba(0, 0, 0, 140));
        font_draw_text("WASD/Arrows: move  Space: talk", 4, 2, COLOR_WHITE);
        font_draw_text("F1:debug", VIRTUAL_W - 68, 2, rgba(180, 180, 180, 255));
    } else {
        draw_dialogue_box();
    }

    if (G.debug) {
        char info[96];
        snprintf(info, sizeof info, "FPS %.0f  draws %d\ntile %d,%d",
                 engine_fps(), renderer_draw_calls(),
                 (int)(rect_center(hitbox(PLAYER)).x / TILE_SIZE),
                 (int)(rect_center(hitbox(PLAYER)).y / TILE_SIZE));
        renderer_draw_rect(rect(0, 14, 136, 22), rgba(0, 0, 0, 160));
        font_draw_text(info, 4, 16, rgba(120, 255, 120, 255));
    }
}

static void game_shutdown(void)
{
    tilemap_free(&G.map);
    texture_free(&G.tileset);
    texture_free(&G.characters);
    font_shutdown();
}

int main(int argc, char *argv[])
{
    (void)argc;  /* unused; SDL wants this signature on some platforms */
    (void)argv;

    GameDesc game = {
        .title     = "Mossbrook - engine2d demo",
        .window_w  = VIRTUAL_W * 4,
        .window_h  = VIRTUAL_H * 4,
        .virtual_w = VIRTUAL_W,
        .virtual_h = VIRTUAL_H,
        .init      = game_init,
        .update    = game_update,
        .draw      = game_draw,
        .shutdown  = game_shutdown,
    };
    return engine_run(&game);
}
