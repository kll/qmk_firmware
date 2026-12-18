// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"

#ifdef RGB_MATRIX_ENABLE
#include <hal.h>
#include <string.h>

#define KIRA_ISSI_ADDR 0x50U
#define KIRA_ISSI_GLOBAL_CURRENT 150U
#define KIRA_ISSI_TIMEOUT TIME_MS2I(20)
#define KIRA_LED_IND_NUM 125
#define KIRA_LED_IND_CAPS 126
#define KIRA_LED_IND_SCROLL 127

typedef struct {
    uint8_t driver;
    uint8_t r;
    uint8_t g;
    uint8_t b;
} kira_led_t;

static const kira_led_t kira_leds[RGB_MATRIX_LED_COUNT] = {
    [  0] = {0,  16,   0,  32}, // S1 (P1)
    [  1] = {0,  17,   1,  33}, // S2 (P2)
    [  2] = {0,  18,   2,  34}, // S3 (P3)
    [  3] = {0,  19,   3,  35}, // S4 (P4)
    [  4] = {0,  20,   4,  36}, // S5 (P5)
    [  5] = {0,  21,   5,  37}, // S6 (P6)
    [  6] = {0,  22,   6,  38}, // S7 (P7)
    [  7] = {0,  23,   7,  39}, // S8 (P8)
    [  8] = {0,  24,   8,  40}, // S9 (P9)
    [  9] = {0,  25,   9,  41}, // S10 (P10)
    [ 10] = {0,  26,  10,  42}, // S11 (P11)
    [ 11] = {0,  27,  11,  43}, // S12 (P12)
    [ 12] = {0,  28,  12,  44}, // S13 (P13)
    [ 13] = {0,  29,  13,  45}, // S14 (P14)
    [ 14] = {0,  30,  14,  46}, // S15 (P15)
    [ 15] = {0,  31,  15,  47}, // S16 (P16)
    [ 16] = {1, 170, 154, 186}, // S17 (P123)
    [ 17] = {1, 171, 155, 187}, // S18 (P124)
    [ 18] = {1, 172, 156, 188}, // S19 (P125)
    [ 19] = {0,  64,  48,  80}, // S20 (P17)
    [ 20] = {0,  66,  50,  82}, // S21 (P19)
    [ 21] = {0,  67,  51,  83}, // S22 (P20)
    [ 22] = {0,  69,  53,  85}, // S23 (P22)
    [ 23] = {0,  70,  54,  86}, // S24 (P23)
    [ 24] = {0,  72,  56,  88}, // S25 (P25)
    [ 25] = {0,  73,  57,  89}, // S26 (P26)
    [ 26] = {0,  75,  59,  91}, // S27 (P28)
    [ 27] = {0,  76,  60,  92}, // S28 (P29)
    [ 28] = {0,  78,  62,  94}, // S29 (P31)
    [ 29] = {0,  79,  63,  95}, // S30 (P32)
    [ 30] = {1, 163, 147, 179}, // S31 (P116)
    [ 31] = {1, 164, 148, 180}, // S32 (P117)
    [ 32] = {1, 166, 150, 182}, // S33 (P119)
    [ 33] = {1, 168, 152, 184}, // S34 (P121)
    [ 34] = {1, 126, 110, 142}, // S35 (P111)
    [ 35] = {1, 127, 111, 143}, // S36 (P112)
    [ 36] = {1, 161, 145, 177}, // S37 (P114)
    [ 37] = {0, 113,  97, 129}, // S38 (P34)
    [ 38] = {0, 114,  98, 130}, // S39 (P35)
    [ 39] = {0, 115,  99, 131}, // S40 (P36)
    [ 40] = {0, 116, 100, 132}, // S41 (P37)
    [ 41] = {0, 117, 101, 133}, // S42 (P38)
    [ 42] = {0, 118, 102, 134}, // S43 (P39)
    [ 43] = {0, 119, 103, 135}, // S44 (P40)
    [ 44] = {0, 120, 104, 136}, // S45 (P41)
    [ 45] = {0, 121, 105, 137}, // S46 (P42)
    [ 46] = {0, 122, 106, 138}, // S47 (P43)
    [ 47] = {0, 123, 107, 139}, // S48 (P44)
    [ 48] = {0, 124, 108, 140}, // S49 (P45)
    [ 49] = {0, 125, 109, 141}, // S50 (P46)
    [ 50] = {0, 126, 110, 142}, // S51 (P47)
    [ 51] = {0, 127, 111, 143}, // S52 (P48)
    [ 52] = {1, 125, 109, 141}, // S53 (P110)
    [ 53] = {1, 124, 108, 140}, // S54 (P109)
    [ 54] = {1, 122, 106, 138}, // S55 (P107)
    [ 55] = {0, 161, 145, 177}, // S56 (P50)
    [ 56] = {0, 162, 146, 178}, // S57 (P51)
    [ 57] = {0, 163, 147, 179}, // S58 (P52)
    [ 58] = {0, 164, 148, 180}, // S59 (P53)
    [ 59] = {0, 165, 149, 181}, // S60 (P54)
    [ 60] = {0, 166, 150, 182}, // S61 (P55)
    [ 61] = {0, 167, 151, 183}, // S62 (P56)
    [ 62] = {0, 168, 152, 184}, // S63 (P57)
    [ 63] = {0, 169, 153, 185}, // S64 (P58)
    [ 64] = {0, 170, 154, 186}, // S65 (P59)
    [ 65] = {0, 171, 155, 187}, // S66 (P60)
    [ 66] = {0, 172, 156, 188}, // S67 (P61)
    [ 67] = {0, 173, 157, 189}, // S68 (P62)
    [ 68] = {0, 174, 158, 190}, // S69 (P63)
    [ 69] = {0, 175, 159, 191}, // S70 (P64)
    [ 70] = {1, 120, 104, 136}, // S71 (P105)
    [ 71] = {1,  17,   1,  33}, // S72 (P66)
    [ 72] = {1,  18,   2,  34}, // S73 (P67)
    [ 73] = {1,  19,   3,  35}, // S74 (P68)
    [ 74] = {1,  20,   4,  36}, // S75 (P69)
    [ 75] = {1,  21,   5,  37}, // S76 (P70)
    [ 76] = {1,  22,   6,  38}, // S77 (P71)
    [ 77] = {1,  23,   7,  39}, // S78 (P72)
    [ 78] = {1,  24,   8,  40}, // S79 (P73)
    [ 79] = {1,  25,   9,  41}, // S80 (P74)
    [ 80] = {1,  26,  10,  42}, // S81 (P75)
    [ 81] = {1,  27,  11,  43}, // S82 (P76)
    [ 82] = {1,  28,  12,  44}, // S83 (P77)
    [ 83] = {1,  29,  13,  45}, // S84 (P78)
    [ 84] = {1,  30,  14,  46}, // S85 (P79)
    [ 85] = {1,  31,  15,  47}, // S86 (P80)
    [ 86] = {1, 118, 102, 134}, // S87 (P103)
    [ 87] = {1, 117, 101, 133}, // S88 (P102)
    [ 88] = {1,  64,  48,  80}, // S89 (P81)
    [ 89] = {1,  66,  50,  82}, // S90 (P83)
    [ 90] = {1,  67,  51,  83}, // S91 (P84)
    [ 91] = {1,  70,  54,  86}, // S92 (P87)
    [ 92] = {1,  74,  58,  90}, // S93 (P91)
    [ 93] = {1,  76,  60,  92}, // S94 (P93)
    [ 94] = {1,  77,  61,  93}, // S95 (P94)
    [ 95] = {1,  79,  63,  95}, // S96 (P96)
    [ 96] = {1, 112,  96, 128}, // S97 (P97)
    [ 97] = {1, 114,  98, 130}, // S98 (P99)
    [ 98] = {1, 116, 100, 132}, // S99 (P101)
    [ 99] = {0,  65,  49,  81}, // Underglow P18
    [100] = {0,  68,  52,  84}, // Underglow P21
    [101] = {0,  71,  55,  87}, // Underglow P24
    [102] = {0,  74,  58,  90}, // Underglow P27
    [103] = {0,  77,  61,  93}, // Underglow P30
    [104] = {0, 112,  96, 128}, // Underglow P33
    [105] = {0, 160, 144, 176}, // Underglow P49
    [106] = {1,  16,   0,  32}, // Underglow P65
    [107] = {1,  65,  49,  81}, // Underglow P82
    [108] = {1,  68,  52,  84}, // Underglow P85
    [109] = {1,  69,  53,  85}, // Underglow P86
    [110] = {1,  71,  55,  87}, // Underglow P88
    [111] = {1,  72,  56,  88}, // Underglow P89
    [112] = {1,  73,  57,  89}, // Underglow P90
    [113] = {1,  75,  59,  91}, // Underglow P92
    [114] = {1,  78,  62,  94}, // Underglow P95
    [115] = {1, 113,  97, 129}, // Underglow P98
    [116] = {1, 115,  99, 131}, // Underglow P100
    [117] = {1, 119, 103, 135}, // Underglow P104
    [118] = {1, 121, 105, 137}, // Underglow P106
    [119] = {1, 123, 107, 139}, // Underglow P108
    [120] = {1, 160, 144, 176}, // Underglow P113
    [121] = {1, 162, 146, 178}, // Underglow P115
    [122] = {1, 165, 149, 181}, // Underglow P118
    [123] = {1, 167, 151, 183}, // Underglow P120
    [124] = {1, 169, 153, 185}, // Underglow P122
    [125] = {1, 173, 157, 189}, // NumLock P126
    [126] = {1, 174, 158, 190}, // CapsLock P127
    [127] = {1, 175, 159, 191}, // ScrollLock P128
};

