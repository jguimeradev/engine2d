/* t6.c - a letter made of bits   (stop 6: fonts) */
#include <stdio.h>

int main(void)
{
    /* The A of the engine's font: 8 rows, one byte per row. */
    unsigned char letter[8] = { 0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00 };

    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++)
            putchar((letter[y] >> x) & 1 ? '#' : '.');   /* bit 0 = left */
        putchar('\n');
    }
    return 0;
}
