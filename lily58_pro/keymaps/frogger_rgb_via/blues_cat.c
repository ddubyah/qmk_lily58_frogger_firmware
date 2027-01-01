// SPDX-License-Identifier: GPL-2.0-or-later
//
// A blues cat in a hat and dark glasses. The active layer shows as symbols in
// the lenses and as a name below. The cat nods while you type, sings on Caps
// Lock or Shift, and sleeps when the keyboard is idle.

#include "blues_cat.h"

#include <stddef.h>
#include <string.h>

#define HEAD_ROWS 30
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

// Glyphs outside ASCII
enum { GLYPH_NOTE = 1, GLYPH_LOCK, GLYPH_SHIFT, GLYPH_CTRL, GLYPH_ALT, GLYPH_CMD };

// 8 pixels tall, one byte per column, lowest bit at the top
typedef struct {
    char    code;
    uint8_t width;
    uint8_t columns[7];
} glyph_t;

typedef struct {
    char name[4];
    char lenses[3]; // One glyph per lens, or empty for a plain glint
} layer_face_t;

static const layer_face_t layer_faces[] = {
    [0] = {"ABC", ""},                            // Letters
    [1] = {"XYZ", "XZ"},                          // The other letters
    [2] = {"SYM", "&?"},                          // Symbols and page keys
    [3] = {"SY+", "#%"},                          // The other symbols
    [4] = {"NUM", "42"},                          // Number pad and arrows
    [5] = {"FN", {GLYPH_NOTE, GLYPH_NOTE, '\0'}}, // F-keys and media
    [6] = {"L6", ""},                             // Spare
};

static const uint32_t head_cool[HEAD_ROWS] = {
    0x003C3C00, // ..........####....####..........
    0x0043C200, // .........#....####....#.........
    0x20400204, // ..#......#............#......#..
    0x3080010C, // ..##....#..............#....##..
    0x3880011C, // ..###...#..............#...###..
    0x2C800134, // ..#.##..#..............#..##.#..
    0x26FFFF64, // ..#..##.################.##..#..
    0x22FFFF44, // ..#...#.################.#...#..
    0x7FFFFFFE, // .##############################.
    0x80000001, // #..............................#
    0x80000001, // #..............................#
    0x7FFFFFFE, // .##############################.
    0x3FFFFFFC, // ..############################..
    0x00000000, // ................................
    0x00000000, // ................................
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x3007E00C, // ..##.........######.........##..
    0x380FF01C, // ..###.......########.......###..
    0x3FFFFFFC, // ..############################..
    0xA3FC3FC5, // #.#...########....########...#.#
    0x3FFE7FFC, // ..#############..#############..
    0xC7F66FE3, // ##...#######.##..##.#######...##
    0x1FF99FF8, // ...##########..##..##########...
    0x0FFFFFF0, // ....########################....
    0x07FFFFE0, // .....######################.....
    0x01FFFF80, // .......##################.......
};

static const uint32_t head_singing[HEAD_ROWS] = {
    0x003C3C00, // ..........####....####..........
    0x0043C200, // .........#....####....#.........
    0x20400204, // ..#......#............#......#..
    0x3080010C, // ..##....#..............#....##..
    0x3880011C, // ..###...#..............#...###..
    0x2C800134, // ..#.##..#..............#..##.#..
    0x26FFFF64, // ..#..##.################.##..#..
    0x22FFFF44, // ..#...#.################.#...#..
    0x7FFFFFFE, // .##############################.
    0x80000001, // #..............................#
    0x80000001, // #..............................#
    0x7FFFFFFE, // .##############################.
    0x3FFFFFFC, // ..############################..
    0x00000000, // ................................
    0x00000000, // ................................
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x3007E00C, // ..##.........######.........##..
    0x380FF01C, // ..###.......########.......###..
    0x3FFFFFFC, // ..############################..
    0xA3FC3FC5, // #.#...########....########...#.#
    0x3FF81FFC, // ..###########......###########..
    0xC7F00FE3, // ##...#######........#######...##
    0x1FF00FF8, // ...#########........#########...
    0x0FF3CFF0, // ....########..####..########....
    0x07F00FE0, // .....#######........#######.....
    0x01FFFF80, // .......##################.......
};

