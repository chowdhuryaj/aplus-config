/* Ploopy A+ with plodah's Via menus.
 * Copyright 2023 Colin Lam (Ploopy Corporation), 2025 Plodah, 2026 AJ.
 * GPL-2.0-or-later.
 *
 * Matrix row 0 = the 8 real buttons. Rows 1-2 are virtual keys this file fires:
 *   row 1, cols 0-7: flick gestures E, SE, S, SW, W, NW, N, NE (hold Flick key and flick the ball,
 *                    or wiggle with the "Arm flick" wiggle action, then flick once)
 *   row 2, cols 0-3: left knob up, left knob down, right knob up, right knob down
 * So knob turns and flicks are per-layer keymap entries that Via and the A+ page can edit.
 * A knob key set to a wheel keycode (MS_WHLU/D/L/R) scrolls smoothly instead of ticking.
 * Left-hand mode is QMK swap-hands: every layer, flick and knob is mirrored left to right.
 */
#include QMK_KEYBOARD_H
#include "keymap_introspection.h"
#include "rgblight.h"
#include "../../../common/tmag5273wheel.h"
#include "raw_hid.h"

enum layers { _BASE, _L1, _CONTROL };
#define _FNA _CONTROL // plodah aliases refer to these
#define _FNB _CONTROL

// QK_KB range: Via names these from customKeycodes, in this order. Max 32.
enum keymap_keycodes {
    KB_DPI_CONFIG = QK_KB_0,
    KB_DRAG_SCROLL,
    BETTER_DRAG_SCROLL_MOMENTARY,
    BETTER_DRAG_SCROLL_TOGGLE,
    PL_MSJG,
    PL_TSKN,
    PL_TSKP,
    DPI_SNIPER_A_MOMENTARY,
    DPI_SNIPER_A_TOGGLE,
    DPI_SNIPER_B_MOMENTARY,
    DPI_SNIPER_B_TOGGLE,
    BETTER_DRAG_ACTION_A_MOMENTARY,
    BETTER_DRAG_ACTION_B_MOMENTARY,
    PMW_CCW,
    PMW_CW,
    PMW_RST,
    TBO_TG1,
    TBO_MO1,
    TBO_TG2,
    TBO_MO2,
    TBO_TG3,
    TBO_MO3,
    TBO_TG4,
    TBO_MO4,
    MOR_MAN,
    MOR_DIT,
    MOR_DSH,
    AP_FLICK,     // hold, then flick the ball
    AP_HAND,      // swap right/left-hand mode
    AP_LED,       // LED brightness step
    OS_DESK_NEXT, // next desktop / space, OS aware
    OS_DESK_PREV,
};
_Static_assert((uint16_t)OS_DESK_PREV <= (uint16_t)QK_KB_31, "too many QK_KB keycodes for Via");

// QK_USER range: OS-aware editing and zoom keys (Cmd on macOS, Ctrl elsewhere) and app switching (Cmd+Tab / Alt+Tab).
enum user_keycodes { OS_COPY = QK_USER_0, OS_PASTE, OS_CUT, OS_UNDO, OS_REDO, OS_APP_NEXT, OS_APP_PREV,
                     OS_ZOOM_IN, OS_ZOOM_OUT, OS_ZOOM_RST };

enum { TD_DRAGSCROLL };

#include "common.c"

#define FLICKS_DEFAULT OS_DESK_NEXT, OS_PASTE, OS_COPY, OS_CUT, OS_DESK_PREV, OS_UNDO, KC_MPLY, OS_REDO
#define FLICKS_NONE _______, _______, _______, _______, _______, _______, _______, _______
#define KNOBS_NONE _______, _______, _______, _______
#define LAYOUT_A(...) LAYOUT(__VA_ARGS__) // expands the group macros before LAYOUT counts arguments

// LAYOUT order: TLL, TL, TR, TRR, BL, BR, knob-left button, knob-right button,
//               flicks E SE S SW W NW N NE, knobs L-up L-down R-up R-down.
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [_BASE] = LAYOUT_A(
        MS_BTN4, MS_BTN5, P_DRGTD, MS_BTN2, MS_BTN1, MS_BTN3, AP_FLICK, TG(_CONTROL),
        FLICKS_DEFAULT,
        MS_WHLU, MS_WHLD, MS_WHLL, MS_WHLR),
    [_L1] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE),
    [_CONTROL] = LAYOUT_A(
        KB_DPI_CONFIG, AP_LED, P_SNTGA, KC_MPLY, AP_HAND, P_DRGTG, TG(_CONTROL), TG(_CONTROL),
        FLICKS_NONE,
        KC_VOLD, KC_VOLU, KC_VOLD, KC_VOLU),
    [3] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE),
    [4] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE),
    [5] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE),
    [6] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE),
    [7] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE),
};

