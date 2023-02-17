#include QMK_KEYBOARD_H

enum tap_dances {
    TD_RGB
};

static bool wiggle_enabled;
static uint16_t last_key = KC_MS_LEFT;

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    LAYOUT_ortho_1x1(TD(TD_RGB))
};

uint32_t wiggle(uint32_t trigger_time, void *cb_arg) {
    if (!wiggle_enabled) {
        return 0;
    }

    if (last_key == KC_MS_LEFT) {
        tap_code(KC_MS_RIGHT);
        last_key = KC_MS_RIGHT;
    } else {
        tap_code(KC_MS_LEFT);
        last_key = KC_MS_LEFT;
    }

    return 1000;
}

static void toggle_wiggle(void) {
    if (wiggle_enabled) {
        wiggle_enabled = false;
        rgblight_sethsv_noeeprom(HSV_RED);
    } else {
        wiggle_enabled = true;
        rgblight_sethsv_noeeprom(HSV_GREEN);
        defer_exec(1000, wiggle, NULL);
    }
}

static void dance_rgb(qk_tap_dance_state_t *state, void *user_data) {
    switch (state->count) {
        case 1:
            tap_code16(LALT(KC_A));
            break;
        case 2:
            toggle_wiggle();
            break;
    }
}

qk_tap_dance_action_t tap_dance_actions[] = {
    [TD_RGB] = ACTION_TAP_DANCE_FN(dance_rgb),
};

void keyboard_post_init_user(void) {
    rgblight_enable_noeeprom();
    rgblight_mode_noeeprom(RGBLIGHT_MODE_STATIC_LIGHT);
    rgblight_sethsv_noeeprom(HSV_RED);
}
