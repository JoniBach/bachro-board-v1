// Copyright 2026 james
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "split_util.h"

// Split bring-up test: two identical bachropadv1m boards docked together
// over the shared 4-pin magnetic pogo connector (GND/VCC/SDA/SCL), using
// only SDA (GP28) as a bitbang half-duplex serial link -- see keymap.json.
// Role (master/peripheral) is decided at runtime by usb_detect: whichever
// board has its own USB cable plugged in becomes master. Same firmware
// image flashed to both boards.
//
// No LAYOUT_ macro here -- matrix_size (keymap.json) doubles MATRIX_ROWS
// from 6 to 12 for the combined board, and this keyboard has no premade
// layout macro for the doubled size. Rows 0-5 = this board's own matrix,
// rows 6-11 = whatever the *other* docked board reports over the split
// link -- which physical board that is depends on which one enumerates
// USB.
//
// Deliberately no OLED in this keymap (features.oled: false in
// keymap.json): the OLED and this split link share the exact same two
// wires (GP28/GP29) on this hardware -- there's no separate local I2C0
// bus the parent README's domain model calls for. Running the OLED here
// would mean real I2C traffic (to the SSD1306) and this bitbang serial
// link fighting over the same pins. This keymap only proves the split
// link itself works; OLED-while-docked is unsolved and deferred (see
// keyboard readme).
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

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (keycode == DBG_DUMP && record->event.pressed) {
        // process_record_user only ever runs on whichever board is
        // currently master (the peripheral never processes keycodes or
        // owns the USB connection), so is_keyboard_master() is always
        // true here -- this reports the master's own status, always.
        send_string(is_transport_connected() ? "ROLE:MASTER LINK:UP " : "ROLE:MASTER LINK:DOWN ");
        return false;
    }
    return true;
}

// This board's own 4 encoders (indices 0-3): volume, same as the default
// keymap. The far board's relayed encoders (indices 4-7, added by
// NUM_ENCODERS_LEFT/RIGHT in config.h): page up/down -- deliberately
// different behavior so rotating an encoder on either board is
// unambiguous about which one it came from while testing.
bool encoder_update_user(uint8_t index, bool clockwise) {
    if (index < 4) {
        tap_code16(clockwise ? KC_VOLU : KC_VOLD);
    } else {
        tap_code16(clockwise ? KC_PGUP : KC_PGDN);
    }
    return false;
}
