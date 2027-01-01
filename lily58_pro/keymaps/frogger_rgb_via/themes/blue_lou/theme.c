// SPDX-License-Identifier: GPL-2.0-or-later
//
// Blue Lou 58: a blues cat in a hat and dark glasses. He nods while you type,
// sings on Shift, plays harmonica on Caps Lock, and takes the stage when idle.

#include "theme.h"

// Hue and saturation are 0-255. Keep hues at least 24 apart, as rainbow effects
// drift up to 12 either side of the layer's hue.
const layer_colour_t theme_layer_colours[DYNAMIC_KEYMAP_LAYER_COUNT] = {
    [0] = {170, 255}, // Letters: blue
    [1] = {128, 255}, // Space layer: teal
    [2] = {30, 255},  // Symbols: amber
    [3] = {0, 255},   // More symbols: red
    [4] = {85, 255},  // Numbers: green
    [5] = {200, 255}, // F-keys and media: purple
    [6] = {0, 0},     // Spare: white
};

// Art: # is lit, o is forced dark, . leaves what is behind it

// Left half of the face, mirrored to make the right half
static const char *const head_cool[] = {
    "..........####..",
    ".........#....##",
    "..#......#......",
    "..##....#.......",
    "..###...#.......",
    "..#.##..#.......",
    "..#..##.########",
    "..#...#.########",
    ".###############",
    "#...............",
    "#...............",
    ".###############",
    "..##############",
    "................",
    "................",
    "..#...........##",
    "..#...........##",
    "..#...........##",
    "..#...........##",
    "..#...........##",
    "..##.........###",
    "..###.......####",
    "..##############",
    "#.#...########..",
    "..#############.",
    "##...#######.##.",
    "...##########..#",
    "....############",
    ".....###########",
    ".......#########",
};

static const char *const head_singing[] = {
    "..........####..",
    ".........#....##",
    "..#......#......",
    "..##....#.......",
    "..###...#.......",
    "..#.##..#.......",
    "..#..##.########",
    "..#...#.########",
    ".###############",
    "#...............",
    "#...............",
    ".###############",
    "..##############",
    "................",
    "................",
    "..#...........##",
    "..#...........##",
    "..#...........##",
    "..#...........##",
    "..#...........##",
    "..##.........###",
    "..###.......####",
    "..##############",
    "#.#...########..",
    "..###########...",
    "##...#######....",
    "...#########....",
    "....########..##",
    ".....#######....",
    ".......#########",
};

// Paws and harmonica, drawn over the mouth
static const char *const harmonica[] = {
    "...ooooooooooooo",
    "..o####o########",
    "..######o#o#o#o#",
    "..######o#o#o#o#",
    "..######o#######",
    "..o####ooooooooo",
    "...oooo.........",
};

// Suit, tie and raised sleeves, for the full figure
static const char *const body[] = {
    "..#oooo#...####o",
    "..#oooo#....###o",
    "..#oooo#o#..###o",
    "..#oooo#oo#.###o",
    "..#oooo#ooo#.##o",
    "..#oooo#oooo#.#o",
    "..#oooo#ooooo##o",
    "..#oooo#oooooo#o",
    "..#oooo#ooooooo#",
    "..#oooo#oooooooo",
    "..#oooo#oooooo#o",
    "..##oo##oooooooo",
    "...####ooooooooo",
    "......#ooooooooo",
    "......#ooooooo#o",
    "......#ooooooooo",
    "......#ooooooooo",
    "......##########",
};

static const char *const word_blue[] = {
    "######..##......##...##.#######",
    "######..##......##...##.#######",
    "##...##.##......##...##.##.....",
    "##...##.##......##...##.##.....",
    "##...##.##......##...##.##.....",
    "##...##.##......##...##.##.....",
    "######..##......##...##.#####..",
    "######..##......##...##.#####..",
    "##...##.##......##...##.##.....",
    "##...##.##......##...##.##.....",
    "##...##.##......##...##.##.....",
    "##...##.##......##...##.##.....",
    "######..#######..#####..#######",
    "######..#######..#####..#######",
};

static const char *const word_lou[] = {
    "##.......#####..##...##",
    "##.......#####..##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "##......##...##.##...##",
    "#######..#####...#####.",
    "#######..#####...#####.",
};

static const char *const word_58[] = {
    "#######..#####.",
    "#######..#####.",
    "##......##...##",
    "##......##...##",
    "######..##...##",
    "######..##...##",
    ".....##..#####.",
    ".....##..#####.",
    ".....##.##...##",
    ".....##.##...##",
    "##...##.##...##",
    "##...##.##...##",
    ".#####...#####.",
    ".#####...#####.",
};