static const uint32_t head_asleep[HEAD_ROWS] = {
    0x003C3C00, // ..........####....####..........
    0x0043C200, // .........#....####....#.........
    0x20400204, // ..#......#............#......#..
    0x3080010C, // ..##....#..............#....##..
    0x3880011C, // ..###...#..............#...###..
    0x2C800134, // ..#.##..#..............#..##.#..
    0x26FFFF64, // ..#..##.################.##..#..
    0x22FFFF44, // ..#...#.################.#...#..
    0x7FFFFFFE, // .##############################.
    0x80000001, // #..............................#
    0x80000001, // #..............................#
    0x7FFFFFFE, // .##############################.
    0x3FFFFFFC, // ..############################..
    0x3FFFFFFC, // ..############################..
    0x3DEFF7BC, // ..####.####.########.####.####..
    0x3E1FF87C, // ..#####....##########....#####..
    0x3FFFFFFC, // ..############################..
    0x00000000, // ................................
    0x00000000, // ................................
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0x2003C004, // ..#...........####...........#..
    0xA003C005, // #.#...........####...........#.#
    0x3007E00C, // ..##.........######.........##..
    0xF80FF01F, // #####.......########.......#####
    0x1FFFFFF8, // ...##########################...
    0x0FFFFFF0, // ....########################....
    0x07FFFFE0, // .....######################.....
    0x01FFFF80, // .......##################.......
};

static const glyph_t glyphs[] = {
    {'0', 5, {0x3E, 0x51, 0x49, 0x45, 0x3E}},
    {'1', 5, {0x00, 0x42, 0x7F, 0x40, 0x00}},
    {'2', 5, {0x72, 0x49, 0x49, 0x49, 0x46}},
    {'3', 5, {0x21, 0x41, 0x49, 0x4D, 0x33}},
    {'4', 5, {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'5', 5, {0x27, 0x45, 0x45, 0x45, 0x39}},
    {'6', 5, {0x3C, 0x4A, 0x49, 0x49, 0x31}},
    {'7', 5, {0x41, 0x21, 0x11, 0x09, 0x07}},
    {'8', 5, {0x36, 0x49, 0x49, 0x49, 0x36}},
    {'9', 5, {0x46, 0x49, 0x49, 0x29, 0x1E}},
    {'A', 5, {0x7C, 0x12, 0x11, 0x12, 0x7C}},
    {'B', 5, {0x7F, 0x49, 0x49, 0x49, 0x36}},
    {'C', 5, {0x3E, 0x41, 0x41, 0x41, 0x22}},
    {'D', 5, {0x7F, 0x41, 0x41, 0x41, 0x3E}},
    {'F', 5, {0x7F, 0x09, 0x09, 0x09, 0x01}},
    {'H', 5, {0x7F, 0x08, 0x08, 0x08, 0x7F}},
    {'K', 5, {0x7F, 0x08, 0x14, 0x22, 0x41}},
    {'L', 5, {0x7F, 0x40, 0x40, 0x40, 0x40}},
    {'M', 5, {0x7F, 0x02, 0x1C, 0x02, 0x7F}},
    {'N', 5, {0x7F, 0x04, 0x08, 0x10, 0x7F}},
    {'O', 5, {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'P', 5, {0x7F, 0x09, 0x09, 0x09, 0x06}},
    {'S', 5, {0x26, 0x49, 0x49, 0x49, 0x32}},
    {'U', 5, {0x3F, 0x40, 0x40, 0x40, 0x3F}},
    {'W', 5, {0x3F, 0x40, 0x38, 0x40, 0x3F}},
    {'X', 5, {0x63, 0x14, 0x08, 0x14, 0x63}},
    {'Y', 5, {0x03, 0x04, 0x78, 0x04, 0x03}},
    {'Z', 5, {0x61, 0x59, 0x49, 0x4D, 0x43}},
    {'&', 5, {0x36, 0x49, 0x56, 0x20, 0x50}},
    {'?', 5, {0x02, 0x01, 0x59, 0x09, 0x06}},
    {'#', 5, {0x14, 0x7F, 0x14, 0x7F, 0x14}},
    {'%', 5, {0x23, 0x13, 0x08, 0x64, 0x62}},
    {'+', 5, {0x08, 0x08, 0x3E, 0x08, 0x08}},
    {GLYPH_NOTE, 5, {0x30, 0x38, 0x1F, 0x02, 0x0C}},
    {GLYPH_LOCK, 5, {0x78, 0x7E, 0x79, 0x7E, 0x78}},
    {GLYPH_SHIFT, 5, {0x0C, 0x06, 0x7F, 0x06, 0x0C}},
    {GLYPH_CTRL, 5, {0x10, 0x08, 0x04, 0x08, 0x10}},
    {GLYPH_ALT, 5, {0x02, 0x04, 0x18, 0x22, 0x22}},
    {GLYPH_CMD, 7, {0x22, 0x55, 0x3E, 0x14, 0x3E, 0x55, 0x22}},
};

static uint8_t *canvas;

static void pixel(int x, int y, bool on) {
    if (x < 0 || x >= BLUES_CAT_WIDTH || y < 0 || y >= BLUES_CAT_HEIGHT) return;
    uint8_t *byte = &canvas[x + (y / 8) * BLUES_CAT_WIDTH];
    uint8_t  bit  = 1 << (y % 8);
    *byte         = on ? *byte | bit : *byte & ~bit;
}

static void rect(int x, int y, int w, int h, bool on) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) pixel(x + i, y + j, on);
    }
}

