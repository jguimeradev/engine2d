/*
 * texture.h - images living on the GPU.
 *
 * A Texture is just an OpenGL handle (id) plus its size. To draw one, pass
 * it to renderer_draw_sprite().
 */
#ifndef TEXTURE_H
#define TEXTURE_H

typedef struct {
    unsigned int id;  /* OpenGL texture name; 0 means "failed / empty" */
    int width, height;
} Texture;

/* Load a PNG/JPG/BMP... file. On failure prints why and returns id == 0. */
Texture texture_load(const char *path);

/* Upload raw RGBA pixels (4 bytes per pixel, rows top to bottom). */
Texture texture_from_pixels(const unsigned char *rgba, int width, int height);

void texture_free(Texture *texture);

#endif
