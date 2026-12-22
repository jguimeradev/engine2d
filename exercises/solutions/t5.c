/* t5.c - a treasure hunt in the terminal   (stop 5: tile maps, malloc)
 * Type w a s d and press Enter. You may type several letters at once. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const MAP[] = {
    "##########",
    "#@..#...$#",
    "#.#.#.##.#",
    "#.#...#..#",
    "##########",
};

int main(void)
{
    int width = (int)strlen(MAP[0]);
    int height = sizeof MAP / sizeof MAP[0];
    char *cells = malloc((size_t)width * height);
    if (!cells) return 1;

    int px = 0, py = 0, steps = 0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            char c = MAP[y][x];
            if (c == '@') { px = x; py = y; c = '.'; }
            cells[y * width + x] = c;
        }
    }

    for (;;) {
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++)
                putchar(x == px && y == py ? '@' : cells[y * width + x]);
            putchar('\n');
        }
        if (cells[py * width + px] == '$') {
            printf("Treasure found in %d steps!\n", steps);
            break;
        }

        int c;
        do c = getchar(); while (c == '\n');
        if (c == EOF || c == 'q') break;

        int nx = px + (c == 'd') - (c == 'a');
        int ny = py + (c == 's') - (c == 'w');
        if ((nx != px || ny != py) && cells[ny * width + nx] != '#') {
            px = nx;
            py = ny;
            steps++;
        }
    }

    free(cells);
    return 0;
}
