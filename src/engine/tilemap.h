/*
 * tilemap.h - a grid of tiles: the classic way to build 2D RPG worlds.
 *
 * The world is a 2D array of small numbers. Each number picks a 16x16 image
 * from a "tileset" texture (tiles laid out left to right, top to bottom).
 * Each cell also knows whether it is solid (walls, water, trees).
 *
 * Maps are written as ASCII art in the game code, with a legend that says
 * which character means which tile, e.g.  '#' -> wall tile, solid.
 */
#ifndef TILEMAP_H
#define TILEMAP_H

#include "texture.h"
#include "vmath.h"
#include <stdbool.h>

#define TILE_SIZE 16

typedef struct {
    char symbol;     /* character used in the ASCII map            */
    int  tile_index; /* which tile of the tileset to draw          */
    bool solid;      /* can characters walk through it?            */
} TileDef;

typedef struct {
    int width, height;        /* size in tiles                              */
    int  *tiles;              /* width*height tile indices, row by row       */
    bool *solid;              /* width*height collision flags                */
    const Texture *tileset;
    int tileset_columns;      /* how many tiles fit across the tileset image */
} Tilemap;

/* Builds a map from `row_count` strings of equal length. Returns false and
 * prints an error if the rows are uneven or memory runs out. */
bool tilemap_load_ascii(Tilemap *map, const char *const *rows, int row_count,
                        const TileDef *legend, int legend_count, const Texture *tileset);
void tilemap_free(Tilemap *map);

/* Draws only the tiles inside `view` (the visible world rectangle). */
void tilemap_draw(const Tilemap *map, Rect view);

/* Collision queries. Anything outside the map counts as solid. */
bool tilemap_is_solid(const Tilemap *map, int tile_x, int tile_y);
bool tilemap_collides(const Tilemap *map, Rect area);

float tilemap_pixel_width(const Tilemap *map);
float tilemap_pixel_height(const Tilemap *map);

#endif
