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

// Bitbang serial link uses only GP28 (the SDA line repurposed as a single
// half-duplex data wire) -- see keymap.json. GP29 (SCL) is unused by this
// keymap; left idle.