// Left-hand mirror ({col, row} each). Row 0: BL<->BR, TLL<->TRR, TL<->TR, knob buttons.
// Row 1 flicks E SE S SW W NW N NE: E<->W, SE<->SW, NE<->NW. Row 2: left knob <-> right knob.
const keypos_t PROGMEM hand_swap_config[MATRIX_ROWS][MATRIX_COLS] = {
    {{5, 0}, {4, 0}, {3, 0}, {2, 0}, {1, 0}, {0, 0}, {7, 0}, {6, 0}},
    {{4, 1}, {3, 1}, {2, 1}, {1, 1}, {0, 1}, {7, 1}, {6, 1}, {5, 1}},
    {{2, 2}, {3, 2}, {0, 2}, {1, 2}, {4, 2}, {5, 2}, {6, 2}, {7, 2}},
};

/* ---------- LEDs: colours per layer, flick and confirm blink (set over Via, id 143) ---------- */

// HSV values here are placeholders; leds_refresh() copies the stored colours in.
static rgblight_segment_t led_layer_seg[]   = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_gesture_seg[] = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_GESTUREYELLOW});
static rgblight_segment_t led_changed_seg[] = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_OPTIONCHANGED});
const rgblight_segment_t *const PROGMEM my_rgb_layers[] = RGBLIGHT_LAYERS_LIST(led_layer_seg, led_gesture_seg, led_changed_seg);
enum { LED_LAYER, LED_GESTURE, LED_CHANGED };

static void blink(uint8_t times) {
    if (times <= 1) rgblight_blink_layer(LED_CHANGED, OPTION_CHANGE_BLINK_TIMEOUT * 2);
    else rgblight_blink_layer_repeat(LED_CHANGED, OPTION_CHANGE_BLINK_TIMEOUT, times);
}

#include "aplus_dynamic.h"

static void set_seg(rgblight_segment_t *seg, uint8_t i) {
    seg[0].hue = dyn.colour[i][0];
    seg[0].sat = dyn.colour[i][1];
}

void leds_refresh(void) {
    set_seg(led_layer_seg, MIN(get_highest_layer(layer_state), 7));
    set_seg(led_gesture_seg, 8);
    set_seg(led_changed_seg, 9);
    rgblight_set_layer_state(LED_LAYER, true); // flags a redraw with the new colours
}

static bool layer_changed;
layer_state_t layer_state_set_user(layer_state_t state) {
    layer_changed = true; // pointing task re-checks "drag scroll on layer A/B" once the state is applied
    set_seg(led_layer_seg, MIN(get_highest_layer(state), 7));
    rgblight_set_layer_state(LED_LAYER, true);
    return state;
}

/* ---------- Settings (Via values 120-130, stored after plodah's block) ---------- */

#define APLUS_MAGIC 0xA7
typedef struct PACKED {
    uint8_t  magic;
    bool     left_handed;
    uint8_t  led_brightness;  // 0-4 steps of 63
    uint8_t  hires;           // 0 auto (Win/Linux smooth), 1 always smooth, 2 never
    uint8_t  div_v;           // smooth scroll divisor, vertical
    uint8_t  div_h;           // smooth scroll divisor, horizontal
    uint16_t lowres_tick;     // sensor units per scroll notch when not smooth (5760 = 1 turn)
    uint16_t key_tick;        // sensor units per key tap when a knob key is not a wheel key
    bool     invert_l;
    bool     invert_r;
    uint16_t flick_threshold; // ball movement needed to register a flick
    bool     drag_lines;      // drag scroll in whole notches instead of smooth
    uint8_t  orientation;     // 0-7: device turned clockwise by 45° steps (4 = upside down)
    // A+ firmware v4. Append only: older fields keep their bytes, so flashing keeps settings.
    uint8_t  cfg_rev;         // fields newer than this revision get defaults at boot (ap_upgrade)
    uint8_t  ds_timeout;      // rev 1: toggled drag scroll ends after this many idle seconds, 0 = never
    uint8_t  flick_window;    // rev 1: armed flick waits this many tenths of a second
    uint8_t  flick_ways;      // rev 1: 0 = 8 directions, 1 = 4 (diagonals snap to the nearer axis)
    uint8_t  layer_timeout;   // rev 2: toggled layers clear after this many idle seconds, 0 = never
    uint8_t  wiggle_layer;    // rev 2: 1-7, layer the "Timed layer switch" wiggle turns on
} aplus_config_t;
_Static_assert(sizeof(aplus_config_t) == 22, "append new fields and bump APLUS_CFG_REV");
_Static_assert(sizeof(via_ploopystuff_config) <= APLUS_EE_OFFSET, "plodah block overlaps A+ block");
_Static_assert(APLUS_EE_OFFSET + sizeof(aplus_config_t) <= APLUS_DYN_OFFSET, "A+ block overlaps tap dance block");

static aplus_config_t ap;
static bool aplus_ready; // set once keyboard_post_init_aplus has set up the RGB layers

