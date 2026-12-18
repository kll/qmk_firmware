// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"

static const pin_t rows[] = MATRIX_ROW_PINS;
static const pin_t cols[] = MATRIX_COL_PINS;
static uint32_t sense_mask;

void matrix_init_custom(void) {
    for (uint8_t col = 0; col < MATRIX_COLS; col++) {
        gpio_write_pin_low(cols[col]);
        gpio_set_pin_output(cols[col]);
    }
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        if (PAL_PORT(rows[row]) != PIOA) {
            osalSysHalt("Kira sense pins must be on PIOA");
        }
        gpio_set_pin_input_low(rows[row]);
        sense_mask |= 1U << PAL_PAD(rows[row]);
    }
    // All sense lines are on PIOA. Use the peripheral-clock glitch filter.
    PIOA->PIO_IFSCDR = sense_mask;
    PIOA->PIO_IFER   = sense_mask;
}

bool matrix_scan_custom(matrix_row_t current_matrix[]) {
    // Older Kiibohd loaders lock WDT_MR with a one-second watchdog.
    // Feed it only for non-windowed operation. QMK also scans during suspend.
    const uint32_t mode = WDT->WDT_MR;
    if (!(mode & WDT_MR_WDDIS) && ((mode & WDT_MR_WDD_Msk) >> WDT_MR_WDD_Pos) >= (mode & WDT_MR_WDV_Msk)) {
        WDT->WDT_CR = WDT_CR_KEY_PASSWD | WDT_CR_WDRSTT;
    }

    matrix_row_t next[MATRIX_ROWS] = {0};
    for (uint8_t col = 0; col < MATRIX_COLS; col++) {
        // Drain residual charge while all strobes are low, then release rows.
        PIOA->PIO_CODR = sense_mask;
        PIOA->PIO_OER  = sense_mask;
        wait_us(1);
        PIOA->PIO_ODR = sense_mask;
        gpio_write_pin_high(cols[col]);
        wait_us(MATRIX_IO_DELAY);
        uint32_t sample = PIOA->PIO_PDSR;
        gpio_write_pin_low(cols[col]);
        for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
            if (sample & (1U << PAL_PAD(rows[row]))) {
                next[row] |= MATRIX_ROW_SHIFTER << col;
            }
        }
    }
    if (memcmp(current_matrix, next, sizeof(next)) == 0) {
        return false;
    }
    memcpy(current_matrix, next, sizeof(next));
    return true;
}
