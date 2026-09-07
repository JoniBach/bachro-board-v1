// Copyright 2026 james
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// Single shared I2C bus: local OLED (J1) and the dock connectors (J2/J3/J4)
// all sit on the same net today (SDA/SCL = GP28/GP29) -- the parent-board
// README's separate I2C0 (local)/I2C1 (dock) split is not wired yet, so
// this firmware only drives the one bus. GP28/GP29 fall on the RP2040's
// I2C0 hardware block (GPIO mod 8 == 4/5), same block bachro-pad-v1 used on
// GP0/GP1 -- QMK's chibios config macros are always named I2C1_*_PIN
// regardless of which physical block I2C_DRIVER selects.
#define I2C_DRIVER I2CD0
#define I2C1_SDA_PIN GP28
#define I2C1_SCL_PIN GP29

// 128x32 is the OLED driver's default (no OLED_DISPLAY_* override needed).
// Default I2C address 0x3C also matches this module (same ScottoKeebs OLED
// part as bachro-pad-v1) -- confirm on hardware.
