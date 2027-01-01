// Copyright 2025 Dasky (@daskygit)
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "print.h"

// QMK Trainer CLI Commands
#define CMD_GET_LED_MAP    0x01  // Return matrix_co mapping
#define CMD_HIGHLIGHT_LEDS 0x02  // Highlight given LED indexes with layer colors
#define CMD_TRAINER_BEGIN  0x03  // Save RGB mode, set backdrop
#define CMD_TRAINER_END    0x04  // Restore RGB mode
#define CMD_OLED_TEXT      0x10  // Display text on OLED
#define CMD_GET_FIRMWARE_INFO 0x20  // Get firmware build info

// Build info - updated on each build
#define TRAINER_FIRMWARE_VERSION "1.0.1"
#define BUILD_TIMESTAMP __DATE__ " " __TIME__

// Forward declaration
void via_custom_value_command_kb(uint8_t *data, uint8_t length);

// Trainer state variables
static uint8_t hilite_leds[20];        // LED indexes to highlight
static uint8_t hilite_count = 0;       // Number of LEDs to highlight
static uint8_t hilite_r = 255;         // Red component
static uint8_t hilite_g = 255;         // Green component
static uint8_t hilite_b = 255;         // Blue component
static uint16_t hilite_duration = 0;   // Duration in milliseconds
static uint32_t hilite_started = 0;    // Timer start
static bool trainer_active = false;    // Trainer mode flag
static uint8_t saved_mode;   // Saved RGB mode


#ifdef OLED_ENABLE
static char oled_buffer[64];           // OLED text buffer
static bool oled_text_active = false; // OLED text mode flag
#endif

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

 [0] = LAYOUT(
  KC_ESC,   KC_1,   KC_2,    KC_3,    KC_4,    KC_5,                     KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_GRV,
  KC_TAB,   KC_P,   KC_W,    KC_R,    KC_A,    KC_F,                     KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_MINS,
  KC_LCTL,  KC_D,   KC_T,    KC_H,    KC_E,    KC_O,                     KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,
  KC_LSFT,  KC_Y,   KC_S,    KC_N,    KC_I,    KC_U, KC_NO,    KC_ENT,   KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, KC_RSFT,
                           KC_NO, OSL(2), MO(4), LT(1,KC_SPC), KC_ENT, MO(2), KC_BSPC, KC_RBRC
),

[1] = LAYOUT(
  _______, KC_6,   KC_7,    KC_8,    KC_9,    KC_0,                     _______, _______, _______, _______, _______, _______,
  KC_F1,   KC_J,   KC_M,    KC_B,    KC_COMM, KC_TAB,                   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,
  KC_GRV,  KC_V,   KC_C,    KC_L,    KC_Z,    KC_Q,                     S(KC_GRV), S(KC_0), S(KC_9), S(KC_8), S(KC_7), S(KC_6),
  _______,  KC_X,   KC_G,    KC_K,    KC_APP,  KC_RGUI, KC_NO,  KC_PDOT, S(KC_BSLS), S(KC_RBRC), S(KC_LBRC), S(KC_EQL), S(KC_MINS), KC_RGUI,
                             KC_NO, _______, _______, _______, _______, MO(3), _______, _______
),


[2] = LAYOUT(
  _______, KC_F1,  _______, _______, _______, _______,                  _______, _______, _______, _______, _______, _______,
  KC_GRV,  KC_SCLN, S(KC_SCLN), S(KC_8), S(KC_7), S(KC_SLSH),          KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_NO,
  TG(0),   S(KC_MINS), S(KC_2), KC_MINS, S(KC_1), KC_SLSH,             KC_RGHT, KC_UP,   KC_DOWN, KC_LEFT, KC_NO,   KC_BSLS,
  TG(2),   S(KC_LBRC), KC_LBRC, S(KC_9), S(KC_COMM), S(KC_QUOT), KC_NO, _______, KC_RBRC, KC_LBRC, KC_EQL,  KC_MINS, S(KC_EQL), KC_NO,
                             KC_NO, _______, _______, LT(3,KC_SPC), _______, _______, _______, _______
),

  [3] = LAYOUT(
  KC_NO,   KC_NO,  KC_NO,   KC_NO,   KC_NO,   KC_NO,                    KC_NO,   S(KC_3), S(KC_4), KC_EQL,  S(KC_EQL), KC_TAB,
  KC_NO,   S(KC_3), S(KC_4), KC_EQL,  S(KC_EQL), KC_TAB,               KC_NO,   S(KC_6), S(KC_GRV), S(KC_BSLS), S(KC_5), KC_BSLS,
  KC_NO,   S(KC_6), S(KC_GRV), S(KC_BSLS), S(KC_5), KC_BSLS,          KC_NO,   S(KC_RBRC), KC_RBRC, S(KC_0), S(KC_DOT), KC_GRV,
  KC_NO,   S(KC_RBRC), KC_RBRC, S(KC_0), S(KC_DOT), KC_GRV, KC_NO, _______, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
                             KC_NO, _______, _______, _______, _______, MO(4), _______, KC_NO
  ),

  [4] = LAYOUT(
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                             _______, _______, _______, _______, _______,  _______, _______, _______
  ),

  [5] = LAYOUT(
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                             _______, _______, _______, _______, _______,  _______, _______, _______
  ),

  [6] = LAYOUT(
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                             _______, _______, _______, _______, _______,  _______, _______, _______
  )
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] =  { ENCODER_CCW_CW(KC_VOLD, KC_VOLU),      ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
    [1] =  { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),      ENCODER_CCW_CW(KC_TRNS, KC_TRNS)},
    [2] =  { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),      ENCODER_CCW_CW(KC_TRNS, KC_TRNS)},
    [3] =  { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),      ENCODER_CCW_CW(KC_TRNS, KC_TRNS)},
    [4] =  { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),      ENCODER_CCW_CW(KC_TRNS, KC_TRNS)},
    [5] =  { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),      ENCODER_CCW_CW(KC_TRNS, KC_TRNS)},
    [6] =  { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),      ENCODER_CCW_CW(KC_TRNS, KC_TRNS)}
};
#endif
// clang-format on