enum {
    id_ap_left_handed = 120,
    id_ap_led_brightness,
    id_ap_hires,
    id_ap_div_v,
    id_ap_div_h,
    id_ap_lowres_tick,
    id_ap_key_tick,
    id_ap_invert_l,
    id_ap_invert_r,
    id_ap_flick_threshold,
    id_ap_version, // 130, read-only
    id_ap_drag_lines,
    id_ap_orientation = 132,
    id_ap_ds_timeout,   // 133
    id_ap_flick_window, // 134
    id_ap_flick_ways,   // 135
    id_ap_layer_timeout, // 136
    id_ap_wiggle_layer,  // 137
    id_ap_gesture_test,  // 138, read-only: last flick for the page's tester
};
#define APLUS_FW_VERSION 4
#define APLUS_CFG_REV 3
#define WIGGLE_LAYER_FALLBACK_S 15 // wiggle layer returns after this when layer_timeout is 0

// Last stroke for the page's tester (Via 138): seq, direction (255 = too short), distance lo/hi,
// flags (bit 0 armed by wiggle, bit 1 4-way). seq counts every finished stroke.
static uint8_t gesture_test[5] = {0, 255, 0, 0, 0};

static void ap_save(void) {
    eeconfig_update_user_datablock(&ap, APLUS_EE_OFFSET, sizeof(ap));
}

static void ap_apply_led(void);

// Defaults for the fields added after the stored revision; older fields are left alone.
static void ap_upgrade(void) {
    if (ap.cfg_rev > APLUS_CFG_REV) ap.cfg_rev = 0; // junk byte
    if (ap.cfg_rev < 1) {
        ap.ds_timeout   = 30;
        ap.flick_window = 15;
        ap.flick_ways   = 0;
    }
    if (ap.cfg_rev < 2) {
        ap.layer_timeout = 0;
        ap.wiggle_layer  = 1;
    }
    ap.cfg_rev = APLUS_CFG_REV;
}

void eeconfig_init_aplus(void) {
    ap = (aplus_config_t){
        .magic = APLUS_MAGIC, .left_handed = false, .led_brightness = 4, .hires = 0,
        .div_v = 2, .div_h = 1,
        .lowres_tick = 160, .key_tick = 240,
        .invert_l = false, .invert_r = false, .flick_threshold = POINTING_DEVICE_GESTURES_THRESHOLD,
        .drag_lines = false, .orientation = 0,
    };
    ap_upgrade();
    // Quarter units, scaled per OS in drag scroll: 32 = 8 ball counts per notch.
    ploopyvia_config.dragscroll_divisor_h = 32;
    ploopyvia_config.dragscroll_divisor_v = 32;
    ap_save();
    dyn_defaults();
    // Apply the defaults now, so a reset at runtime takes effect without a replug.
    swap_hands_off();
    if (aplus_ready) { // first boot runs this before rgblight_layers is set
        ap_apply_led();
        leds_refresh();
    }
}

static int16_t sat16(int32_t v) { return v > INT16_MAX ? INT16_MAX : v < INT16_MIN ? INT16_MIN : v; }

// Undo the device's clockwise turn: rotate the ball's (x, y) clockwise by 45° * orientation.
// Screen coordinates (y down), so clockwise is x' = x cos - y sin, y' = x sin + y cos.
void ap_orient_report(report_mouse_t *r) {
    static int32_t acc_x, acc_y; // 45° step remainders in 1/32768 counts, so slow diagonals lose nothing
    int32_t x = r->x, y = r->y, t;
    for (uint8_t q = ap.orientation >> 1; q; q--) { t = x; x = -y; y = t; } // exact 90° steps
    if (ap.orientation & 1) {
        acc_x += (x - y) * 23170; // 23170 / 32768 = 1/sqrt(2)
        acc_y += (x + y) * 23170;
        x = acc_x / 32768; acc_x -= x * 32768;
        y = acc_y / 32768; acc_y -= y * 32768;
    }
    r->x = sat16(x);
    r->y = sat16(y);
#if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
    // dragscroll_straighten ran on the unrotated ball; at 90° and 270° its axes are swapped.
    // ponytail: at odd 45° steps both axes see equal motion, so straightening barely acts there.
    if (ap.orientation & 2) {
        bool c = drgstraight_cancel_x;
        drgstraight_cancel_x = drgstraight_cancel_y;
        drgstraight_cancel_y = c;
    }
#endif
}

static uint16_t u16(uint8_t *d) { return (uint16_t)d[0] << 8 | d[1]; }
static void put16(uint8_t *d, uint16_t v) { d[0] = v >> 8; d[1] = v & 0xFF; }

static void ap_apply_led(void) {
    rgblight_sethsv_noeeprom(0, 0, RGBLIGHT_VAL_STEP * ap.led_brightness);
}

