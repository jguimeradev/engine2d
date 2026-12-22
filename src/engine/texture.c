#include "texture.h"
#include "gl.h"
#include <stdio.h>

/* stb_image is a single-header library: exactly ONE .c file must define
 * STB_IMAGE_IMPLEMENTATION before including it to get the actual code.
 * We silence its warnings because it is not our code. */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#include "stb_image.h"
#pragma GCC diagnostic pop

Texture texture_from_pixels(const unsigned char *rgba, int width, int height)
{
    Texture t = { 0, width, height };

    glGenTextures(1, &t.id);
    glBindTexture(GL_TEXTURE_2D, t.id);

    /* NEAREST filtering keeps pixel art crisp instead of blurry when scaled. */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    return t;
}

Texture texture_load(const char *path)
{
    int width, height, channels;
    /* The last argument (4) forces RGBA output whatever the file contains. */
    unsigned char *pixels = stbi_load(path, &width, &height, &channels, 4);
    if (!pixels) {
        fprintf(stderr, "texture_load: cannot load '%s': %s\n", path, stbi_failure_reason());
        Texture empty = { 0, 0, 0 };
        return empty;
    }

    Texture t = texture_from_pixels(pixels, width, height);
    stbi_image_free(pixels);
    return t;
}

void texture_free(Texture *texture)
{
    if (texture->id) glDeleteTextures(1, &texture->id);
    texture->id = 0;
}
