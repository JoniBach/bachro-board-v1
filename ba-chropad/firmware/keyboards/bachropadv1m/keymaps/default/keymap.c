// Copyright 2026 james
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    /*
     * Row/col -> GPIO confirmed directly from pad.kicad_sch (row/col nets)
     * and cross-checked against the actual copper on the fabricated pad-m
     * PCB. Top/bottom orientation taken from PCB Y coordinates (row 0 =
     * smallest Y = top) -- confirm on hardware and flip if it reads upside
     * down.
     *
     * Bring-up placeholder keymap: plain a-x in matrix reading order, no
     * real layout yet. Row 0 is also the physical push-button of each
     * rotary encoder (encoder + matrix switch share the same physical
     * part) -- silkscreen refs on the actual board are SW1-SW4 for that
     * row, SW62-66/67-71/72-76/78-82 for rows 1-5 (the schematic file was
     * re-annotated to D1-24/SW1-24 after this PCB was fabricated, so the
     * ref designators printed on the board don't match the current
     * schematic -- electrically identical, just a stale silkscreen).
     *
     * ┌───┬───┬───┬───┐
     * │ a │ b │ c │ d │   SW1   SW2   SW3   SW4   (encoder push-buttons)
     * ├───┼───┼───┼───┤
     * │ e │ f │ g │ h │   SW62  SW67  SW72  SW78
     * ├───┼───┼───┼───┤
     * │ i │ j │ k │ l │   SW63  SW68  SW73  SW79
     * ├───┼───┼───┼───┤
     * │ m │ n │ o │ p │   SW64  SW69  SW74  SW80
     * ├───┼───┼───┼───┤
     * │ q │ r │ s │ t │   SW65  SW70  SW75  SW81
     * ├───┼───┼───┼───┤
     * │ u │ v │ w │ x │   SW66  SW71  SW76  SW82
     * └───┴───┴───┴───┘
     */
    [0] = LAYOUT_ortho_6x4(
        KC_A, KC_B, KC_C, KC_D,
        KC_E, KC_F, KC_G, KC_H,
        KC_I, KC_J, KC_K, KC_L,
        KC_M, KC_N, KC_O, KC_P,
        KC_Q, KC_R, KC_S, KC_T,
        KC_U, KC_V, KC_W, KC_X
    )
};

// Shared bring-up debug state, updated by both regular key presses and
// encoder rotation, and displayed on the OLED below.
typedef enum { EVENT_NONE, EVENT_KEY, EVENT_CW, EVENT_CCW } last_event_t;

static last_event_t last_event    = EVENT_NONE;
static uint16_t      last_keycode  = KC_NO;
static uint8_t        last_row      = 0;
static uint8_t        last_col      = 0;
static uint8_t        last_encoder  = 0;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        last_event   = EVENT_KEY;
        last_keycode = keycode;
        last_row     = record->event.key.row;
        last_col     = record->event.key.col;
    }
    return true;
}

// All 4 encoders do the same thing for now: volume. CW = up, CCW = down --
// flip per-encoder later if any of them feel backwards in practice.
bool encoder_update_user(uint8_t index, bool clockwise) {
    tap_code16(clockwise ? KC_VOLU : KC_VOLD);
    last_event   = clockwise ? EVENT_CW : EVENT_CCW;
    last_keycode = clockwise ? KC_VOLU : KC_VOLD;
    last_encoder = index;
    return false;
}

#ifdef OLED_ENABLE
#    include <stdio.h>

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    // Panel is mounted physically reversed on the board (confirmed on
    // hardware), same as bachro-pad-v1's OLED.
    return OLED_ROTATION_180;
}

// Naturalised (typed-character) label for this keymap's small keycode set.
// Not a general keycode-name lookup -- just enough to read the label back
// for the keys actually used here, with sane fallbacks for anything else.
static const char *key_label(uint16_t keycode) {
    static char buf[2];
    if (keycode >= KC_A && keycode <= KC_Z) {
        buf[0] = 'a' + (keycode - KC_A);
        buf[1] = '\0';
        return buf;
    }
    switch (keycode) {
        case KC_NO:   return "-";
        case KC_VOLU: return "Vol+";
        case KC_VOLD: return "Vol-";
        default:      return "?";
    }
}

bool oled_task_user(void) {
    char buf[22];

    if (last_event == EVENT_NONE) {
        oled_write_ln_P(PSTR("bachropad v1m"), false);
        oled_write_ln_P(PSTR("by joni"), false);
        return false;
    }

    const char *event_str;
    switch (last_event) {
        case EVENT_KEY: event_str = "-- KEY PRESS --"; break;
        case EVENT_CW:  event_str = "-- CW ROTATE --"; break;
        case EVENT_CCW: event_str = "-- CCW ROTATE --"; break;
        default:        event_str = ""; break; // unreachable -- EVENT_NONE handled above
    }
    oled_write_ln(event_str, false);

    snprintf(buf, sizeof(buf), "key:  0x%04X\n", last_keycode);
    oled_write(buf, false);

    if (last_event == EVENT_CW || last_event == EVENT_CCW) {
        snprintf(buf, sizeof(buf), "encoder: %u\n", last_encoder);
    } else {
        snprintf(buf, sizeof(buf), "matrix: %u,%u\n", last_row, last_col);
    }
    oled_write(buf, false);

    snprintf(buf, sizeof(buf), "label: %s\n", key_label(last_keycode));
    oled_write(buf, false);

    return false;
}
#endif
