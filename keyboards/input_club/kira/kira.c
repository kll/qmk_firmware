// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"

void keyboard_pre_init_kb(void) {
#ifndef KIRA_STANDALONE
    for (unsigned i = 0; i < 6; i++) {
        GPBR->SYS_GPBR[i] = 0;
    }
#endif
    // Keep SDB low until RGB init completes, leave IIRST low, and turn off debug LED.
    gpio_write_pin_low(A15);
    gpio_write_pin_low(A17);
    gpio_write_pin_low(B0);
    gpio_set_pin_output(A15);
    gpio_set_pin_output(A17);
    gpio_set_pin_output(B0);
    keyboard_pre_init_user();
}

void suspend_power_down_kb(void) {
    gpio_write_pin_low(A15);
    suspend_power_down_user();
}

void suspend_wakeup_init_kb(void) {
#ifdef RGB_MATRIX_ENABLE
    gpio_write_pin_high(A15);
#endif
    suspend_wakeup_init_user();
}

void mcu_reset(void) {
    NVIC_SystemReset();
}

void bootloader_jump(void) {
#ifndef KIRA_STANDALONE
    static const union {
        char     bytes[24];
        uint32_t words[6];
    } marker = {.bytes = "\xff\x00\x7fRESET TO LOADER\x7f\x00\xff"};
    for (unsigned i = 0; i < 6; i++) {
        GPBR->SYS_GPBR[i] = marker.words[i];
    }
#endif
    mcu_reset();
}
