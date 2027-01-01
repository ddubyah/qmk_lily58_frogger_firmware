// SPDX-License-Identifier: GPL-2.0-or-later
//
// The parts of the display that every theme shares: drawing tools, layer names,
// the HOLD, LOCK and CAPS strip, typing speed and modifiers.

#include "display.h"
#include "theme.h"

#include <string.h>

// 8 pixels tall, one byte per column, lowest bit at the top
typedef struct {
    char    code;
    uint8_t width;
    uint8_t columns[7];
} glyph_t;

typedef struct {
    char name[4];
    char symbols[3]; // Two glyphs for the character to show, or empty
} layer_label_t;

static const layer_label_t layer_labels[] = {
    [0] = {"ABC", ""},                            // Letters
    [1] = {"XYZ", "XZ"},                          // The other letters
    [2] = {"SYM", "&?"},                          // Symbols and page keys
    [3] = {"SY+", "#%"},                          // The other symbols
    [4] = {"NUM", "42"},                          // Number pad and arrows
    [5] = {"FN", {GLYPH_NOTE, GLYPH_NOTE, '\0'}}, // F-keys and media
    [6] = {"L6", ""},                             // Spare
};
_Static_assert(ARRAY_LEN(layer_labels) == DYNAMIC_KEYMAP_LAYER_COUNT, "Every layer needs a label");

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
    {'E', 5, {0x7F, 0x49, 0x49, 0x49, 0x41}},
    {'F', 5, {0x7F, 0x09, 0x09, 0x09, 0x01}},
    {'G', 5, {0x3E, 0x41, 0x41, 0x51, 0x73}},
    {'H', 5, {0x7F, 0x08, 0x08, 0x08, 0x7F}},
    {'I', 5, {0x00, 0x41, 0x7F, 0x41, 0x00}},
    {'J', 5, {0x20, 0x40, 0x41, 0x3F, 0x01}},
    {'K', 5, {0x7F, 0x08, 0x14, 0x22, 0x41}},
    {'L', 5, {0x7F, 0x40, 0x40, 0x40, 0x40}},
    {'M', 5, {0x7F, 0x02, 0x1C, 0x02, 0x7F}},
    {'N', 5, {0x7F, 0x04, 0x08, 0x10, 0x7F}},
    {'O', 5, {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'P', 5, {0x7F, 0x09, 0x09, 0x09, 0x06}},
    {'Q', 5, {0x3E, 0x41, 0x51, 0x21, 0x5E}},
    {'R', 5, {0x7F, 0x09, 0x19, 0x29, 0x46}},
    {'S', 5, {0x26, 0x49, 0x49, 0x49, 0x32}},
    {'T', 5, {0x03, 0x01, 0x7F, 0x01, 0x03}},
    {'U', 5, {0x3F, 0x40, 0x40, 0x40, 0x3F}},
    {'V', 5, {0x1F, 0x20, 0x40, 0x20, 0x1F}},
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

void canvas_pixel(int x, int y, bool on) {
    if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) return;
    uint8_t *byte = &canvas[x + (y / 8) * DISPLAY_WIDTH];
    uint8_t  bit  = 1 << (y % 8);
    *byte         = on ? *byte | bit : *byte & ~bit;
}

void canvas_rect(int x, int y, int w, int h, bool on) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) canvas_pixel(x + i, y + j, on);
    }
}

void canvas_glyph(char code, int x, int y, int scale, bool on) {
    for (size_t g = 0; g < ARRAY_LEN(glyphs); g++) {
        if (glyphs[g].code != code) continue;
        for (int i = 0; i < glyphs[g].width; i++) {
            for (int j = 0; j < 8; j++) {
                if (glyphs[g].columns[i] >> j & 1) canvas_rect(x + i * scale, y + j * scale, scale, scale, on);
            }
        }
        return;
    }
}

void canvas_text(const char *s, int x, int y, bool on) {
    for (; *s; s++, x += 6) canvas_glyph(*s, x, y, 1, on);
}

static void sprite(const char *const *rows, size_t count, int x, int y, bool mirrored) {
    for (size_t j = 0; j < count; j++) {
        int width = strlen(rows[j]);
        for (int i = 0; i < width; i++) {
            char c = rows[j][i];
            if (c == '.') continue;
            canvas_pixel(x + i, y + j, c == '#');
            if (mirrored) canvas_pixel(x + 2 * width - 1 - i, y + j, c == '#');
        }
    }
}

void canvas_sprite(const char *const *rows, size_t count, int x, int y) {
    sprite(rows, count, x, y, false);
}

void canvas_mirrored(const char *const *rows, size_t count, int x, int y) {
    sprite(rows, count, x, y, true);
}

// HOLD, LOCK or CAPS
static void status_strip(const display_state_t *state, int y) {
    if (!state->layer && !state->caps) return;
    canvas_rect(0, y, 32, 11, true);
    if (!state->layer) {
        canvas_text("CAPS", 4, y + 2, false);
    } else if (state->locked) {
        canvas_glyph(GLYPH_LOCK, 1, y + 2, 1, false);
        canvas_text("LOCK", 8, y + 2, false);
    } else {
        canvas_rect(1, y + 1, 30, 9, false);
        canvas_text("HOLD", 4, y + 2, true);
    }
}

static void typing_speed(uint8_t wpm, int y) {
    char digits[4];
    int  n = 0;
    if (wpm >= 100) digits[n++] = '0' + wpm / 100;
    if (wpm >= 10) digits[n++] = '0' + wpm / 10 % 10;
    digits[n++] = '0' + wpm % 10;
    digits[n]   = '\0';
    canvas_text(digits, 17 - n * 3, y, true);
    canvas_text("WPM", 7, y + 10, true);
}

static void modifiers(const display_state_t *state) {
    const struct {
        bool on;
        char code;
    } mods[] = {{state->shift, GLYPH_SHIFT}, {state->ctrl, GLYPH_CTRL}, {state->alt, GLYPH_ALT}, {state->cmd, GLYPH_CMD}};
    for (int i = 0; i < 4; i++) {
        bool wide = mods[i].code == GLYPH_CMD;
        if (mods[i].on) {
            canvas_rect(i * 8, 118, wide ? 8 : 7, 10, true);
            canvas_glyph(mods[i].code, i * 8 + !wide, 119, 1, false);
        } else {
            canvas_pixel(i * 8 + 3, 126, true);
        }
    }
}

void display_begin(uint8_t frame[DISPLAY_BYTES]) {
    canvas = frame;
    memset(frame, 0, DISPLAY_BYTES);
}

void display_draw_active(const display_state_t *input) {
    display_state_t state = *input;
    if (state.layer >= ARRAY_LEN(layer_labels)) state.layer = ARRAY_LEN(layer_labels) - 1;
    state.symbols = layer_labels[state.layer].symbols;

    theme_draw_face(&state);

    const char *name = layer_labels[state.layer].name;
    int         x    = 16 - (int)(strlen(name) * 11 - 1) / 2;
    for (; *name; name++, x += 11) canvas_glyph(*name, x, 38, 2, true);
    status_strip(&state, 58);
    if (state.layer) {
        canvas_glyph('0' + state.layer, 11, 82, 2, true);
    } else {
        typing_speed(state.wpm, 84);
    }
    modifiers(&state);
}
