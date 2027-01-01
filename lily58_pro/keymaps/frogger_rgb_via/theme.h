// SPDX-License-Identifier: GPL-2.0-or-later
//
// What each themes/<name>/theme.c provides
#pragma once

#include "display.h"

typedef struct {
    uint8_t hue;
    uint8_t sat;
} layer_colour_t;

extern const layer_colour_t theme_layer_colours[DYNAMIC_KEYMAP_LAYER_COUNT];

// The character, in the top 36 rows of the everyday screen
void theme_draw_face(const display_state_t *state);

// Full screen, shown when the keyboard is idle until the display turns off
void theme_draw_idle(uint32_t elapsed);

// Full screen, shown at power-on until a key is pressed or the time is up
extern const uint16_t theme_splash_ms;
void                  theme_draw_splash(uint32_t elapsed);
