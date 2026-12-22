#!/usr/bin/env python3
"""
Generates placeholder pixel art for the demo game, using only Python's
standard library (no Pillow needed).

    python3 tools/make_assets.py

Creates:
    assets/tileset.png     8 tiles of 16x16 in one row (grass, flowers, path,
                           water, tree, wall, roof, door)
    assets/characters.png  4 characters. Each one is a block of 4 rows
                           (facing down, up, left, right) x 4 walk frames.

Replace these files with your own art any time: as long as you keep the same
layout, the game will pick them up.
"""
import os
import random
import struct
import zlib

T = 16  # tile / frame size in pixels


# --------------------------------------------------------------------------
# A tiny RGBA image class and a PNG writer
# --------------------------------------------------------------------------
class Image:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.px = [(0, 0, 0, 0)] * (w * h)

    def set(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            if len(c) == 3:
                c = (*c, 255)
            self.px[y * self.w + x] = c

    def get(self, x, y):
        return self.px[y * self.w + x]

    def rect(self, x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.set(xx, yy, c)

    def save(self, path):
        raw = b""
        for y in range(self.h):
            raw += b"\x00"  # filter type "none" for this row
            for x in range(self.w):
                raw += bytes(self.get(x, y))

        def chunk(tag, data):
            body = tag + data
            return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

        png = b"\x89PNG\r\n\x1a\n"
        png += chunk(b"IHDR", struct.pack(">IIBBBBB", self.w, self.h, 8, 6, 0, 0, 0))
        png += chunk(b"IDAT", zlib.compress(raw, 9))
        png += chunk(b"IEND", b"")
        with open(path, "wb") as f:
            f.write(png)


def shade(c, amount):
    return tuple(max(0, min(255, v + amount)) for v in c[:3])


# --------------------------------------------------------------------------
# Tiles
# --------------------------------------------------------------------------
GRASS = (88, 164, 76)


def tile_grass(img, ox, rng):
    img.rect(ox, 0, T, T, GRASS)
    for _ in range(14):
        x, y = rng.randrange(T), rng.randrange(T)
        img.set(ox + x, y, shade(GRASS, rng.choice([-24, -14, 16])))


def tile_flowers(img, ox, rng):
    tile_grass(img, ox, rng)
    for (x, y), c in zip([(3, 3), (11, 5), (6, 11), (12, 12)],
                         [(230, 70, 80), (250, 220, 80), (250, 250, 250), (230, 70, 80)]):
        img.set(ox + x, y, c)
        img.set(ox + x + 1, y, c)
        img.set(ox + x, y + 1, c)
        img.set(ox + x + 1, y + 1, c)


def tile_path(img, ox, rng):
    base = (200, 172, 116)
    img.rect(ox, 0, T, T, base)
    for _ in range(18):
        img.set(ox + rng.randrange(T), rng.randrange(T), shade(base, rng.choice([-30, -18, 14])))


def tile_water(img, ox, rng):
    base = (60, 118, 204)
    img.rect(ox, 0, T, T, base)
    for y in (3, 9, 14):
        start = rng.randrange(0, 8)
        for x in range(start, start + 6):
            img.set(ox + x, y, shade(base, 50))


def tile_tree(img, ox, rng):
    tile_grass(img, ox, rng)
    img.rect(ox + 6, 11, 4, 5, (110, 70, 40))  # trunk
    dark, light = (30, 104, 48), (60, 140, 70)
    for y in range(T):
        for x in range(T):
            dx, dy = x - 7.5, y - 6.5
            d = dx * dx + dy * dy
            if d < 42:
                img.set(ox + x, y, light if (dx + dy < -3 and d < 25) else dark)
            elif d < 50:
                img.set(ox + x, y, (20, 70, 32))  # outline


def tile_wall(img, ox, rng):
    base = (150, 150, 160)
    img.rect(ox, 0, T, T, base)
    for y in (0, 5, 10, 15):
        img.rect(ox, y, T, 1, shade(base, -45))  # mortar lines
    for row, y in enumerate((0, 5, 10)):
        offset = 0 if row % 2 == 0 else 4
        for x in range(offset, T, 8):
            img.rect(ox + x, y, 1, 5, shade(base, -45))


def tile_roof(img, ox, rng):
    base = (170, 60, 50)
    img.rect(ox, 0, T, T, base)
    for y in range(0, T, 4):
        img.rect(ox, y + 3, T, 1, shade(base, -50))
        img.rect(ox, y, T, 1, shade(base, 25))


def tile_door(img, ox, rng):
    tile_wall(img, ox, rng)
    img.rect(ox + 3, 2, 10, 14, (90, 55, 30))
    img.rect(ox + 4, 3, 8, 13, (130, 82, 45))
    img.set(ox + 10, 9, (240, 210, 90))  # door knob


def make_tileset():
    tiles = [tile_grass, tile_flowers, tile_path, tile_water,
             tile_tree, tile_wall, tile_roof, tile_door]
    img = Image(T * len(tiles), T)
    for i, fn in enumerate(tiles):
        fn(img, i * T, random.Random(i + 1))
    return img


# --------------------------------------------------------------------------
# Characters
# --------------------------------------------------------------------------
DOWN, UP, LEFT, RIGHT = range(4)
SKIN = (240, 200, 160)
OUTLINE = (30, 24, 30)

CHARACTERS = [
    # (hair,          shirt,           pants)
    ((110, 70, 40),   (60, 100, 210),  (50, 50, 80)),    # 0: player
    ((30, 30, 30),    (70, 160, 80),   (90, 70, 50)),    # 1: villager
    ((200, 200, 200), (130, 70, 160),  (100, 50, 130)),  # 2: elder
    ((200, 150, 50),  (190, 50, 50),   (60, 60, 60)),    # 3: guard
]


def draw_character(img, ox, oy, facing, frame, hair, shirt, pants):
    # Legs: on frames 1 and 3 one leg is lifted to make a walk cycle.
    left_len = 2 if frame == 1 else 3
    right_len = 2 if frame == 3 else 3
    if facing in (LEFT, RIGHT):
        img.rect(ox + 6, oy + 12, 2, left_len, pants)
        img.rect(ox + 8, oy + 12, 2, right_len, pants)
    else:
        img.rect(ox + 5, oy + 12, 2, left_len, pants)
        img.rect(ox + 9, oy + 12, 2, right_len, pants)

    # Body and arms.
    img.rect(ox + 4, oy + 8, 8, 4, shirt)
    if facing in (DOWN, UP):
        img.rect(ox + 3, oy + 9, 1, 2, SKIN)
        img.rect(ox + 12, oy + 9, 1, 2, SKIN)

    # Head.
    img.rect(ox + 5, oy + 2, 6, 6, SKIN)
    img.rect(ox + 5, oy + 2, 6, 2, hair)
    if facing == UP:
        img.rect(ox + 5, oy + 2, 6, 5, hair)
    elif facing == DOWN:
        img.set(ox + 6, oy + 5, OUTLINE)
        img.set(ox + 9, oy + 5, OUTLINE)
    elif facing == LEFT:
        img.rect(ox + 9, oy + 2, 2, 4, hair)
        img.set(ox + 6, oy + 5, OUTLINE)
    elif facing == RIGHT:
        img.rect(ox + 5, oy + 2, 2, 4, hair)
        img.set(ox + 9, oy + 5, OUTLINE)

    # 1px dark outline around everything drawn so far.
    solid = {(x, y) for y in range(T) for x in range(T) if img.get(ox + x, oy + y)[3] == 255}
    for y in range(T):
        for x in range(T):
            if (x, y) in solid:
                continue
            if any((x + dx, y + dy) in solid for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                img.set(ox + x, oy + y, OUTLINE)

    # Soft shadow under the feet (semi-transparent).
    for x in range(4, 12):
        if img.get(ox + x, oy + 15)[3] == 0:
            img.set(ox + x, oy + 15, (0, 0, 0, 70))


def make_characters():
    img = Image(T * 4, T * 4 * len(CHARACTERS))
    for c, (hair, shirt, pants) in enumerate(CHARACTERS):
        for facing in range(4):
            for frame in range(4):
                draw_character(img, frame * T, (c * 4 + facing) * T,
                               facing, frame, hair, shirt, pants)
    return img


if __name__ == "__main__":
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
    os.makedirs(root, exist_ok=True)
    make_tileset().save(os.path.join(root, "tileset.png"))
    make_characters().save(os.path.join(root, "characters.png"))
    print("wrote assets/tileset.png and assets/characters.png")
