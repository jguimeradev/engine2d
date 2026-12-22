/*
 * vmath.h - tiny math helpers: 2D vectors, rectangles and colors.
 *
 * Everything is "static inline" so this header needs no .c file.
 * All positions in the engine are in PIXELS, with (0,0) at the top-left
 * and Y growing downwards (the same as most image editors).
 */
#ifndef VMATH_H
#define VMATH_H

#include <math.h>
#include <stdbool.h>

typedef struct { float x, y; } Vec2;
typedef struct { float x, y, w, h; } Rect;     /* x,y = top-left corner */
typedef struct { float r, g, b, a; } Color;    /* each channel 0.0 - 1.0 */

/* ---- Vec2 --------------------------------------------------------------- */

static inline Vec2 vec2(float x, float y) { Vec2 v = { x, y }; return v; }
static inline Vec2 vec2_add(Vec2 a, Vec2 b) { return vec2(a.x + b.x, a.y + b.y); }
static inline Vec2 vec2_sub(Vec2 a, Vec2 b) { return vec2(a.x - b.x, a.y - b.y); }
static inline Vec2 vec2_scale(Vec2 v, float s) { return vec2(v.x * s, v.y * s); }
static inline float vec2_length(Vec2 v) { return sqrtf(v.x * v.x + v.y * v.y); }

/* Returns a vector pointing the same way with length 1 (or zero if v is zero).
 * Used so that moving diagonally isn't faster than moving straight. */
static inline Vec2 vec2_normalize(Vec2 v)
{
    float len = vec2_length(v);
    return len > 0.0f ? vec2_scale(v, 1.0f / len) : v;
}

/* ---- Rect --------------------------------------------------------------- */

static inline Rect rect(float x, float y, float w, float h) { Rect r = { x, y, w, h }; return r; }

/* Axis-Aligned Bounding Box (AABB) test: do two rectangles overlap? */
static inline bool rect_overlaps(Rect a, Rect b)
{
    return a.x < b.x + b.w && a.x + a.w > b.x &&
           a.y < b.y + b.h && a.y + a.h > b.y;
}

static inline bool rect_contains(Rect r, Vec2 p)
{
    return p.x >= r.x && p.x < r.x + r.w && p.y >= r.y && p.y < r.y + r.h;
}

static inline Vec2 rect_center(Rect r) { return vec2(r.x + r.w * 0.5f, r.y + r.h * 0.5f); }

/* ---- Color -------------------------------------------------------------- */

/* Build a color from 0-255 values, which are easier to pick by hand. */
static inline Color rgba(int r, int g, int b, int a)
{
    Color c = { r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f };
    return c;
}

#define COLOR_WHITE  ((Color){ 1.0f, 1.0f, 1.0f, 1.0f })
#define COLOR_BLACK  ((Color){ 0.0f, 0.0f, 0.0f, 1.0f })

#endif
