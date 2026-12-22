/* t2.c - the time jar without a window   (stop 2: fixed timestep) */
#include <stdio.h>

#define DT (1.0f / 60.0f)

int main(void)
{
    float frames[] = { 0.040f, 0.005f, 0.008f, 0.030f };  /* seconds */
    int count = sizeof frames / sizeof frames[0];
    float jar = 0;

    for (int i = 0; i < count; i++) {
        int updates = 0;
        jar += frames[i];
        while (jar >= DT) {
            updates++;
            jar -= DT;
        }
        printf("frame %d: %d updates, %.4f s left\n", i + 1, updates, jar);
    }
    return 0;
}
