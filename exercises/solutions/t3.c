/* t3.c - pressed, held, released   (stop 3: input)
 * Each character is one update: '#' = key down, '.' = key up. */
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    const char *key = "..###..#.";
    bool before = false;

    for (int i = 0; key[i] != '\0'; i++) {
        bool now = (key[i] == '#');
        if (now && !before) printf("update %d: pressed\n", i);
        if (!now && before) printf("update %d: released\n", i);
        before = now;                 /* the job of input_end_update() */
    }
    return 0;
}
