#include "font.h"
#include "renderer.h"
#include "font8x8_basic.h"  /* char font8x8_basic[128][8]: one byte per row */

#define ATLAS_COLS 16
#define ATLAS_ROWS 8
#define ATLAS_W (ATLAS_COLS * FONT_GLYPH_SIZE)  /* 128 */
#define ATLAS_H (ATLAS_ROWS * FONT_GLYPH_SIZE)  /* 64  */

static Texture font_texture;

bool font_init(void)
{
    static unsigned char pixels[ATLAS_W * ATLAS_H * 4];

    for (int c = 0; c < 128; c++) {
        int cell_x = (c % ATLAS_COLS) * FONT_GLYPH_SIZE;
        int cell_y = (c / ATLAS_COLS) * FONT_GLYPH_SIZE;

        for (int y = 0; y < 8; y++) {
            unsigned char row_bits = (unsigned char)font8x8_basic[c][y];
            for (int x = 0; x < 8; x++) {
                /* In this font, bit 0 is the LEFTMOST pixel of the row. */
                int on = (row_bits >> x) & 1;
                unsigned char *p = &pixels[((cell_y + y) * ATLAS_W + (cell_x + x)) * 4];
                p[0] = p[1] = p[2] = 255;   /* white, so tint picks the color */
                p[3] = on ? 255 : 0;        /* alpha: visible or transparent  */
            }
        }
    }

    font_texture = texture_from_pixels(pixels, ATLAS_W, ATLAS_H);
    return font_texture.id != 0;
}

void font_shutdown(void)
{
    texture_free(&font_texture);
}

void font_draw_text_n(const char *text, int max_chars, float x, float y, Color color)
{
    float cursor_x = x;
    for (int i = 0; text[i] && i < max_chars; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '\n') {
            cursor_x = x;
            y += FONT_LINE_HEIGHT;
            continue;
        }
        if (c >= 128) c = '?';

        Rect src = rect((c % ATLAS_COLS) * FONT_GLYPH_SIZE, (c / ATLAS_COLS) * FONT_GLYPH_SIZE,
                        FONT_GLYPH_SIZE, FONT_GLYPH_SIZE);
        Rect dst = rect(cursor_x, y, FONT_GLYPH_SIZE, FONT_GLYPH_SIZE);
        renderer_draw_sprite(&font_texture, src, dst, color);
        cursor_x += FONT_GLYPH_SIZE;
    }
}

void font_draw_text(const char *text, float x, float y, Color color)
{
    font_draw_text_n(text, 1 << 30, x, y, color);
}

float font_text_width(const char *text)
{
    int longest = 0, current = 0;
    for (const char *p = text; *p; p++) {
        if (*p == '\n') current = 0;
        else if (++current > longest) longest = current;
    }
    return (float)(longest * FONT_GLYPH_SIZE);
}