static I2CDriver *const kira_i2c[2] = {&I2CD1, &I2CD2};
static const I2CConfig  kira_i2c_cfg = {.clock = 460000U};

static uint8_t pwm_tx[2][1 + 192];
static bool    pwm_dirty[2];

static bool issi_tx(uint8_t chip, const uint8_t *buf, size_t len) {
    I2CDriver *drv = kira_i2c[chip];
    msg_t      rc  = i2cMasterTransmitTimeout(drv, KIRA_ISSI_ADDR, buf, len, NULL, 0, KIRA_ISSI_TIMEOUT);
    if (rc != MSG_OK) {
        i2cStart(drv, &kira_i2c_cfg);
        return false;
    }
    return true;
}

static bool issi_write_reg(uint8_t chip, uint8_t reg, uint8_t val) {
    const uint8_t pkt[2] = {reg, val};
    return issi_tx(chip, pkt, sizeof(pkt));
}

static void issi_select_page(uint8_t chip, uint8_t page) {
    issi_write_reg(chip, 0xFE, 0xC5);
    issi_write_reg(chip, 0xFD, page);
}

static void issi_por_read(uint8_t chip) {
    const uint8_t reg = 0x11;
    uint8_t       val = 0;
    I2CDriver    *drv = kira_i2c[chip];
    if (i2cMasterTransmitTimeout(drv, KIRA_ISSI_ADDR, &reg, 1, &val, 1, KIRA_ISSI_TIMEOUT) != MSG_OK) {
        i2cStart(drv, &kira_i2c_cfg);
    }
}