void aplus_via_set(uint8_t id, uint8_t *d) {
    if (dyn_via_set(id, d)) return;
    switch (id) {
        case id_ap_left_handed:
            ap.left_handed = d[0];
            if (ap.left_handed) swap_hands_on(); else swap_hands_off();
            break;
        case id_ap_led_brightness: ap.led_brightness = MIN(d[0], 4); ap_apply_led(); break;
        case id_ap_hires: ap.hires = MIN(d[0], 2); break;
        case id_ap_div_v: ap.div_v = MAX(d[0], 1); break;
        case id_ap_div_h: ap.div_h = MAX(d[0], 1); break;
        case id_ap_lowres_tick: ap.lowres_tick = MAX(u16(d), 16); break;
        case id_ap_key_tick: ap.key_tick = MAX(u16(d), 16); break;
        case id_ap_invert_l: ap.invert_l = d[0]; break;
        case id_ap_invert_r: ap.invert_r = d[0]; break;
        case id_ap_drag_lines: ap.drag_lines = d[0]; break;
        case id_ap_orientation: ap.orientation = d[0] & 7; break;
        case id_ap_flick_threshold: ap.flick_threshold = MAX(u16(d), 5); break;
        case id_ap_ds_timeout: ap.ds_timeout = d[0]; break;
        case id_ap_flick_window: ap.flick_window = MAX(d[0], 1); break;
        case id_ap_flick_ways: ap.flick_ways = d[0] & 1; break;
        case id_ap_layer_timeout: ap.layer_timeout = d[0]; break;
        case id_ap_wiggle_layer: ap.wiggle_layer = MIN(MAX(d[0], 1), 7); break;
        default: return;
    }
    ap_save(); // small block; Via's separate save only covers plodah's block
}

void aplus_via_get(uint8_t id, uint8_t *d) {
    if (dyn_via_get(id, d)) return;
    switch (id) {
        case id_ap_left_handed: d[0] = ap.left_handed; break;
        case id_ap_led_brightness: d[0] = ap.led_brightness; break;
        case id_ap_hires: d[0] = ap.hires; break;
        case id_ap_div_v: d[0] = ap.div_v; break;
        case id_ap_div_h: d[0] = ap.div_h; break;
        case id_ap_lowres_tick: put16(d, ap.lowres_tick); break;
        case id_ap_key_tick: put16(d, ap.key_tick); break;
        case id_ap_invert_l: d[0] = ap.invert_l; break;
        case id_ap_invert_r: d[0] = ap.invert_r; break;
        case id_ap_drag_lines: d[0] = ap.drag_lines; break;
        case id_ap_orientation: d[0] = ap.orientation; break;
        case id_ap_flick_threshold: put16(d, ap.flick_threshold); break;
        case id_ap_ds_timeout: d[0] = ap.ds_timeout; break;
        case id_ap_flick_window: d[0] = ap.flick_window; break;
        case id_ap_flick_ways: d[0] = ap.flick_ways; break;
        case id_ap_layer_timeout: d[0] = ap.layer_timeout; break;
        case id_ap_wiggle_layer: d[0] = ap.wiggle_layer; break;
        case id_ap_gesture_test: memcpy(d, gesture_test, sizeof(gesture_test)); break;
        case id_ap_version: d[0] = APLUS_FW_VERSION; break;
        case 0: d[0] = VIA_FIRMWARE_VERSION; break; // plodah's menus read this as id_firmware_version
    }
}

/* ---------- Virtual keys ---------- */

static void tap_virtual(uint8_t row, uint8_t col) {
    action_exec(MAKE_KEYEVENT(row, col, true));
    action_exec(MAKE_KEYEVENT(row, col, false));
}

static uint16_t virtual_keycode(uint8_t row, uint8_t col) {
    keypos_t pos = {.row = row, .col = col};
    if (is_swap_hands_on()) {
        pos.row = pgm_read_byte(&hand_swap_config[row][col].row);
        pos.col = pgm_read_byte(&hand_swap_config[row][col].col);
    }
    return keymap_key_to_keycode(layer_switch_get_layer(pos), pos);
}

/* ---------- Flicks: hold the Flick key, or wiggle ("Arm flick") and make one stroke ---------- */

// ARMED waits for the ball to stop after the wiggle, LIVE takes the next stroke past the flick distance.
// RELEASED: the Flick key came up; the pointing task fires, so no key event runs inside another.
enum { FLICK_OFF, FLICK_HOLD, FLICK_RELEASED, FLICK_ARMED, FLICK_LIVE };
static uint8_t  flick_mode;
static int32_t  flick_x, flick_y;
static uint32_t flick_t;     // when the current mode started
static uint32_t ap_activity; // last ball motion or key event
#define FLICK_SETTLE_MS 100

