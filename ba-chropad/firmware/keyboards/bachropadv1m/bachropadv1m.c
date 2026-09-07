// Copyright 2026 james
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

#if defined(OLED_ENABLE) && defined(SPLIT_KEYBOARD)
#    include "hardware/gpio.h"

// GP28 (this board's split link data pin -- see keymap.json's
// split.serial.pin) is the exact same physical wire the local OLED's I2C
// SDA uses (config.h's I2C1_SDA_PIN) -- there's no separate local I2C0
// bus for the OLED on this hardware (see the parent bach-board-v1
// README's open item about that). Confirmed on hardware
// (keymaps/split_test_oled) that running both without any arbitration
// corrupts the OLED to garbage AND breaks the split link itself once a
// peripheral is present -- real I2C traffic and the PIO-based serial
// link actively fighting over the pin's hardware function, not just
// occasionally glitching.
//
// Both the ChibiOS I2C driver (OLED) and the PIO-based "vendor" serial
// driver (split link) are synchronous/blocking -- there's no truly
// concurrent hardware activity to race against, just two callers that
// each assume they permanently own the pin. The fix is to explicitly
// hand the pin's function back and forth: point it at I2C immediately
// before the (blocking) OLED work, then back to PIO immediately after,
// since PIO is what the split link needs the vast majority of the time
// (it's polled every scan cycle; the OLED only updates occasionally).
// gpio_set_function() is a single stateless register write -- it doesn't
// touch interrupts or any exclusive-ownership bookkeeping either driver
// maintains, so this doesn't risk the kind of cross-framework conflict
// that ruled out a real hardware I2C slave transport in the first place.
//
// The master fully controls when it engages the link (it initiates every
// transaction), so it's safe to do this on every single oled_task call --
// by the time this returns, the underlying transport call has already
// completed and the pin is handed back before the next one starts.
//
// The peripheral is different: it must stay in PIO mode almost
// constantly to catch the master's poll requests, which arrive on the
// master's own schedule, not something the peripheral controls. Its OLED
// content never changes anyway (it never runs process_record_user, so
// oled_task_user always renders the same idle splash) -- so instead of
// repeatedly re-claiming the pin like the master does, the peripheral
// claims it exactly ONCE for its one static write, then never touches
// GP28 for OLED purposes again. That bounds the risk to a single brief
// window near boot rather than continuous ongoing contention; if it
// happens to land on top of one of the master's poll attempts, the split
// transport's own retry/backoff (SPLIT_MAX_CONNECTION_ERRORS) absorbs a
// single missed transaction without lasting effect.
bool oled_task_kb(void) {
    if (is_keyboard_master()) {
        gpio_set_function(28, GPIO_FUNC_I2C);
        bool result = oled_task_user();
        gpio_set_function(28, GPIO_FUNC_PIO0);
        return result;
    }

    static bool shown_once = false;
    if (shown_once) {
        return false;
    }
    shown_once = true;

    gpio_set_function(28, GPIO_FUNC_I2C);
    bool result = oled_task_user();
    gpio_set_function(28, GPIO_FUNC_PIO0);
    return result;
}
#endif
