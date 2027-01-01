// Copyright 2025 Dasky (@daskygit)
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "print.h"
#include "display.h"
#include "theme.h"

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
  // Letters
  [0] = LAYOUT(
    KC_ESC,       KC_LSFT,      KC_TAB,       KC_LCTL,      KC_LALT,      KC_LGUI,                                  KC_6,         KC_7,         KC_8,         KC_9,         KC_0,         KC_GRV,
    MC_3,         KC_P,         KC_W,         KC_R,         KC_A,         KC_F,                                     KC_Y,         KC_U,         KC_I,         KC_O,         KC_P,         KC_MINS,
    MC_2,         KC_D,         KC_T,         KC_H,         KC_E,         KC_O,                                     KC_H,         KC_J,         KC_K,         KC_L,         KC_SCLN,      KC_QUOT,
    KC_LSFT,      KC_Y,         KC_S,         KC_N,         KC_I,         KC_U,         TT(3),        KC_RBRC,      KC_N,         KC_M,         KC_COMM,      KC_DOT,       KC_SLSH,      KC_RSFT,
                                              KC_ENT,       TT(2),        TT(4),        LT(1,KC_SPC), KC_ENT,       MO(2),        KC_BSPC,      KC_RGUI
  ),

  // The other letters (hold Space)
  [1] = LAYOUT(
    _______,    KC_H,       KC_J,       KC_K,       KC_L,       _______,                            _______,    _______,    _______,    _______,    _______,    _______,
    _______,    KC_J,       KC_M,       KC_B,       KC_QUOT,    KC_TAB,                             KC_F7,      KC_F8,      KC_F9,      KC_F10,     KC_F11,     KC_F12,
    _______,    KC_V,       KC_C,       KC_L,       KC_Z,       KC_Q,                               S(KC_6),    S(KC_7),    S(KC_8),    S(KC_9),    S(KC_0),    S(KC_GRV),
    KC_CAPS,    KC_X,       KC_G,       KC_K,       S(KC_QUOT), KC_BSPC,    MO(5),      _______,    KC_RGUI,    S(KC_MINS), S(KC_EQL),  S(KC_LBRC), S(KC_RBRC), S(KC_BSLS),
                                        KC_PDOT,    KC_COMM,    _______,    _______,    _______,    MO(3),      _______,    _______
  ),

  // Symbols and page keys
  [2] = LAYOUT(
    _______,    KC_HOME,    KC_PGDN,    KC_PGUP,    KC_END,     MC_1,                               _______,    _______,    _______,    _______,    _______,    _______,
    _______,    KC_SCLN,    S(KC_SCLN), S(KC_8),    S(KC_7),    S(KC_SLSH),                         KC_6,       KC_7,       KC_8,       KC_9,       KC_0,       _______,
    TG(0),      S(KC_MINS), S(KC_2),    KC_MINS,    S(KC_1),    KC_SLSH,                            XXXXXXX,    KC_LEFT,    KC_DOWN,    KC_UP,      KC_RGHT,    XXXXXXX,
    TG(2),      S(KC_LBRC), KC_LBRC,    S(KC_9),    S(KC_COMM), S(KC_QUOT), _______,    _______,    S(KC_EQL),  KC_MINS,    KC_EQL,     KC_LBRC,    KC_RBRC,    KC_BSLS,
                                        _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______
  ),

  // The other symbols
  [3] = LAYOUT(
    _______,    _______,    _______,    _______,    _______,    _______,                            XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    _______,    S(KC_3),    S(KC_4),    KC_EQL,     S(KC_EQL),  KC_TAB,                             XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    _______,    S(KC_6),    S(KC_GRV),  S(KC_BSLS), S(KC_5),    KC_BSLS,                            XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    _______,    S(KC_RBRC), KC_RBRC,    S(KC_0),    S(KC_DOT),  KC_GRV,     TO(0),      XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
                                        _______,    _______,    _______,    _______,    _______,    MO(4),      _______,    _______
  ),

  // Number pad and arrows
  [4] = LAYOUT(
    _______,      KC_LEFT,      KC_DOWN,      KC_UP,        KC_RGHT,      XXXXXXX,                                  XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,
    _______,      S(KC_8),      KC_7,         KC_8,         KC_9,         KC_PMNS,                                  XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,
    _______,      KC_SLSH,      KC_4,         KC_5,         KC_6,         KC_PPLS,                                  XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,
    _______,      KC_0,         KC_1,         KC_2,         KC_3,         KC_PDOT,      _______,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,      XXXXXXX,
                                              _______,      _______,      _______,      LT(1,KC_SPC), _______,      _______,      _______,      _______
  ),

  // F-keys and media
  [5] = LAYOUT(
    XXXXXXX, KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,                     XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
    XXXXXXX, KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,                    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
    XXXXXXX, KC_VOLD, KC_MPRV, KC_MPLY, KC_MNXT, KC_VOLU,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
    XXXXXXX, XXXXXXX, KC_MRWD, DF(0),   KC_MFFD, _______, _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                               _______, _______, _______, _______, _______, _______, _______, _______
  ),

  // Spare
  [6] = LAYOUT(
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                               _______, _______, _______, _______, _______, _______, _______, _______
  ),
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

