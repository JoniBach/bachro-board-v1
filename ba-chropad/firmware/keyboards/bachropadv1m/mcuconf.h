// Copyright 2026 james
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include_next <mcuconf.h>

// GP28/GP29 are RP2040 hardware I2C0 pins; GENERIC_RP_RP2040's default
// mcuconf.h has both I2C blocks disabled, so enable the one we're wired to.
#undef RP_I2C_USE_I2C0
#undef RP_I2C_USE_I2C1
#define RP_I2C_USE_I2C0 TRUE
#define RP_I2C_USE_I2C1 FALSE
