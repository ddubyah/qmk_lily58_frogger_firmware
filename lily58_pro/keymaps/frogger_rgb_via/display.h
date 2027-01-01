// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// A 32x128 display fitted upright
#define DISPLAY_WIDTH 32
#define DISPLAY_HEIGHT 128
#define DISPLAY_BYTES (DISPLAY_WIDTH * DISPLAY_HEIGHT / 8)

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

// Glyphs outside ASCII. The font has 0-9, A-Z and & ? # % +
enum { GLYPH_NOTE = 1, GLYPH_LOCK, GLYPH_SHIFT, GLYPH_CTRL, GLYPH_ALT, GLYPH_CMD };

typedef struct {
    uint32_t    now; // Milliseconds, drives the animation
    uint8_t     layer;
    const char *symbols; // Two glyphs for the layer, or empty. Set by display.c
    uint8_t     wpm;
    bool        locked; // The layer stays on with no layer key held
    bool        caps;
    bool        typing;
    bool        shift;
    bool        ctrl;
    bool        alt;
    bool        cmd;
} display_state_t;

// Clears the frame and points the canvas at it. The frame is in the page format
// that oled_write_raw() expects.
void display_begin(uint8_t frame[DISPLAY_BYTES]);

// Draws the everyday screen: the theme's character above the layer information
void display_draw_active(const display_state_t *state);

// Drawing tools for themes. Anything outside the display is clipped.
void canvas_pixel(int x, int y, bool on);
void canvas_rect(int x, int y, int w, int h, bool on);
void canvas_glyph(char code, int x, int y, int scale, bool on);
void canvas_text(const char *s, int x, int y, bool on);

// Sprites are rows of text: # is lit, o is forced dark, . leaves what is behind.
// Mirrored sprites hold the left half only.
void canvas_sprite(const char *const *rows, size_t count, int x, int y);
void canvas_mirrored(const char *const *rows, size_t count, int x, int y);