#define BEAT_MS 500

static void glint(int y, int position) {
    static const uint8_t stripes[] = {0, 1, 3};
    for (int lens = 4; lens <= 18; lens += 14) {
        for (int j = 0; j < 5; j++) {
            for (size_t s = 0; s < ARRAY_LEN(stripes); s++) {
                int x = lens + position - j + stripes[s];
                if (x > lens && x < lens + 9) canvas_pixel(x, y + 15 + j, true);
            }
        }
    }
}

static void head(int y, bool singing) {
    if (singing) {
        canvas_mirrored(head_singing, ARRAY_LEN(head_singing), 0, y);
    } else {
        canvas_mirrored(head_cool, ARRAY_LEN(head_cool), 0, y);
    }
}

// Slides from side to side on the beat
static void play_harmonica(int y, uint32_t now) {
    canvas_mirrored(harmonica, ARRAY_LEN(harmonica), now / BEAT_MS % 2 ? 1 : -1, y + 23);
}

void theme_draw_face(const display_state_t *state) {
    bool beat = state->now % BEAT_MS < BEAT_MS / 2;
    int  y    = (state->typing || state->caps) && beat ? 1 : 0;

    head(y, state->shift && !state->caps);
    if (state->caps) play_harmonica(y, state->now);

    if (state->symbols[0]) {
        canvas_glyph(state->symbols[0], 7, y + 14, 1, true);
        canvas_glyph(state->symbols[1], 20, y + 14, 1, true);
    } else if (state->caps) {
        canvas_glyph(GLYPH_NOTE, state->now / BEAT_MS % 2 ? 20 : 7, y + 14, 1, true);
    } else {
        glint(y, state->typing ? state->now / 200 % 14 : 3);
    }
}

// The full figure on stage, playing to an empty room
void theme_draw_idle(uint32_t elapsed) {
    static const int8_t sway[] = {0, 1, 2, 1, 0, -1, -2, -1};
    const int           top    = 50;
    int                 beat   = elapsed % BEAT_MS < BEAT_MS / 2 ? 1 : 0;

    // Notes drift up from the harmonica
    for (int i = 0; i < 3; i++) {
        int rise = (elapsed / 60 + i * 18) % 54;
        canvas_glyph(GLYPH_NOTE, 4 + i * 9 + sway[(rise / 4 + i * 3) % 8], top - 8 - rise, 1, true);
    }

    // Tail, curling at the tip
    for (int i = 0; i < 14; i++) {
        int x = 24 + (i < 6 ? i : 5) + sway[(elapsed / 125 + i / 3) % 8] * i / 14 - (i > 11 ? i - 11 : 0);
        canvas_rect(x, top + 62 - i, 2, 2, true);
    }

    // Trousers, white socks and shoes. The right foot taps.
    for (int leg = 0; leg < 2; leg++) {
        int x = leg ? 17 : 7;
        int h = leg && beat ? 11 : 13;
        int y = top + 48;
        canvas_rect(x, y, 8, h, true);
        canvas_rect(x + 1, y, 6, h - 1, false);
        canvas_rect(x + 2, y + h + 1, 4, 2, true);
        canvas_rect(leg ? x : x - 3, y + h + 3, 11, 4, true);
        canvas_rect(leg ? x + 1 : x - 2, y + h + 4, 9, 2, false);
    }
    canvas_rect(0, top + 69, 32, 1, true);

    canvas_mirrored(body, ARRAY_LEN(body), 0, top + 30);
    head(top + beat, false);
    play_harmonica(top + beat, elapsed);
    glint(top + beat, elapsed / 150 % 28);
}

// He rises into place, then his name lands a word at a time
const uint16_t theme_splash_ms = 3000;

void theme_draw_splash(uint32_t elapsed) {
    int y = elapsed < 800 ? 128 - (int)elapsed * 128 / 800 : 0;
    head(y, false);
    if (elapsed >= 2000) glint(y, (elapsed - 2000) / 60);
    if (elapsed >= 1000) canvas_sprite(word_blue, ARRAY_LEN(word_blue), 0, 42);
    if (elapsed >= 1300) canvas_sprite(word_lou, ARRAY_LEN(word_lou), 4, 62);
    if (elapsed >= 1600) canvas_sprite(word_58, ARRAY_LEN(word_58), 8, 90);
}