static void glyph(char code, int x, int y, int scale, bool on) {
    for (size_t g = 0; g < ARRAY_LEN(glyphs); g++) {
        if (glyphs[g].code != code) continue;
        for (int i = 0; i < glyphs[g].width; i++) {
            for (int j = 0; j < 8; j++) {
                if (glyphs[g].columns[i] >> j & 1) rect(x + i * scale, y + j * scale, scale, scale, on);
            }
        }
        return;
    }
}

static void text(const char *s, int x, int y, bool on) {
    for (; *s; s++, x += 6) glyph(*s, x, y, 1, on);
}

static void head(const blues_cat_t *cat, int y) {
    bool            singing = cat->caps || cat->shift;
    const uint32_t *sprite  = cat->asleep ? head_asleep : singing ? head_singing : head_cool;
    for (int j = 0; j < HEAD_ROWS; j++) {
        for (int x = 0; x < 32; x++) {
            if (sprite[j] >> (31 - x) & 1) pixel(x, y + j, true);
        }
    }
    if (cat->asleep) return;

    const char *lenses = layer_faces[cat->layer].lenses;
    if (lenses[0]) {
        glyph(lenses[0], 7, y + 14, 1, true);
        glyph(lenses[1], 20, y + 14, 1, true);
        return;
    }

    // A glint that slides across the lenses while typing
    static const uint8_t stripes[] = {0, 1, 3};
    int                  glint     = cat->typing ? cat->now / 200 % 14 : 3;
    if (glint >= 12) return;
    for (int lens = 4; lens <= 18; lens += 14) {
        for (int j = 0; j < 5; j++) {
            for (size_t s = 0; s < ARRAY_LEN(stripes); s++) {
                int x = lens + glint - j + stripes[s];
                if (x > lens && x < lens + 9) pixel(x, y + 15 + j, true);
            }
        }
    }
}

// HOLD, LOCK or CAPS
static void status_strip(const blues_cat_t *cat, int y) {
    if (!cat->layer && !cat->caps) return;
    rect(0, y, 32, 11, true);
    if (!cat->layer) {
        text("CAPS", 4, y + 2, false);
    } else if (cat->locked) {
        glyph(GLYPH_LOCK, 1, y + 2, 1, false);
        text("LOCK", 8, y + 2, false);
    } else {
        rect(1, y + 1, 30, 9, false);
        text("HOLD", 4, y + 2, true);
    }
}

static void typing_speed(uint8_t wpm, int y) {
    char digits[4];
    int  n = 0;
    if (wpm >= 100) digits[n++] = '0' + wpm / 100;
    if (wpm >= 10) digits[n++] = '0' + wpm / 10 % 10;
    digits[n++] = '0' + wpm % 10;
    digits[n]   = '\0';
    text(digits, 17 - n * 3, y, true);
    text("WPM", 7, y + 10, true);
}

static void modifiers(const blues_cat_t *cat) {
    const struct {
        bool on;
        char code;
    } mods[] = {{cat->shift, GLYPH_SHIFT}, {cat->ctrl, GLYPH_CTRL}, {cat->alt, GLYPH_ALT}, {cat->cmd, GLYPH_CMD}};
    for (int i = 0; i < 4; i++) {
        bool wide = mods[i].code == GLYPH_CMD;
        if (mods[i].on) {
            rect(i * 8, 118, wide ? 8 : 7, 10, true);
            glyph(mods[i].code, i * 8 + !wide, 119, 1, false);
        } else {
            pixel(i * 8 + 3, 126, true);
        }
    }
}

void blues_cat_draw(uint8_t frame[BLUES_CAT_BYTES], const blues_cat_t *state) {
    blues_cat_t cat = *state;
    if (cat.layer >= ARRAY_LEN(layer_faces)) cat.layer = ARRAY_LEN(layer_faces) - 1;

    canvas = frame;
    memset(frame, 0, BLUES_CAT_BYTES);

    if (cat.asleep) {
        head(&cat, 0);
        for (int i = 0; i <= (int)(cat.now / 1000 % 3); i++) glyph('Z', 3 + i * 9, 48 - i * 4, 1, true);
    } else {
        head(&cat, cat.typing && cat.now % 500 < 250 ? 1 : 0);
        const char *name = layer_faces[cat.layer].name;
        int         x    = 16 - (int)(strlen(name) * 11 - 1) / 2;
        for (; *name; name++, x += 11) glyph(*name, x, 38, 2, true);
        status_strip(&cat, 58);
        if (cat.layer) {
            glyph('0' + cat.layer, 11, 82, 2, true);
        } else {
            typing_speed(cat.wpm, 84);
        }
    }
    modifiers(&cat);
}
