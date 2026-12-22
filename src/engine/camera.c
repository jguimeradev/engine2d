#include "camera.h"

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void camera_follow(Camera *cam, Vec2 target, float world_w, float world_h,
                   float smoothing, float dt)
{
    Vec2 goal = vec2(target.x - cam->view_w * 0.5f, target.y - cam->view_h * 0.5f);

    /* Keep the view inside the world. If the world is smaller than the
     * screen, center it instead. */
    goal.x = world_w > cam->view_w ? clampf(goal.x, 0, world_w - cam->view_w)
                                   : (world_w - cam->view_w) * 0.5f;
    goal.y = world_h > cam->view_h ? clampf(goal.y, 0, world_h - cam->view_h)
                                   : (world_h - cam->view_h) * 0.5f;

    if (smoothing <= 0.0f) {
        cam->position = goal;
    } else {
        /* Move a fraction of the remaining distance each update
         * ("exponential smoothing"): fast when far, gentle when close. */
        float t = 1.0f - expf(-smoothing * dt);
        cam->position = vec2_add(cam->position, vec2_scale(vec2_sub(goal, cam->position), t));
    }
}

Rect camera_view(const Camera *cam)
{
    return rect(cam->position.x, cam->position.y, cam->view_w, cam->view_h);
}