// Console-based trainer commands
void keyboard_post_init_user(void) {
    // Enable debug and console output
    debug_enable = true;
    debug_matrix = false;
    debug_keyboard = false;

    print("QMK Trainer initialized!\n");
    print("Commands: H<leds> = highlight, T = trainer mode, O<text> = OLED\n");
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    return true;
}

// VIA Custom Command Handler (keeping for completeness)
void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
    switch (data[0]) {
        case CMD_GET_LED_MAP: {
            // Send g_led_config.matrix_co mapping back via raw_hid_send
            uint8_t response[32] = {0};
            uint8_t idx = 1; // Skip command byte
            
            // Pack matrix rows and columns with their LED indexes
            for (uint8_t row = 0; row < MATRIX_ROWS && idx < 31; row++) {
                for (uint8_t col = 0; col < MATRIX_COLS && idx < 29; col++) {
                    uint8_t led_idx = g_led_config.matrix_co[row][col];
                    if (led_idx != NO_LED && idx < 29) {
                        response[idx++] = row;
                        response[idx++] = col;
                        response[idx++] = led_idx;
                    }
                }
            }
            response[0] = CMD_GET_LED_MAP; // Echo command
            memcpy(data, response, 32);
            break;
        }
        
        case CMD_HIGHLIGHT_LEDS: {
            if (length >= 3) {
                hilite_count = data[1];
                if (hilite_count > 20) hilite_count = 20; // Limit array bounds
                
                // Copy LED indexes
                for (uint8_t i = 0; i < hilite_count && (2 + i) < length; i++) {
                    hilite_leds[i] = data[2 + i];
                }
                
                // Extract RGB color values (3 bytes after LED indexes)
                if (length >= (2 + hilite_count + 3)) {
                    hilite_r = data[2 + hilite_count];
                    hilite_g = data[2 + hilite_count + 1];
                    hilite_b = data[2 + hilite_count + 2];
                }
                
                // Extract duration (2 bytes at end)
                if (length >= (2 + hilite_count + 5)) {
                    hilite_duration = (data[length - 2]) | (data[length - 1] << 8);
                } else {
                    hilite_duration = 2000; // Default 2 seconds
                }
                
                hilite_started = timer_read32();
            }
            break;
        }
        
        case CMD_TRAINER_BEGIN: {
            trainer_active = true;
            saved_mode = rgb_matrix_get_mode();
            // Set a neutral backdrop mode
            rgb_matrix_mode(RGB_MATRIX_SOLID_COLOR);
            rgb_matrix_sethsv(0, 0, 50); // Low brightness white backdrop
            break;
        }
        
        case CMD_TRAINER_END: {
            trainer_active = false;
            hilite_count = 0; // Clear highlights
            rgb_matrix_mode(saved_mode); // Restore previous mode
#ifdef OLED_ENABLE
            oled_text_active = false; // Clear OLED text
#endif
            break;
        }
        
#ifdef OLED_ENABLE
        case CMD_OLED_TEXT: {
            if (length >= 2) {
                uint8_t text_len = length - 1;
                if (text_len > 63) text_len = 63; // Limit buffer size
                
                memcpy(oled_buffer, &data[1], text_len);
                oled_buffer[text_len] = 0; // Null terminate
                oled_text_active = true;
            }
            break;
        }
#endif

        case CMD_GET_FIRMWARE_INFO: {
            uint8_t response[32] = {0};
            response[0] = CMD_GET_FIRMWARE_INFO; // Echo command

            // Pack version string and build timestamp
            const char* version = TRAINER_FIRMWARE_VERSION;
            const char* timestamp = BUILD_TIMESTAMP;
            uint8_t idx = 1;

            // Copy version (max 8 chars)
            for (uint8_t i = 0; i < 8 && version[i] && idx < 31; i++) {
                response[idx++] = version[i];
            }
            response[idx++] = 0; // Null terminator

            // Copy timestamp (remaining space)
            for (uint8_t i = 0; timestamp[i] && idx < 31; i++) {
                response[idx++] = timestamp[i];
            }

            memcpy(data, response, 32);
            break;
        }
    }
}

