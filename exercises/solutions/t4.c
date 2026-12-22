/* t4.c - how long does the camera take?   (stop 4: smoothing) */
#include <math.h>
#include <stdio.h>

static int updates_to_arrive(float smoothing)
{
    const float dt = 1.0f / 60.0f, goal = 100;
    float camera = 0;
    int updates = 0;

    while (goal - camera >= 1) {      /* until less than 1 px is missing */
        float t = 1 - expf(-smoothing * dt);
        camera += (goal - camera) * t;
        updates++;
        if (updates <= 5) printf("  update %d: %.1f\n", updates, camera);
    }
    return updates;
}

int main(void)
{
    printf("smoothing 10\n");
    printf("  arrived after %d updates\n", updates_to_arrive(10));
    printf("smoothing 2\n");
    printf("  arrived after %d updates\n", updates_to_arrive(2));
    return 0;
}
