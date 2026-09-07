// Copyright 2026 james
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "split_util.h"

// Split bring-up test + OLED experiment: two identical bachropadv1m
// boards docked together over the shared 4-pin magnetic pogo connector
// (GND/VCC/SDA/SCL), using only SDA (GP28) as a PIO-based serial link --
// see keymap.json. Role (master/peripheral) is decided at runtime by
// usb_detect: whichever board has its own USB cable plugged in becomes
// master. Same firmware image flashed to both boards.
//
// No LAYOUT_ macro here -- matrix_size (keymap.json) doubles MATRIX_ROWS
// from 6 to 12 for the combined board, and this keyboard has no premade
// layout macro for the doubled size. Rows 0-5 = this board's own matrix,
// rows 6-11 = whatever the *other* docked board reports over the split
// link -- which physical board that is depends on which one enumerates
// USB.
//
// This is a fork of the confirmed-working keymaps/split_test, specifically
// to try re-enabling the OLED (features.oled: true here, false there).
// keymaps/split_test itself is deliberately left untouched/working as a
// fallback -- the OLED and this split link share the exact same two
// wires (GP28/GP29) on this hardware (there's no separate local I2C0 bus
// the parent README's domain model calls for), so this is genuinely
// unverified: real I2C traffic to the SSD1306 and the PIO-based serial
// link both want GP28, and nothing here does anything special to keep
// them from colliding -- this keymap just turns OLED back on as-is (same
// oled_init_user/oled_task_user shape as the default keymap) and lets
// hardware testing show what actually happens, rather than writing
// speculative pin-remuxing mitigation code for a hazard that might not
// even bite in practice at these refresh rates. If it visibly glitches
// (either the display or the link), that's the answer, and the mitigation
// (manually toggling GP28's function between I2C and PIO around each
// use) becomes the next real step instead of a guess.
//
// This board's own keys use plain a-x (same as the default keymap); the
// far board's relayed keys use digits/symbols (1234567890-=) so a press
// is unambiguous about which physical board it came from while testing.
// (Originally F13-F24 -- switched because those type no visible
// character in a plain text field, making a working relay
// indistinguishable from a broken one during testing.)
//
// The bottom-right key on EACH board (matrix (5,3) for this board's own,
// (11,3) for the far board's relayed position) is sacrificed for a
// DBG_DUMP diagnostic: see process_record_user below. It always reports
// the role/link status of whichever board is actually MASTER right now
// -- only the master ever runs process_record_user or owns the USB HID
// connection, so pressing this key via a relayed (peripheral) position
// still only tells you about the master, never the peripheral's own
// independent view of itself. Useful for: (1) checking each board's own
// role before docking (e.g. to catch both boards thinking they're master
// because both still have a USB cable in -- the exact bug this exists to
// catch), and (2) checking the master's own connection status once
// docked. Not useful for asking the peripheral what IT thinks -- there's
// no channel for that once it's given up its own USB connection.
enum custom_keycodes {
    DBG_DUMP = SAFE_RANGE,
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = {
        {KC_A,    KC_B,    KC_C,    KC_D},
        {KC_E,    KC_F,    KC_G,    KC_H},
        {KC_I,    KC_J,    KC_K,    KC_L},
        {KC_M,    KC_N,    KC_O,    KC_P},
        {KC_Q,    KC_R,    KC_S,    KC_T},
        {KC_U,    KC_V,    KC_W,    DBG_DUMP},
        {KC_1,    KC_2,    KC_3,    KC_4},
        {KC_5,    KC_6,    KC_7,    KC_8},
        {KC_9,    KC_0,    KC_MINS, KC_EQL},
        {KC_1,    KC_2,    KC_3,    KC_4},
        {KC_5,    KC_6,    KC_7,    KC_8},
        {KC_9,    KC_0,    KC_MINS, DBG_DUMP},
    }
};

