/*
 * renderer.h - draws textured rectangles ("sprites") with OpenGL.
 *
 * KEY IDEAS
 *
 * 1. Virtual resolution. The game draws on a small canvas (e.g. 320x180)
 *    and the renderer scales it up by a whole number (x4 for 1280x720) so
 *    pixel art stays sharp. Black bars fill any leftover space.
 *
 * 2. Camera. The game world can be much bigger than the screen. The camera
 *    position is the world pixel shown at the top-left of the screen.
 *    Set it to (0,0) to draw UI that should not scroll.
 *
 * 3. Batching. Asking the GPU to draw is slow per call, but drawing many
 *    triangles in one call is fast. So draw_sprite() only appends 4
 *    vertices to an array. The array is sent in one go ("flushed") when the
 *    texture changes, the array is full, the camera moves or the frame ends.
 *    Tip: draw everything that uses the same texture together.
 */
#ifndef RENDERER_H
#define RENDERER_H

#include "texture.h"
#include "vmath.h"
#include <stdbool.h>

bool renderer_init(int virtual_w, int virtual_h);   /* called by the engine */
void renderer_shutdown(void);                       /* called by the engine */
void renderer_begin(int window_w, int window_h);    /* called by the engine */
void renderer_end(void);                            /* called by the engine */

void renderer_set_camera(Vec2 top_left);
Vec2 renderer_get_camera(void);
int  renderer_virtual_width(void);
int  renderer_virtual_height(void);
int  renderer_draw_calls(void);  /* GPU draw calls last frame (for debugging) */

/* Draw the part `src` of a texture (in texture pixels) into `dst` (in world
 * pixels). `tint` multiplies the colors: COLOR_WHITE = unchanged. */
void renderer_draw_sprite(const Texture *texture, Rect src, Rect dst, Color tint);

/* Solid / outlined rectangles, handy for UI and debug drawing. */
void renderer_draw_rect(Rect dst, Color color);
void renderer_draw_rect_outline(Rect dst, float thickness, Color color);

#endif