static void kira_rgb_init(void) {
    // Hardware shutdown low, then pulse IIRST to reset both IS31FL3733 I2C engines.
    gpio_write_pin_low(A15);
    gpio_set_pin_output(A15);
    wait_us(200);

    gpio_write_pin_low(A17);
    gpio_set_pin_output(A17);
    wait_us(200);
    gpio_write_pin_high(A17);
    wait_us(200);
    gpio_write_pin_low(A17);
    wait_us(500);

    i2cStart(&I2CD1, &kira_i2c_cfg);
    i2cStart(&I2CD2, &kira_i2c_cfg);

    uint8_t enable_pkt[1 + 24];
    enable_pkt[0] = 0x00;
    memset(&enable_pkt[1], 0xFF, 24);

    for (uint8_t chip = 0; chip < 2; chip++) {
        pwm_tx[chip][0] = 0x00;
        memset(&pwm_tx[chip][1], 0x00, 192);
        pwm_dirty[chip] = false;

        // Page 3: Power-on reset, then re-select Page 3 and enter software shutdown.
        issi_select_page(chip, 0x03);
        issi_por_read(chip);
        wait_us(200);
        issi_select_page(chip, 0x03);
        issi_write_reg(chip, 0x00, 0x00);

        // Page 0: Enable all 192 LED channels.
        issi_select_page(chip, 0x00);
        issi_tx(chip, enable_pkt, sizeof(enable_pkt));

        // Page 1: Zero all PWM registers.
        issi_select_page(chip, 0x01);
        issi_tx(chip, pwm_tx[chip], sizeof(pwm_tx[chip]));

        // Page 3: Global current, anti-ghosting resistors, master/slave sync.
        issi_select_page(chip, 0x03);
        issi_write_reg(chip, 0x01, KIRA_ISSI_GLOBAL_CURRENT);
        issi_write_reg(chip, 0x0F, 0x07);
        issi_write_reg(chip, 0x10, 0x07);
        issi_write_reg(chip, 0x00, 0x01);
        wait_us(200);
        issi_write_reg(chip, 0x00, chip == 0 ? 0x41 : 0x81);

        // Leave Page 1 (PWM) selected for fast frame flushes.
        issi_select_page(chip, 0x01);
    }

    // Release hardware shutdown (SDB high).
    gpio_write_pin_high(A15);
}