// Default VIA macros, in macro order from MC_0. VIA stores macros apart from the
// keymap and clears them whenever it loads the defaults above, so put them back.
static const char default_macros[] =
    "[CMD, KC_LSFT, KC_GRV]" "\0"
    SS_DOWN(X_LSFT) SS_DOWN(X_LGUI) SS_DOWN(X_GRV) SS_UP(X_GRV) SS_UP(X_LGUI) SS_UP(X_LSFT) "\0"
    SS_DOWN(X_LGUI) SS_DOWN(X_LALT) SS_DOWN(X_H) SS_UP(X_H) SS_UP(X_LALT) SS_UP(X_LGUI) "\0"
    SS_DOWN(X_LGUI) SS_DOWN(X_LSFT) SS_DOWN(X_J) SS_UP(X_J) SS_UP(X_LSFT) SS_UP(X_LGUI) "\0"
    SS_DOWN(X_TAB) SS_DOWN(X_RGUI) SS_UP(X_RGUI) SS_UP(X_TAB) "\0";

static bool restore_macros = false;

// VIA resets its stored keys and macros when the build date changes, which would
// lose VIA edits whenever a different theme is flashed. Remember the keymap
// version instead, and reset only when that changes.
#define KEYMAP_ID (0x46520000UL | KEYMAP_VERSION) // "FR", to spot firmware without this check

// Runs just before VIA checks its storage and loads the defaults
void via_init_kb(void) {
    uint32_t stored = eeconfig_read_user();
    if (stored == KEYMAP_ID) {
        via_eeprom_set_valid(true);
    } else if (stored >> 16 == KEYMAP_ID >> 16) {
        via_eeprom_set_valid(false);
    }
    restore_macros = !eeconfig_is_enabled();
}

// Console-based trainer commands
void keyboard_post_init_user(void) {
    if (restore_macros) {
        dynamic_keymap_macro_set_buffer(0, sizeof(default_macros), (uint8_t *)default_macros);
    }
    eeconfig_update_user(KEYMAP_ID);

    // Enable debug and console output
    debug_enable = true;
    debug_matrix = false;
    debug_keyboard = false;

    print("QMK Trainer initialized!\n");
    print("Commands: H<leds> = highlight, T = trainer mode, O<text> = OLED\n");
}

// Layers whose key is physically held, so the display can tell held from locked
static layer_state_t held_layers = 0;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    uint8_t layer;
    switch (keycode) {
        case QK_MOMENTARY ... QK_MOMENTARY_MAX:
            layer = QK_MOMENTARY_GET_LAYER(keycode);
            break;
        case QK_LAYER_TAP_TOGGLE ... QK_LAYER_TAP_TOGGLE_MAX:
            layer = QK_LAYER_TAP_TOGGLE_GET_LAYER(keycode);
            break;
        case QK_LAYER_TAP ... QK_LAYER_TAP_MAX:
            layer = QK_LAYER_TAP_GET_LAYER(keycode);
            break;
        default:
            return true;
    }
    if (record->event.pressed) {
        held_layers |= (layer_state_t)1 << layer;
    } else {
        held_layers &= ~((layer_state_t)1 << layer);
    }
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

// Layer colours
//
// Each layer has its own base colour, set by the theme. The selected effect,
// speed and brightness are left alone, so reactive effects keep flowing in the
// active layer's colour.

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
    if (layer == themed_layer || layer >= DYNAMIC_KEYMAP_LAYER_COUNT) return;

    // noeeprom: layer changes are frequent and must not wear the flash
    rgb_matrix_sethsv_noeeprom(theme_layer_colours[layer].hue, theme_layer_colours[layer].sat, rgb_matrix_get_val());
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
#define FRAME_MS 50
#define IDLE_MS 20000

static void draw_display(void) {
    static uint8_t  frame[DISPLAY_BYTES];
    static uint32_t started_at = 0;
    static uint32_t drawn_at   = 0;
    static bool     drawn      = false;
    static bool     splash     = true;

    uint32_t now  = timer_read32();
    uint32_t idle = last_input_activity_elapsed();
    // Any change turns the display back on, so stop just before it times out
    if (idle + 1000 > OLED_TIMEOUT) return;

    if (!drawn) started_at = now;
    if (!drawn || now - drawn_at >= FRAME_MS) {
        uint32_t running = now - started_at;
        if (running >= theme_splash_ms || idle < running) splash = false;

        display_begin(frame);
        if (splash) {
            theme_draw_splash(running);
        } else if (idle >= IDLE_MS) {
            theme_draw_idle(idle - IDLE_MS);
        } else {
            uint8_t         mods  = get_mods() | get_oneshot_mods();
            uint8_t         layer = get_highest_layer(layer_state | default_layer_state);
            display_state_t state = {
                .now    = now,
                .layer  = layer,
                .wpm    = get_current_wpm(),
                .locked = !(held_layers & ((layer_state_t)1 << layer)),
                .caps   = host_keyboard_led_state().caps_lock,
                .typing = idle < 1000,
                .shift  = mods & MOD_MASK_SHIFT,
                .ctrl   = mods & MOD_MASK_CTRL,
                .alt    = mods & MOD_MASK_ALT,
                .cmd    = mods & MOD_MASK_GUI,
            };
            display_draw_active(&state);
        }
        drawn_at = now;
        drawn    = true;
    }
    // Write on every pass, as the shared Mechboards code also prints to the
    // buffer. Only bytes that differ are sent to the display.
    oled_write_raw((const char *)frame, sizeof(frame));
}

// OLED Display Handler
bool oled_task_user(void) {
    // The right half keeps the standard Mechboards speed and RGB screen
    if (!is_keyboard_master()) return true;

    if (oled_text_active) {
        static uint32_t written_at = 0;
        if (timer_elapsed32(written_at) >= FRAME_MS) {
            written_at = timer_read32();
            oled_clear();
            oled_write(oled_buffer, false);
        }
    } else {
        draw_display();
    }
    return false;
}
#endif