// RGB Matrix Indicators for LED highlighting
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    if (hilite_count > 0 && timer_elapsed32(hilite_started) < hilite_duration) {
        for (uint8_t i = 0; i < hilite_count; i++) {
            uint8_t idx = hilite_leds[i];
            if (idx >= led_min && idx < led_max && idx < RGB_MATRIX_LED_COUNT) {
                rgb_matrix_set_color(idx, hilite_r, hilite_g, hilite_b);
            }
        }
        return true; // Return true to indicate we've set custom colors
    }
    return false;
}

// Layer colour themes
//
// Each layer has its own base colour. The selected effect, speed and brightness
// are left alone, so reactive effects keep flowing in the active layer's colour.
// Hue and saturation are 0-255. Keep hues at least 2 * THEME_HUE_SPREAD apart.
typedef struct {
    uint8_t hue;
    uint8_t sat;
} layer_theme_t;

static const layer_theme_t layer_themes[] = {
    [0] = {170, 255}, // Letters: blue
    [1] = {128, 255}, // Space layer: teal
    [2] = {30, 255},  // Symbols: amber
    [3] = {0, 255},   // More symbols: red
    [4] = {85, 255},  // Numbers: green
    [5] = {200, 255}, // F-keys and media: purple
    [6] = {0, 0},     // Spare: white
};
_Static_assert(ARRAY_SIZE(layer_themes) == DYNAMIC_KEYMAP_LAYER_COUNT, "Every layer needs a colour theme");

// How far rainbow effects may drift either side of the layer's hue
#define THEME_HUE_SPREAD 12

#define NO_THEME 0xFF
static uint8_t themed_layer = NO_THEME; // Layer whose colour is currently showing

// Polling, rather than using the layer callbacks, also covers default layer
// changes, lights being switched back on, and the end of trainer mode.
void housekeeping_task_user(void) {
    // The other half receives its colour over the split link
    if (!is_keyboard_master()) return;

    // QMK ignores colour changes while the lights are off
    if (trainer_active || !rgb_matrix_is_enabled()) {
        themed_layer = NO_THEME;
        return;
    }

    uint8_t layer = get_highest_layer(layer_state | default_layer_state);
    if (layer == themed_layer || layer >= ARRAY_SIZE(layer_themes)) return;

    // noeeprom: layer changes are frequent and must not wear the flash
    rgb_matrix_sethsv_noeeprom(layer_themes[layer].hue, layer_themes[layer].sat, rgb_matrix_get_val());
    themed_layer = layer;
}

// Effects that already stay close to the base hue, or that rely on a hue shift
// to make a key press stand out
static bool effect_follows_base_hue(uint8_t mode) {
    switch (mode) {
#ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE
        case RGB_MATRIX_SOLID_REACTIVE:
#endif
#ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_NEXUS
        case RGB_MATRIX_SOLID_REACTIVE_NEXUS:
#endif
#ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTINEXUS
        case RGB_MATRIX_SOLID_REACTIVE_MULTINEXUS:
#endif
#ifdef ENABLE_RGB_MATRIX_HUE_BREATHING
        case RGB_MATRIX_HUE_BREATHING:
#endif
#ifdef ENABLE_RGB_MATRIX_HUE_PENDULUM
        case RGB_MATRIX_HUE_PENDULUM:
#endif
#ifdef ENABLE_RGB_MATRIX_HUE_WAVE
        case RGB_MATRIX_HUE_WAVE:
#endif
            return true;
        default:
            return false;
    }
}

// Overrides QMK's weak hook, which effects use to turn hues into LED colours.
// Rainbow effects sweep the whole colour wheel, which would hide the layer's
// colour, so fold that sweep into a narrow band around it. The fold is a
// triangle wave, so the animation has no visible jump as the hue wraps.
rgb_t rgb_matrix_hsv_to_rgb(hsv_t hsv) {
    if (!effect_follows_base_hue(rgb_matrix_get_mode())) {
        uint8_t base   = rgb_matrix_get_hue();
        uint8_t offset = hsv.h - base;
        int16_t swing  = offset < 64 ? offset : offset < 192 ? 128 - offset : offset - 256; // -64 to 64
        hsv.h          = base + swing * THEME_HUE_SPREAD / 64;
    }
    return hsv_to_rgb(hsv);
}

#ifdef OLED_ENABLE
// OLED Display Handler
bool oled_task_user(void) {
    if (oled_text_active) {
        oled_clear();
        oled_write(oled_buffer, false);
    } else {
        // Default OLED content when not in trainer mode  
        oled_write_P(PSTR("Frogger58\n"), false);
        
        // Show current layer
        oled_write_P(PSTR("Layer: "), false);
        oled_write_char('0' + get_highest_layer(layer_state), false);
        oled_write_P(PSTR("\n"), false);
        
        // Show RGB mode if available
        if (rgb_matrix_is_enabled()) {
            oled_write_P(PSTR("RGB: "), false);
            oled_write_char('0' + rgb_matrix_get_mode(), false);
        }
    }
    return false;
}
#endif
