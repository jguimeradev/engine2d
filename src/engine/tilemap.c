#include "tilemap.h"
#include "renderer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool tilemap_load_ascii(Tilemap *map, const char *const *rows, int row_count,
                        const TileDef *legend, int legend_count, const Texture *tileset)
{
    memset(map, 0, sizeof *map);
    if (row_count <= 0) return false;

    int width = (int)strlen(rows[0]);
    for (int y = 1; y < row_count; y++) {
        if ((int)strlen(rows[y]) != width) {
            fprintf(stderr, "tilemap: row %d has %d chars, expected %d\n",
                    y, (int)strlen(rows[y]), width);
            return false;
        }
    }

    map->width = width;
    map->height = row_count;
    map->tileset = tileset;
    map->tileset_columns = tileset->width / TILE_SIZE;
    map->tiles = malloc(sizeof(int) * width * row_count);
    map->solid = malloc(sizeof(bool) * width * row_count);
    if (!map->tiles || !map->solid) {
        tilemap_free(map);
        return false;
    }

    for (int y = 0; y < row_count; y++) {
        for (int x = 0; x < width; x++) {
            char symbol = rows[y][x];
            const TileDef *def = NULL;
            for (int i = 0; i < legend_count; i++) {
                if (legend[i].symbol == symbol) { def = &legend[i]; break; }
            }
            if (!def) {
                fprintf(stderr, "tilemap: unknown symbol '%c' at %d,%d\n", symbol, x, y);
                def = &legend[0];
            }
            map->tiles[y * width + x] = def->tile_index;
            map->solid[y * width + x] = def->solid;
        }
    }
    return true;
}

void tilemap_free(Tilemap *map)
{
    free(map->tiles);
    free(map->solid);
    map->tiles = NULL;
    map->solid = NULL;
}

void tilemap_draw(const Tilemap *map, Rect view)
{
    /* Convert the view rectangle from pixels to a range of tiles, and clamp
     * it to the map. A 40x25 map has 1000 tiles, but only ~260 are visible:
     * skipping the rest is called "culling". */
    int first_x = (int)floorf(view.x / TILE_SIZE);
    int first_y = (int)floorf(view.y / TILE_SIZE);
    int last_x = (int)floorf((view.x + view.w) / TILE_SIZE);
    int last_y = (int)floorf((view.y + view.h) / TILE_SIZE);
    if (first_x < 0) first_x = 0;
    if (first_y < 0) first_y = 0;
    if (last_x >= map->width) last_x = map->width - 1;
    if (last_y >= map->height) last_y = map->height - 1;

    for (int y = first_y; y <= last_y; y++) {
        for (int x = first_x; x <= last_x; x++) {
            int index = map->tiles[y * map->width + x];
            if (index < 0) continue;  /* empty cell */

            Rect src = rect((index % map->tileset_columns) * TILE_SIZE,
                            (index / map->tileset_columns) * TILE_SIZE,
                            TILE_SIZE, TILE_SIZE);
            Rect dst = rect(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE);
            renderer_draw_sprite(map->tileset, src, dst, COLOR_WHITE);
        }
    }
}

bool tilemap_is_solid(const Tilemap *map, int tile_x, int tile_y)
{
    if (tile_x < 0 || tile_y < 0 || tile_x >= map->width || tile_y >= map->height)
        return true;
    return map->solid[tile_y * map->width + tile_x];
}

/* Check every tile the rectangle touches. The tiny 0.001 keeps a rectangle
 * that ends exactly on a tile edge from counting the next tile too. */
bool tilemap_collides(const Tilemap *map, Rect area)
{
    int first_x = (int)floorf(area.x / TILE_SIZE);
    int first_y = (int)floorf(area.y / TILE_SIZE);
    int last_x = (int)floorf((area.x + area.w - 0.001f) / TILE_SIZE);
    int last_y = (int)floorf((area.y + area.h - 0.001f) / TILE_SIZE);

    for (int y = first_y; y <= last_y; y++)
        for (int x = first_x; x <= last_x; x++)
            if (tilemap_is_solid(map, x, y)) return true;
    return false;
}

float tilemap_pixel_width(const Tilemap *map)  { return (float)(map->width * TILE_SIZE); }
float tilemap_pixel_height(const Tilemap *map) { return (float)(map->height * TILE_SIZE); }
