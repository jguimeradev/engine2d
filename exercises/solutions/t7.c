/* t7.c - the renderer's two ideas, without a graphics card   (stop 7) */
#include <stdio.h>

/* World pixel -> the card's -1..1 range. */
static float to_clip(float x, float camera, float width)
{
    return 2 * (x - camera) / width - 1;
}

/* One draw call for each run of equal letters. */
static int count_draws(const char *textures)
{
    int draws = 0;
    for (int i = 0; textures[i] != '\0'; i++)
        if (i == 0 || textures[i] != textures[i - 1]) draws++;
    return draws;
}

int main(void)
{
    printf("x 0,   camera 0:   %.2f\n", to_clip(0, 0, 320));
    printf("x 160, camera 0:   %.2f\n", to_clip(160, 0, 320));
    printf("x 336, camera 184: %.2f\n", to_clip(336, 184, 320));

    /* T = tiles, C = characters, F = font */
    printf("TTTTCCFTT: %d draws\n", count_draws("TTTTCCFTT"));
    printf("TTTTTTCCF: %d draws\n", count_draws("TTTTTTCCF"));
    printf("TCTCTCTCF: %d draws\n", count_draws("TCTCTCTCF"));
    return 0;
}
