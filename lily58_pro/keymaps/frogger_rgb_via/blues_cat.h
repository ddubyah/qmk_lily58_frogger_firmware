// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <stdbool.h>
#include <stdint.h>

// The cat is drawn for a 32x128 display fitted upright
#define BLUES_CAT_WIDTH 32
#define BLUES_CAT_HEIGHT 128
#define BLUES_CAT_BYTES (BLUES_CAT_WIDTH * BLUES_CAT_HEIGHT / 8)

typedef struct {
    uint32_t now; // Milliseconds, drives the animation
    uint8_t  layer;
    uint8_t  wpm;
    bool     locked; // The layer stays on with no layer key held
    bool     caps;
    bool     typing;
    bool     asleep;
    bool     shift;
    bool     ctrl;
    bool     alt;
    bool     cmd;
} blues_cat_t;

// Draws a whole frame in the page format that oled_write_raw() expects
void blues_cat_draw(uint8_t frame[BLUES_CAT_BYTES], const blues_cat_t *cat);
