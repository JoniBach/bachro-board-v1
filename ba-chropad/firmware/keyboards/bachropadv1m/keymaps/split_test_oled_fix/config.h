#pragma once

// This board's own 4 encoders are wired identically on both halves (same
// physical pins, see keyboard.json's "encoder" block) -- no ENCODER_*_RIGHT
// override needed, just the combined left+right count so the stock
// encoder_quadrature.c driver knows to offset the far side's indices by 4
// (encoder_quadrature.c: thisHand = is_keyboard_left() ? 0 :
// NUM_ENCODERS_LEFT). Matrix rows double automatically from split.enabled
// (keymap.json), but there's no per-encoder-count equivalent of that
// auto-doubling, hence this explicit override.
#define NUM_ENCODERS_LEFT 4
#define NUM_ENCODERS_RIGHT 4

// Split link uses only GP28 (the SDA line repurposed as a PIO-based
// vendor serial data wire) -- see keymap.json. GP29 (SCL) is unused by
// this keymap; left idle. GP28 is ALSO the local OLED's I2C SDA pin --
// see bachropadv1m.c (keyboard level) for how the two take turns on it.

// Disable OLED's inactivity timeout entirely. The peripheral's OLED
// content never changes (it never runs process_record_user, so it's
// always the idle splash) -- without this, QMK would still send one
// "go to sleep" I2C command after OLED_TIMEOUT ms of no key activity,
// which is an avoidable extra moment of claiming GP28 away from the
// split link for no real benefit.
#define OLED_TIMEOUT 0
