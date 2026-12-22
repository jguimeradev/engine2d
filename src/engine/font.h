/*
 * font.h - draws text with a built-in 8x8 pixel font.
 *
 * At start-up the 128 ASCII glyphs are painted into one small texture
 * (a "font atlas": 16 columns x 8 rows of 8x8 glyphs). Drawing text is then
 * just drawing one sprite per character, so text batches like everything
 * else.
 */
#ifndef FONT_H
#define FONT_H

#include "vmath.h"
#include <stdbool.h>

#define FONT_GLYPH_SIZE  8
#define FONT_LINE_HEIGHT 10   /* glyph + 2px gap between lines */

bool font_init(void);
void font_shutdown(void);

/* Draws text with its top-left at (x, y). Supports '\n' for new lines. */
void font_draw_text(const char *text, float x, float y, Color color);

/* Same, but only the first `max_chars` characters (typewriter effect). */
void font_draw_text_n(const char *text, int max_chars, float x, float y, Color color);

/* Width in pixels of the longest line. */
float font_text_width(const char *text);

#endif
