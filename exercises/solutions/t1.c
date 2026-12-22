/* t1.c - do two rectangles overlap?   (stop 1: structs) */
#include <stdbool.h>
#include <stdio.h>

typedef struct { float x, y, w, h; } Rect;

static bool overlaps(Rect a, Rect b)
{
    return a.x < b.x + b.w && a.x + a.w > b.x &&
           a.y < b.y + b.h && a.y + a.h > b.y;
}

int main(void)
{
    Rect box     = {  0,  0, 10, 10 };
    Rect inside  = {  5,  5, 10, 10 };
    Rect touches = { 10,  0, 10, 10 };   /* shares an edge, no more */
    Rect far     = { 50, 50, 10, 10 };

    printf("inside:  %d\n", overlaps(box, inside));
    printf("touches: %d\n", overlaps(box, touches));
    printf("far:     %d\n", overlaps(box, far));
    return 0;
}