// Shared bring-up debug state, updated by both regular key presses and
// encoder rotation, and displayed on the OLED below. Only ever updated on
// whichever board is master -- process_record_user/encoder_update_user
// never run on the peripheral, so its OLED (if this even works at all)
// will just sit on the idle splash forever. That's expected, not a bug:
// it's a visible signal of which role each board actually took, same as
// bachro-pad-v1's original split_test keymap did.
typedef enum { EVENT_NONE, EVENT_KEY, EVENT_CW, EVENT_CCW } last_event_t;

static last_event_t last_event   = EVENT_NONE;
static uint16_t      last_keycode = KC_NO;
static uint8_t        last_row     = 0;
static uint8_t        last_col     = 0;
static uint8_t        last_encoder = 0;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (keycode == DBG_DUMP && record->event.pressed) {
        // process_record_user only ever runs on whichever board is
        // currently master (the peripheral never processes keycodes or
        // owns the USB connection), so is_keyboard_master() is always
        // true here -- this reports the master's own status, always.
        send_string(is_transport_connected() ? "ROLE:MASTER LINK:UP " : "ROLE:MASTER LINK:DOWN ");
        return false;
    }
    if (record->event.pressed) {
        last_event   = EVENT_KEY;
        last_keycode = keycode;
        last_row     = record->event.key.row;
        last_col     = record->event.key.col;
    }
    return true;
}

// This board's own 4 encoders (indices 0-3): volume, same as the default
// keymap. The far board's relayed encoders (indices 4-7, added by
// NUM_ENCODERS_LEFT/RIGHT in config.h): page up/down -- deliberately
// different behavior so rotating an encoder on either board is
// unambiguous about which one it came from while testing.
bool encoder_update_user(uint8_t index, bool clockwise) {
    uint16_t keycode;
    if (index < 4) {
        keycode = clockwise ? KC_VOLU : KC_VOLD;
    } else {
        keycode = clockwise ? KC_PGUP : KC_PGDN;
    }
    tap_code16(keycode);
    last_event   = clockwise ? EVENT_CW : EVENT_CCW;
    last_keycode = keycode;
    last_encoder = index;
    return false;
}

#ifdef OLED_ENABLE
#    include <stdio.h>

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    // Panel is mounted physically reversed on the board (confirmed on
    // hardware, same as the default keymap).
    return OLED_ROTATION_180;
}

// Naturalised (typed-character) label for this keymap's keycode set.
static const char *key_label(uint16_t keycode) {
    static char buf[2];
    if (keycode >= KC_A && keycode <= KC_Z) {
        buf[0] = 'a' + (keycode - KC_A);
        buf[1] = '\0';
        return buf;
    }
    if (keycode >= KC_1 && keycode <= KC_9) {
        buf[0] = '1' + (keycode - KC_1);
        buf[1] = '\0';
        return buf;
    }
    switch (keycode) {
        case KC_0:    return "0";
        case KC_MINS: return "-";
        case KC_EQL:  return "=";
        case KC_NO:   return "-";
        case KC_VOLU: return "Vol+";
        case KC_VOLD: return "Vol-";
        case KC_PGUP: return "PgUp";
        case KC_PGDN: return "PgDn";
        default:      return "?";
    }
}

bool oled_task_user(void) {
    char buf[24];

    if (last_event == EVENT_NONE) {
        oled_write_ln_P(PSTR("bachropad v1m"), false);
        oled_write_ln(is_keyboard_master() ? "role: MASTER" : "role: PERIPH", false);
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
        // Rows 0-5 are this (master) board's own matrix; rows 6-11 are
        // the docked board's, relayed over the split link.
        snprintf(buf, sizeof(buf), "matrix: %u,%u %s\n", last_row, last_col, last_row < 6 ? "(own)" : "(far)");
    }
    oled_write(buf, false);

    snprintf(buf, sizeof(buf), "label: %s\n", key_label(last_keycode));
    oled_write(buf, false);

    return false;
}
#endif
