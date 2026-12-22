#include "sprite.h"

Rect sprite_frame_rect(const Texture *sheet, int frame_w, int frame_h, int index)
{
    int columns = sheet->width / frame_w;
    return rect((index % columns) * frame_w, (index / columns) * frame_h, frame_w, frame_h);
}

Animation animation_make(int first_frame, int frame_count, float seconds_per_frame)
{
    Animation a = { first_frame, frame_count, seconds_per_frame, 0.0f, 0 };
    return a;
}

void animation_update(Animation *anim, float dt)
{
    anim->timer += dt;
    while (anim->timer >= anim->seconds_per_frame) {
        anim->timer -= anim->seconds_per_frame;
        anim->current = (anim->current + 1) % anim->frame_count;
    }
}

void animation_reset(Animation *anim)
{
    anim->timer = 0.0f;
    anim->current = 0;
}

int animation_frame(const Animation *anim)
{
    return anim->first_frame + anim->current;
}
