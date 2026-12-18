// SPDX-License-Identifier: GPL-2.0-or-later
#include "hal.h"

void __early_init(void) {
    sam4s_clock_init();
}

void boardInit(void) {
    MATRIX->CCFG_SYSIO &= ~(CCFG_SYSIO_SYSIO6 | CCFG_SYSIO_SYSIO7 | CCFG_SYSIO_SYSIO10 | CCFG_SYSIO_SYSIO11);
}