static void kira_rgb_set_color(int index, uint8_t r, uint8_t g, uint8_t b) {
    if (index < 0 || index >= RGB_MATRIX_LED_COUNT) {
        return;
    }
    const kira_led_t led = kira_leds[index];
    uint8_t         *buf = &pwm_tx[led.driver][1];
    if (buf[led.r] != r || buf[led.g] != g || buf[led.b] != b) {
        buf[led.r]          = r;
        buf[led.g]          = g;
        buf[led.b]          = b;
        pwm_dirty[led.driver] = true;
    }
}

static void kira_rgb_set_color_all(uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        kira_rgb_set_color(i, r, g, b);
    }
}

static void kira_rgb_flush(void) {
    for (uint8_t chip = 0; chip < 2; chip++) {
        if (pwm_dirty[chip]) {
            if (issi_tx(chip, pwm_tx[chip], sizeof(pwm_tx[chip]))) {
                pwm_dirty[chip] = false;
            } else {
                // Re-select PWM page after bus recovery; keep dirty so next frame retries.
                issi_select_page(chip, 0x01);
            }
        }
    }
}

const rgb_matrix_driver_t rgb_matrix_driver = {
    .init          = kira_rgb_init,
    .flush         = kira_rgb_flush,
    .set_color     = kira_rgb_set_color,
    .set_color_all = kira_rgb_set_color_all,
};

bool rgb_matrix_indicators_kb(void) {
    if (!rgb_matrix_indicators_user()) {
        return false;
    }
    const led_t   leds = host_keyboard_led_state();
    const uint8_t v    = rgb_matrix_get_val() > 32 ? rgb_matrix_get_val() : 128;
    if (leds.num_lock) {
        rgb_matrix_set_color(KIRA_LED_IND_NUM, v, v, v);
    } else {
        rgb_matrix_set_color(KIRA_LED_IND_NUM, 0, 0, 0);
    }
    if (leds.caps_lock) {
        rgb_matrix_set_color(KIRA_LED_IND_CAPS, v, v, v);
    } else {
        rgb_matrix_set_color(KIRA_LED_IND_CAPS, 0, 0, 0);
    }
    if (leds.scroll_lock) {
        rgb_matrix_set_color(KIRA_LED_IND_SCROLL, v, v, v);
    } else {
        rgb_matrix_set_color(KIRA_LED_IND_SCROLL, 0, 0, 0);
    }
    return true;
}
#endif