static uint16_t isqrt32(uint32_t n) {
    uint32_t r = 0;
    for (uint32_t b = 1UL << 30; b; b >>= 2) {
        if (n >= r + b) { n -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
    }
    return r;
}

static void flick_set(uint8_t mode) {
    flick_mode = mode;
    flick_x = flick_y = 0;
    flick_t = timer_read32();
    rgblight_set_layer_state(LED_GESTURE, mode != FLICK_OFF && mode != FLICK_ARMED);
}

// 0-7 = E, SE, S, SW, W, NW, N, NE (y points down). 4-way: the bigger axis wins, so each cardinal gets 90°.
static uint8_t flick_dir(int32_t x, int32_t y) {
    int32_t ax = abs(x), ay = abs(y);
    if (!ap.flick_ways && ax * 5 < ay * 12 && ay * 5 < ax * 12) // more than 22.5° off both axes (tan 22.5° ≈ 5/12)
        return x > 0 ? (y > 0 ? 1 : 7) : (y > 0 ? 3 : 5);
    return ax >= ay ? (x > 0 ? 0 : 4) : (y > 0 ? 2 : 6);
}

static bool flick_far(void) {
    uint32_t t = ap.flick_threshold;
    return (uint32_t)(flick_x * flick_x + flick_y * flick_y) >= t * t;
}

// Ends a stroke: fires the flick key if it went far enough, and records it for the tester.
static void flick_finish(void) {
    bool     far  = flick_far();
    uint8_t  dir  = far ? flick_dir(flick_x, flick_y) : 255;
    uint16_t dist = isqrt32((uint32_t)(flick_x * flick_x + flick_y * flick_y));
    gesture_test[0]++;
    gesture_test[1] = dir;
    gesture_test[2] = dist & 0xFF;
    gesture_test[3] = dist >> 8;
    gesture_test[4] = (flick_mode == FLICK_LIVE) | ap.flick_ways << 1;
    flick_set(FLICK_OFF);
    if (!far) return;
    tap_virtual(1, dir);
    blink(1);
}

// Called with the rotated ball (after ap_orient_report), so directions need no orientation fix-up.
void ap_motion_task(report_mouse_t *r) {
    bool moved = r->x || r->y;
    if (moved) ap_activity = timer_read32();
    if (flick_mode == FLICK_RELEASED) flick_finish();
    // One window from the wiggle: settling (ARMED) and the stroke (LIVE) share it.
    if ((flick_mode == FLICK_ARMED || flick_mode == FLICK_LIVE) && timer_elapsed32(flick_t) >= ap.flick_window * 100UL)
        flick_set(FLICK_OFF); // window over: the flick LED goes out
    if (flick_mode == FLICK_ARMED && !moved && timer_elapsed32(ap_activity) >= FLICK_SETTLE_MS) {
        uint32_t armed_at = flick_t;
        flick_set(FLICK_LIVE);
        flick_t = armed_at;
    }
    if (flick_mode != FLICK_HOLD && flick_mode != FLICK_LIVE) return;
    // Clamped so the squares in flick_far cannot overflow.
    flick_x = MIN(MAX(flick_x + r->x, -16384), 16384);
    flick_y = MIN(MAX(flick_y + r->y, -16384), 16384);
    r->x = r->y = 0;
    if (flick_mode == FLICK_LIVE && flick_far()) flick_finish();
}

static bool layer_wiggled; // the wiggle layer is on: it returns to base after idle time even if layer_timeout is 0

// Wiggle actions past plodah's drag scroll / jiggler (mouse_gesture.c).
void ap_gesture_action(uint8_t action) {
    switch (action) {
        case GESTURE_ACTION_ARM_FLICK: flick_set(FLICK_ARMED); break;
        case GESTURE_ACTION_SNIPER:
            ds_state.sniper_a_enabled ^= 1;
            dpi_set_dpi();
            blink(ds_state.sniper_a_enabled ? 1 : 2);
            break;
        case GESTURE_ACTION_DPI_CYCLE:
            cycle_dpi();
            dpi_set_dpi(); // keeps sniper on if it was
            blink(keyboard_config.dpi_config + 1);
            break;
        case GESTURE_ACTION_LAYER_TIMED: // a second wiggle while it is on turns it off
            layer_wiggled = !layer_state_is(ap.wiggle_layer);
            if (layer_wiggled) layer_on(ap.wiggle_layer);
            else layer_off(ap.wiggle_layer);
            blink(layer_wiggled ? 1 : 2);
            break;
    }
}

/* ---------- Keys ---------- */

// Windows and Linux use the descriptor's x120 hi-res multiplier, so one notch is 120 units there.
static bool host_hires(void) {
    os_variant_t os = detected_host_os();
    return os == OS_WINDOWS || os == OS_LINUX;
}
static int16_t notch(void) { return host_hires() ? POINTING_DEVICE_HIRES_SCROLL_MULTIPLIER : 1; }
int16_t ap_scroll_notch(void) { return notch(); }
static report_mouse_t wheel_pending; // wheel keys on buttons and flicks, sent with the next report
static void add_scroll(report_mouse_t *r, uint16_t kc, int16_t amount);
// One real notch with the next report. Wheel keys on buttons, flicks, combos and tap dances use this.
void ap_wheel_notch(uint16_t kc) { add_scroll(&wheel_pending, kc, notch()); }

static bool host_mac(void) {
    os_variant_t os = detected_host_os();
    return os == OS_MACOS || os == OS_IOS;
}
static void tap_os(uint16_t mac, uint16_t other) {
    tap_code16(host_mac() ? mac : other);
}

// Next/Prev App hold Cmd (macOS) or Alt between taps, so quick repeats walk through every app.
#define APP_SWITCH_HOLD_MS 900
static uint8_t  app_mod;  // modifier held for app switching, 0 = none
static uint8_t  app_down; // Next/Prev App keys held: the modifier stays until they are released
static uint32_t app_t;
static void app_release(void) {
    if (app_mod) unregister_mods(app_mod);
    app_mod = 0;
}

bool process_record_aplus(uint16_t keycode, keyrecord_t *record) {
    bool down = record->event.pressed;
    ap_activity = timer_read32();
    // A click or any other key picks the highlighted app. The Flick key does not, so flicks can keep cycling.
    if (down && keycode != OS_APP_NEXT && keycode != OS_APP_PREV && keycode != AP_FLICK) app_release();
    switch (keycode) {
        case KB_DPI_CONFIG: // ploopyco.c already cycled; show the step
            if (down) blink(keyboard_config.dpi_config + 1);
            return true;
        case AP_FLICK:
            if (down) flick_set(FLICK_HOLD);
            else if (flick_mode == FLICK_HOLD) flick_mode = FLICK_RELEASED;
            return false;
        case OS_APP_NEXT:
        case OS_APP_PREV:
            if (down) {
                app_down++;
                uint8_t m = host_mac() ? MOD_BIT(KC_LGUI) : MOD_BIT(KC_LALT);
                if (app_mod != m) {
                    app_release();
                    register_mods(app_mod = m);
                }
                tap_code16(keycode == OS_APP_NEXT ? KC_TAB : S(KC_TAB));
            } else if (app_down) {
                app_down--;
            }
            app_t = timer_read32(); // the hold window counts from the last release
            return false;
        case AP_HAND:
            if (down) {
                uint8_t v = !ap.left_handed;
                aplus_via_set(id_ap_left_handed, &v);
                blink(ap.left_handed ? 1 : 2);
            }
            return false;
        case AP_LED:
            if (down) {
                uint8_t v = ap.led_brightness >= 4 ? 1 : ap.led_brightness + 1;
                aplus_via_set(id_ap_led_brightness, &v);
            }
            return false;
        case OS_DESK_NEXT:
        case OS_DESK_PREV:
            if (down) {
                uint16_t arrow = keycode == OS_DESK_NEXT ? KC_RIGHT : KC_LEFT;
                os_variant_t os = detected_host_os();
                tap_code16(os == OS_WINDOWS ? LCG(arrow) : os == OS_LINUX ? LCA(arrow) : LCTL(arrow));
            }
            return false;
        case MS_WHLU:
        case MS_WHLD:
        case MS_WHLL:
        case MS_WHLR:
            // QMK mousekeys sends 1 unit, which is 1/120 notch on Windows. Send one real notch per press.
            // ponytail: no repeat while held; use a knob for continuous scrolling.
            if (down) ap_wheel_notch(keycode);
            return false;
        case OS_COPY: if (down) tap_os(G(KC_C), C(KC_C)); return false;
        case OS_PASTE: if (down) tap_os(G(KC_V), C(KC_V)); return false;
        case OS_CUT: if (down) tap_os(G(KC_X), C(KC_X)); return false;
        case OS_UNDO: if (down) tap_os(G(KC_Z), C(KC_Z)); return false;
        case OS_REDO: if (down) tap_os(SGUI(KC_Z), C(KC_Y)); return false;
        case OS_ZOOM_IN: if (down) tap_os(G(KC_EQL), C(KC_EQL)); return false;
        case OS_ZOOM_OUT: if (down) tap_os(G(KC_MINS), C(KC_MINS)); return false;
        case OS_ZOOM_RST: if (down) tap_os(G(KC_0), C(KC_0)); return false;
    }
    return true;
}

/* ---------- Knobs ---------- */

typedef struct {
    uint8_t  addr;
    uint16_t position, deadzone_center;
    uint32_t idle;
    int32_t  tick_acc;  // low-res notch / key tick accumulator
    int32_t  smooth_acc;
} wheel_t;
static wheel_t wheels[2] = {{.addr = TMAG5273_D0_I2C_ADDRESS}, {.addr = TMAG5273_D1_I2C_ADDRESS}};
static uint32_t last_read = 0;

static bool is_wheel_kc(uint16_t kc) { return kc >= MS_WHLU && kc <= MS_WHLR; }

// Adds a scroll of `amount` (signed, along the key's own direction) to the report.
static void add_scroll(report_mouse_t *r, uint16_t kc, int16_t amount) {
    switch (kc) {
        case MS_WHLU: r->v += amount; break;
        case MS_WHLD: r->v -= amount; break;
        case MS_WHLL: r->h -= amount; break;
        case MS_WHLR: r->h += amount; break;
    }
}

static void wheel_task(uint8_t w, report_mouse_t *r, uint32_t elapsed) {
    wheel_t *wh = &wheels[w];
    uint16_t raw = tmag5273_get_angle(wh->addr);
    if (raw >= TMAG5273_MAX_SENSOR_VALUE) return; // failed I2C read leaves junk
    int16_t dz = calculate_deadzone_distance(raw, &wh->deadzone_center);
    int16_t delta = calculate_wheel_delta(raw, wh->position);
    wh->position = raw;
    if ((w == 0 && ap.invert_l) || (w == 1 && ap.invert_r)) delta = -delta;

    // Same jitter guard as Ploopy: after a quiet spell, re-centre the deadzone once.
    if (abs(delta) > 2) wh->idle = 0;
    else if (wh->idle < TMAG5273_DEADZONE_PROTECTOR_TIMEOUT) wh->idle += elapsed;
    if (wh->idle >= TMAG5273_DEADZONE_PROTECTOR_TIMEOUT && wh->idle < TMAG5273_DEADZONE_PROTECTOR_TIMEOUT * 2) {
        wh->deadzone_center = wh->position;
        wh->idle = TMAG5273_DEADZONE_PROTECTOR_TIMEOUT * 4;
    }
    if (delta == 0) return;
    // As stock: no scrolling while this knob's own button is pressed.
    if (matrix_is_on(0, 6 + w)) { wh->tick_acc = wh->smooth_acc = 0; return; }

    // Positive delta = "down" key (col 1 / 3), negative = "up" key (col 0 / 2).
    uint8_t  col = w * 2 + (delta > 0);
    uint16_t kc  = virtual_keycode(2, col);
    if (kc == KC_NO) return;
    // Direction change resets partial ticks so a reversal responds at once.
    if ((wh->tick_acc > 0) != (delta > 0)) wh->tick_acc = 0;

    if (is_wheel_kc(kc)) {
        bool smooth = ap.hires == 1 || (ap.hires == 0 && host_hires());
        if (smooth) {
            if (dz > TMAG5273_WHEEL_DEADZONE - 10 || dz < -TMAG5273_WHEEL_DEADZONE + 10) {
                bool vertical = kc == MS_WHLU || kc == MS_WHLD;
                wh->smooth_acc += abs(delta);
                uint8_t div = vertical ? ap.div_v : ap.div_h;
                add_scroll(r, kc, wh->smooth_acc / div);
                wh->smooth_acc %= div;
            }
        } else {
            wh->tick_acc += delta;
            for (uint8_t n = 0; abs(wh->tick_acc) >= ap.lowres_tick; n++) {
                if (n == 4) { wh->tick_acc = 0; break; }
                add_scroll(r, kc, notch());
                wh->tick_acc += wh->tick_acc > 0 ? -(int32_t)ap.lowres_tick : ap.lowres_tick;
            }
        }
        return;
    }
    wh->tick_acc += delta;
    for (uint8_t n = 0; abs(wh->tick_acc) >= ap.key_tick; n++) {
        if (n == 4) { wh->tick_acc = 0; break; } // a jump this big is a glitch, not a turn
        tap_virtual(2, col);
        wh->tick_acc += delta > 0 ? -(int32_t)ap.key_tick : ap.key_tick;
    }
}

// Drag scroll output in whole notches (Windows/Linux; elsewhere one unit already is a line).
static void drag_to_lines(report_mouse_t *r) {
    static int32_t  acc_v, acc_h;
    static uint32_t last_move;
    if (!ap.drag_lines || !host_hires()) { acc_v = acc_h = 0; return; }
    // A pause of 200 ms ends the drag: drop the remainder so the next drag starts from zero.
    if (r->v || r->h) last_move = timer_read32();
    else if (timer_elapsed32(last_move) >= 200) acc_v = acc_h = 0;
    int16_t n = notch();
    acc_v += r->v; r->v = acc_v / n * n; acc_v -= r->v;
    acc_h += r->h; r->h = acc_h / n * n; acc_h -= r->h;
}

report_mouse_t pointing_device_task_aplus(report_mouse_t r) {
    // Runs after drag scroll, so r.h/r.v hold only drag scroll here.
    drag_to_lines(&r);
    r.v += wheel_pending.v;
    r.h += wheel_pending.h;
    wheel_pending.v = wheel_pending.h = 0;
    if (app_mod && !app_down && timer_elapsed32(app_t) >= APP_SWITCH_HOLD_MS) app_release();
    // Toggled layers clear after idle time, same rules as drag scroll below. Held MO() layers keep a button down.
    if (layer_wiggled && !layer_state_is(ap.wiggle_layer)) layer_wiggled = false;
    uint8_t layer_s = ap.layer_timeout ? ap.layer_timeout : layer_wiggled ? WIGGLE_LAYER_FALLBACK_S : 0;
    if (layer_s && layer_state && !matrix_get_row(0) && timer_elapsed32(ap_activity) >= layer_s * 1000UL) {
        if (ap.layer_timeout) layer_clear();
        else layer_off(ap.wiggle_layer);
        layer_wiggled = false;
        blink(1);
    }
    // Toggled drag scroll ends after ds_timeout idle seconds. Only row 0 is real buttons: while any is held
    // (a momentary drag key, the P_DRGTD hold, a combo) it stays. Lock, layer and permanent modes are separate flags.
    if (ap.ds_timeout && ds_state.enabled_bypress && !matrix_get_row(0) && timer_elapsed32(ap_activity) >= ap.ds_timeout * 1000UL) {
        better_dragscroll_set_toggled(false);
        blink(1);
    }
    if (layer_changed) {
        layer_changed = false;
        led_update_better_dragscroll(host_keyboard_led_state());
    }
    uint32_t elapsed = timer_elapsed32(last_read);
    if (elapsed > 10) {
        last_read = timer_read32();
        wheel_task(0, &r, elapsed);
        wheel_task(1, &r, elapsed);
    }
    return r;
}

/* ---------- Init ---------- */

void keyboard_pre_init_user(void) {
    gpio_set_pin_output_push_pull(TMAG5273_D0_PWR_PIN);
    gpio_set_pin_output_push_pull(TMAG5273_D1_PWR_PIN);
    gpio_write_pin_low(TMAG5273_D0_PWR_PIN);
    gpio_write_pin_low(TMAG5273_D1_PWR_PIN);
}

static void wheel_init(uint8_t w, pin_t power) {
    gpio_write_pin_high(power);
    wait_us(370); // TMAG power-up time plus margin
    tmag5273_init_device(wheels[w].addr);
    wait_ms(20);
    wheels[w].position = wheels[w].deadzone_center = tmag5273_get_angle(wheels[w].addr);
}

void keyboard_post_init_aplus(void) {
    tmag5273_init();
    wheel_init(0, TMAG5273_D0_PWR_PIN);
    wheel_init(1, TMAG5273_D1_PWR_PIN);

    eeconfig_read_user_datablock(&ap, APLUS_EE_OFFSET, sizeof(ap));
    if (ap.magic != APLUS_MAGIC) eeconfig_init_user(); // first boot after flashing: defaults for both blocks
    if (ap.cfg_rev != APLUS_CFG_REV) { // older A+ firmware: only the newer fields get defaults
        uint8_t prev_rev = ap.cfg_rev > APLUS_CFG_REV ? 0 : ap.cfg_rev;
        ap_upgrade();
        ap_save();
        if (prev_rev < 3) { // rev 3: toggled drag scroll ends on any click by default
            ploopyvia_config_load();
            ploopyvia_config.dragscroll_enable_end_on_keypress = true;
            ploopyvia_config_save();
        }
    }
    // Guard against bad EEPROM bytes: these are divisors / loop steps.
    ap.div_v = MAX(ap.div_v, 1);
    ap.div_h = MAX(ap.div_h, 1);
    ap.key_tick = MAX(ap.key_tick, 16);
    ap.lowres_tick = MAX(ap.lowres_tick, 16);
    ap.led_brightness = MIN(ap.led_brightness, 4);
    ap.flick_threshold = MAX(ap.flick_threshold, 5);
    ap.orientation &= 7;
    ap.flick_window = MAX(ap.flick_window, 1);
    ap.flick_ways &= 1;
    ap.wiggle_layer = MIN(MAX(ap.wiggle_layer, 1), 7);
    if (ap.left_handed) swap_hands_on();
    dyn_init();

    rgblight_layers = my_rgb_layers;
    rgblight_enable_noeeprom();
    rgblight_mode_noeeprom(RGBLIGHT_MODE_STATIC_LIGHT);
    ap_apply_led();
    leds_refresh();
    aplus_ready = true;
}

/* ---------- Via: restart into the RP2040 bootloader (the page's Flash tab, command 0x0B) ---------- */

bool via_command_kb(uint8_t *data, uint8_t length) {
    if (data[0] != id_bootloader_jump) return false;
    raw_hid_send(data, length); // reply first so the page knows it worked
    wait_ms(100);
    reset_keyboard();
    return true;
}
