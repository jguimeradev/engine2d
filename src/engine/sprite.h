/*
 * sprite.h - spritesheets and frame animation.
 *
 * A spritesheet is one image holding many same-sized frames in a grid.
 * Frames are numbered left to right, top to bottom:
 *
 *     +---+---+---+---+
 *     | 0 | 1 | 2 | 3 |
 *     +---+---+---+---+
 *     | 4 | 5 | 6 | 7 |   ...
 *
 * An Animation is just "start at frame F, play N frames, each lasting T
 * seconds, then loop". The game decides which frame number to draw.
 */
#ifndef SPRITE_H
#define SPRITE_H

#include "texture.h"
#include "vmath.h"

/* The source rectangle of frame `index` in a sheet of frame_w x frame_h. */
Rect sprite_frame_rect(const Texture *sheet, int frame_w, int frame_h, int index);

typedef struct {
    int   first_frame;
    int   frame_count;
    float seconds_per_frame;
    float timer;          /* time spent on the current frame */
    int   current;        /* 0 .. frame_count-1              */
} Animation;

Animation animation_make(int first_frame, int frame_count, float seconds_per_frame);
void      animation_update(Animation *anim, float dt);
void      animation_reset(Animation *anim);
int       animation_frame(const Animation *anim);  /* absolute frame number */

#endif
