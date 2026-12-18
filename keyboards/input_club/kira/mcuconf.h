// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// Both Kira packages use only PIOA and PIOB.
#define SAM_USE_PIOC FALSE
#define SAM_I2C_USE_TWI0 TRUE
#define SAM_I2C_USE_TWI1 TRUE
#include_next <mcuconf.h>
