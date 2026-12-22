/*
 * camera.h - decides which part of the world is on screen.
 *
 * The camera follows a target (usually the player) but stops at the map
 * edges, so the player never sees the void outside the world.
 */
#ifndef CAMERA_H
#define CAMERA_H

#include "vmath.h"

typedef struct {
    Vec2  position;          /* world pixel at the top-left of the screen */
    float view_w, view_h;    /* screen size in world pixels               */
} Camera;

/* Center on `target`, clamped to a world of world_w x world_h pixels.
 * `smoothing` 0 = snap instantly; larger values glide (try 8-12). */
void camera_follow(Camera *cam, Vec2 target, float world_w, float world_h,
                   float smoothing, float dt);

Rect camera_view(const Camera *cam);

#endif
