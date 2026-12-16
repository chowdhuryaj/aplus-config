/* Ploopy A+ with plodah's Via menus.
 * Copyright 2023 Colin Lam (Ploopy Corporation), 2025 Plodah, 2026 AJ.
 * GPL-2.0-or-later.
 *
 * Matrix row 0 = the 8 real buttons. Rows 1-3 are virtual keys this file fires:
 *   row 1, cols 0-7: flick gestures E, SE, S, SW, W, NW, N, NE (hold Flick key and roll the ball,
 *                    or tap Flick inside a tap dance, then flick once; secondary set on gesture layers)
 *   row 2, cols 0-3: left knob up, left knob down, right knob up, right knob down
 *   row 3, cols 0-7: primary ball gestures E, SE, S, SW, W, NW, N, NE (active directly on layers 1-7
 *                    without drag scroll whenever at least one direction is bound on that layer)
 * So knob turns and flicks are per-layer keymap entries that Via and the A+ page can edit.
 * A knob key set to a wheel keycode (MS_WHLU/D/L/R) scrolls smoothly instead of ticking.
 * Left-hand mode is QMK swap-hands: every layer, flick and knob is mirrored left to right.
 */
#include QMK_KEYBOARD_H
#include "keymap_introspection.h"
#include "rgblight.h"
#include "../../../common/tmag5273wheel.h"
#include "raw_hid.h"
#include "usb_main.h"        // USB_DRIVER, usbWakeupHost (ChibiOS)
#include "drivers/sensors/pmw33xx_common.h" // pmw33xx_write, REG_Motion_Burst
#ifndef USB_GETSTATUS_REMOTE_WAKEUP_ENABLED
#    define USB_GETSTATUS_REMOTE_WAKEUP_ENABLED (2U) // as chibios.c, which keeps it private
#endif
bool pmw33xx_check_signature(uint8_t sensor); // pmw33xx_common.c, not in its header

enum layers { _BASE, _L1, _CONTROL };
#define _FNA _CONTROL // plodah aliases refer to these
#define _FNB _CONTROL

// QK_KB range: Via names these from customKeycodes, in this order. Max 32.
enum keymap_keycodes {
    KB_DPI_CONFIG = QK_KB_0,
    DPI_SNIPER_A_MOMENTARY = QK_KB_7, // 1–6 retired; keep saved keycodes stable
    DPI_SNIPER_A_TOGGLE,
    DPI_SNIPER_B_MOMENTARY,
    DPI_SNIPER_B_TOGGLE,
    AP_UNUSED_DRAAM, // was drag action A: slot kept so later keycodes keep their numbers
    AP_UNUSED_DRABM, // was drag action B
    PMW_CCW,
    PMW_CW,
    PMW_RST,
    AP_FLICK = QK_KB_27, // 16–26 retired
    AP_HAND,      // swap right/left-hand mode
    AP_LED,       // LED brightness step
    OS_DESK_NEXT, // next desktop / space, OS aware
    OS_DESK_PREV,
};
_Static_assert((uint16_t)OS_DESK_PREV <= (uint16_t)QK_KB_31, "too many QK_KB keycodes for Via");

// QK_USER range: OS-aware editing and zoom keys (Cmd on macOS, Ctrl elsewhere) and app switching (Cmd+Tab / Alt+Tab).
enum user_keycodes {
    OS_COPY = QK_USER_0, OS_PASTE, OS_CUT, OS_UNDO, OS_REDO, OS_APP_NEXT, OS_APP_PREV,
    OS_ZOOM_IN, OS_ZOOM_OUT, OS_ZOOM_RST,
    OS_TAB_NEW, OS_TAB_NEXT, OS_TAB_PREV, OS_TAB_CLOSE, OS_WIN_CLOSE, OS_SEL_ALL,
    OS_DEL_WORD, OS_BSPC_WORD, OS_SEL_WORD, OS_WORD_LEFT, OS_WORD_RIGHT, OS_SEL_WORD_L, OS_SEL_WORD_R,
    OS_DEL_LINE, OS_BSPC_LINE, OS_SEL_LINE, OS_LINE_START, OS_LINE_END, OS_SEL_LINE_L, OS_SEL_LINE_R,
    AP_SCROLL_MODE,
};
_Static_assert((uint16_t)OS_SEL_LINE_R == 0x7E5D, "OS keycode table out of sync with via.js");
_Static_assert((uint16_t)AP_SCROLL_MODE == 0x7E5E, "AP_SCROLL_MODE out of sync with via.js");

enum { TD_DRAGSCROLL };

#include "common.c"

#define FLICKS_DEFAULT OS_DESK_NEXT, OS_PASTE, OS_COPY, OS_CUT, OS_DESK_PREV, OS_UNDO, KC_MPLY, OS_REDO
#define FLICKS_NONE _______, _______, _______, _______, _______, _______, _______, _______
#define BALL_NONE XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX
#define KNOBS_NONE _______, _______, _______, _______
#define LAYOUT_A(...) LAYOUT(__VA_ARGS__) // expands the group macros before LAYOUT counts arguments

// LAYOUT order: TLL, TL, TR, TRR, BL, BR, knob-left button, knob-right button,
//               flicks E SE S SW W NW N NE, knobs L-up L-down R-up R-down,
//               primary ball gestures E SE S SW W NW N NE (row 3, layers 1-7).
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [_BASE] = LAYOUT_A(
        MS_BTN4, MS_BTN5, P_DRGTD, MS_BTN2, MS_BTN1, MS_BTN3, AP_FLICK, TG(_CONTROL),
        FLICKS_DEFAULT,
        MS_WHLU, MS_WHLD, MS_WHLL, MS_WHLR,
        BALL_NONE),
    [_L1] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE, BALL_NONE),
    [_CONTROL] = LAYOUT_A(
        KB_DPI_CONFIG, AP_LED, P_SNTGA, KC_MPLY, AP_HAND, P_DRGTD, TG(_CONTROL), TG(_CONTROL),
        FLICKS_NONE,
        KC_VOLD, KC_VOLU, KC_VOLD, KC_VOLU,
        BALL_NONE),
    [3] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE, BALL_NONE),
    [4] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE, BALL_NONE),
    [5] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE, BALL_NONE),
    [6] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE, BALL_NONE),
    [7] = LAYOUT_A(_______, _______, _______, _______, _______, _______, _______, _______, FLICKS_NONE, KNOBS_NONE, BALL_NONE),
};

// Left-hand mirror ({col, row} each). Row 0: BL<->BR, TLL<->TRR, TL<->TR, knob buttons.
// Rows 1 & 3 gestures E SE S SW W NW N NE: E<->W, SE<->SW, NE<->NW. Row 2: left knob <-> right knob.
const keypos_t PROGMEM hand_swap_config[MATRIX_ROWS][MATRIX_COLS] = {
    {{5, 0}, {4, 0}, {3, 0}, {2, 0}, {1, 0}, {0, 0}, {7, 0}, {6, 0}},
    {{4, 1}, {3, 1}, {2, 1}, {1, 1}, {0, 1}, {7, 1}, {6, 1}, {5, 1}},
    {{2, 2}, {3, 2}, {0, 2}, {1, 2}, {4, 2}, {5, 2}, {6, 2}, {7, 2}},
    {{4, 3}, {3, 3}, {2, 3}, {1, 3}, {0, 3}, {7, 3}, {6, 3}, {5, 3}},
};

/* ---------- LEDs: colours per layer, actions and alerts (set over Via, id 143) ---------- */

// HSV values here are placeholders; leds_refresh() copies the stored colours in.
// Later RGB layers draw over earlier ones, so the list order is the priority (last wins).
static rgblight_segment_t led_layer_seg[]   = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_sniper_seg[]  = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_drag_seg[]    = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_gesture_seg[] = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_GESTUREYELLOW});
static rgblight_segment_t led_changed_seg[] = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_OPTIONCHANGED});
static rgblight_segment_t led_combo_seg[]   = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_hand_seg[]    = RGBLIGHT_LAYER_SEGMENTS({0, 1, HSV_NAVBLUE}, {1, 1, HSV_NAVBLUE});
static rgblight_segment_t led_alert_seg[]   = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_RED});
const rgblight_segment_t *const PROGMEM my_rgb_layers[] = RGBLIGHT_LAYERS_LIST(
    led_layer_seg, led_sniper_seg, led_drag_seg, led_gesture_seg, led_changed_seg, led_combo_seg, led_hand_seg, led_alert_seg);
enum { LED_LAYER, LED_SNIPER, LED_DRAG, LED_GESTURE, LED_CHANGED, LED_COMBO, LED_HAND, LED_ALERT, LED_COUNT };
_Static_assert(LED_COUNT <= RGBLIGHT_MAX_LAYERS, "raise RGBLIGHT_MAX_LAYERS");
// Colour slots (dyn.colour index)
enum { COL_FLICK = 8, COL_CONFIRM, COL_RIGHT, COL_LEFT, COL_DRAG, COL_SNIPER, COL_COMBO, COL_ALERT };
// ap.led_flags bits: which action lighting is on
#define LEDF_HAND 0x01   // hand-swap animation
#define LEDF_DRAG 0x02   // drag scroll colour while it is on
#define LEDF_SNIPER 0x04 // sniper colour while it is on
#define LEDF_DPI 0x08    // DPI step blink
#define LEDF_COMBO 0x10  // combo / override fired flash
#define LEDF_FLICK 0x20  // flick fired blink
#define LEDF_ALL 0x3F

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
    set_seg(led_sniper_seg, COL_SNIPER);
    set_seg(led_drag_seg, COL_DRAG);
    set_seg(led_gesture_seg, COL_FLICK);
    set_seg(led_changed_seg, COL_CONFIRM);
    set_seg(led_combo_seg, COL_COMBO);
    set_seg(led_alert_seg, COL_ALERT);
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
    uint8_t  led_flags;       // rev 4 (byte was the wiggle layer): LEDF_* action lighting bits
    bool     combo_mirror;    // rev 4: combos and hold-chords follow left-hand mirroring
    uint8_t  taphold_flags;   // rev 4: bit 0 permissive hold, 1 hold on other key press, 2 retro tapping
    uint16_t tapping_term;    // rev 4: tap-hold keys (LT/MT), 50-1000 ms; tap dances have their own
    uint16_t quick_tap_term;  // rev 4: 0-500 ms
    uint8_t  mac_scroll_pace; // rev 5: min ms between discrete ticks on non-hires hosts like macOS (0 = off)
} aplus_config_t;
_Static_assert(sizeof(aplus_config_t) == 29, "append new fields and bump APLUS_CFG_REV");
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
    id_ap_gesture_test = 138, // read-only: last flick for the page's tester (137 was the wiggle layer)
    id_ap_mac_pace = 139,
    id_ap_led_flags = 144,
    id_ap_combo_mirror,   // 145
    id_ap_tapping_term,   // 146
    id_ap_quick_tap_term, // 147
    id_ap_taphold_flags,  // 148 (151-154: hold-chords in aplus_dynamic.c)
};
#define APLUS_FW_VERSION 10
#define APLUS_CFG_REV 5

// Last stroke for the page's tester (Via 138): seq, direction (255 = too short), distance lo/hi,
// flags (bit 0 one-shot flick from a tap dance tap, bit 1 4-way, bit 2 primary ball gesture).
// seq counts every finished stroke.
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
    if (ap.cfg_rev < 2) ap.layer_timeout = 0;
    if (ap.cfg_rev < 4) {
        ap.led_flags      = LEDF_ALL;
        ap.combo_mirror   = true;
        ap.taphold_flags  = 0;
        ap.tapping_term   = TAPPING_TERM;
        ap.quick_tap_term = 120;
    }
    if (ap.cfg_rev < 5) ap.mac_scroll_pace = 45;
    ap.cfg_rev = APLUS_CFG_REV;
}

void eeconfig_init_aplus(void) {
    ap = (aplus_config_t){
        .magic = APLUS_MAGIC, .left_handed = false, .led_brightness = 4, .hires = 0,
        .div_v = 2, .div_h = 1,
        .lowres_tick = 240, .key_tick = 240,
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

static uint32_t hand_t;        // hand-swap animation start
static uint8_t  hand_phase;    // 0 old colour, 1 sweep, 2 new colour, 3 done
static bool     hand_anim_on;
static bool     hand_to_left;
static void hand_anim_start(bool to_left) {
    hand_anim_on = true;
    hand_to_left = to_left;
    hand_phase   = 0xFF; // forces the first draw
    hand_t       = timer_read32();
}

bool     ap_combo_mirror(void) { return ap.combo_mirror; }
uint16_t ap_tapping_term(void) { return ap.tapping_term; }

void aplus_via_set(uint8_t id, uint8_t *d) {
    if (dyn_via_set(id, d)) return;
    switch (id) {
        case id_ap_left_handed: {
            bool was = ap.left_handed;
            ap.left_handed = d[0] != 0;
            if (ap.left_handed) swap_hands_on(); else swap_hands_off();
            if (was != ap.left_handed && aplus_ready && (ap.led_flags & LEDF_HAND)) hand_anim_start(ap.left_handed);
            break;
        }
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
        case id_ap_led_flags: ap.led_flags = d[0] & LEDF_ALL; break;
        case id_ap_combo_mirror: ap.combo_mirror = d[0] != 0; break;
        case id_ap_tapping_term: ap.tapping_term = MIN(MAX(u16(d), 50), 1000); break;
        case id_ap_quick_tap_term: ap.quick_tap_term = MIN(u16(d), 500); break;
        case id_ap_taphold_flags: ap.taphold_flags = d[0] & 7; break;
        case id_ap_mac_pace: ap.mac_scroll_pace = MIN(d[0], 120); break;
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
        case id_ap_led_flags: d[0] = ap.led_flags; break;
        case id_ap_combo_mirror: d[0] = ap.combo_mirror; break;
        case id_ap_tapping_term: put16(d, ap.tapping_term); break;
        case id_ap_quick_tap_term: put16(d, ap.quick_tap_term); break;
        case id_ap_taphold_flags: d[0] = ap.taphold_flags; break;
        case id_ap_mac_pace: d[0] = ap.mac_scroll_pace; break;
        case id_ap_gesture_test: memcpy(d, gesture_test, sizeof(gesture_test)); break;
        case id_ap_version: d[0] = APLUS_FW_VERSION; break;
        case 0: d[0] = VIA_FIRMWARE_VERSION; break; // plodah's menus read this as id_firmware_version
    }
}

/* ---------- Tap-hold (LT/MT keys); get_tapping_term is in aplus_dynamic.c ---------- */

uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) { return ap.quick_tap_term; }
bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) { return ap.taphold_flags & 1; }
bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) { return ap.taphold_flags & 2; }
bool get_retro_tapping(uint16_t keycode, keyrecord_t *record) { return ap.taphold_flags & 4; }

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

/* ---------- Flicks: hold the Flick key (fires each threshold), or tap it in a tap dance for one stroke ---------- */

// LIVE takes the next stroke past the flick distance within flick_window.
enum { FLICK_OFF, FLICK_HOLD, FLICK_LIVE };
static uint8_t  flick_mode;
static bool     flick_fired; // true once at least one stroke fired during the current FLICK_HOLD
static int32_t  flick_x, flick_y;
static int32_t  pri_x, pri_y; // primary ball gesture accumulator (row 3, active on non-home non-dragscroll layers)
static uint8_t  pri_layer;    // layer when pri_x/pri_y started accumulating
static uint32_t pri_t;        // last ball motion during primary gesture accumulation
static uint32_t flick_t;      // when the current mode started
static uint32_t ap_activity;  // last ball motion or key event
static uint32_t ap_motion_t;  // last ball motion
static bool     ap_moved;     // ball moved since the last housekeeping pass (USB remote wakeup)
#define PRI_IDLE_RESET_MS 250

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
    flick_fired = false;
    flick_x = flick_y = 0;
    pri_x = pri_y = 0;
    flick_t = timer_read32();
    rgblight_set_layer_state(LED_GESTURE, mode != FLICK_OFF);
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

static void flick_record(uint8_t dir, uint16_t dist, uint8_t flags) {
    gesture_test[0]++;
    gesture_test[1] = dir;
    gesture_test[2] = dist & 0xFF;
    gesture_test[3] = dist >> 8;
    gesture_test[4] = flags | ap.flick_ways << 1;
}

// Fires the current flick stroke and records it for the tester.
// In FLICK_HOLD, resets the accumulator so continuing to roll fires again every threshold;
// in FLICK_LIVE (one-shot from a tap dance tap), returns to FLICK_OFF after the single stroke.
static void flick_fire(void) {
    uint8_t  dir   = flick_dir(flick_x, flick_y);
    uint16_t dist  = isqrt32((uint32_t)(flick_x * flick_x + flick_y * flick_y));
    bool     armed = flick_mode == FLICK_LIVE;
    flick_record(dir, dist, armed ? 1 : 0);
    if (armed) {
        flick_set(FLICK_OFF);
    } else {
        flick_x = flick_y = 0;
        flick_fired = true;
    }
    tap_virtual(1, dir);
    if (ap.led_flags & LEDF_FLICK) blink(1);
}

static void flick_release(void) {
    if (flick_mode != FLICK_HOLD) return;
    if (!flick_fired)
        flick_record(255, isqrt32((uint32_t)(flick_x * flick_x + flick_y * flick_y)), 0);
    flick_set(FLICK_OFF);
}

uint16_t ap_flick_threshold(void) { return ap.flick_threshold; }
static bool hc_drag_was_toggled;
void ap_hc_drag_set(bool on) {
    if (on) {
        hc_drag_was_toggled = ds_state.toggled;
        better_dragscroll_momentary(true);
    } else if (hc_drag_was_toggled) {
        hc_drag_was_toggled = false;
        better_dragscroll_set_toggled(true);
    } else {
        better_dragscroll_momentary(false);
    }
}
void ap_hc_flick_led(bool on) { rgblight_set_layer_state(LED_GESTURE, on || flick_mode != FLICK_OFF); }
void ap_hc_flick_fire_vec(int32_t x, int32_t y) {
    uint8_t  dir  = flick_dir(x, y);
    uint16_t dist = isqrt32((uint32_t)(x * x + y * y));
    flick_record(dir, dist, 0);
    tap_virtual(1, dir);
    if (ap.led_flags & LEDF_FLICK) blink(1);
}

static void ap_toggle_scroll_mode(void);

// Custom keys supported inside tap dance slots (aplus_dynamic.c).
// AP_FLICK on Hold/Tap+Hold acts as FLICK_HOLD until release; on Tap/Double-Tap arms one stroke (FLICK_LIVE).
bool ap_td_custom(uint16_t kc, bool down, bool held) {
    // A configurable dance has already decided tap versus hold. Do not nest TD(0).
    if (kc == P_DRGTD) {
        if (held) better_dragscroll_momentary(down);
        else if (down) better_dragscroll_set_toggled(!ds_state.enabled_bypress);
        return true;
    }
    if (down) better_dragscroll_end_on_keypress();
    if (kc == AP_SCROLL_MODE) {
        if (down) ap_toggle_scroll_mode();
        return true;
    }
    if (kc != AP_FLICK) return ap_os_exec(kc, down);
    if (down) flick_set(held ? FLICK_HOLD : FLICK_LIVE);
    else flick_release();
    return true;
}

// True on non-home layers (1..7) without drag scroll active whenever at least one row-3 gesture is bound.
static bool primary_gestures_active(uint8_t top_layer) {
    if (top_layer == 0) return false;
    if (ds_state.enabled_bylock || ds_state.enabled_bypress) return false;
    for (uint8_t col = 0; col < 8; col++) {
        uint16_t kc = virtual_keycode(3, col);
        if (kc != KC_NO && kc != KC_TRNS) return true;
    }
    return false;
}

// Called with the rotated ball (after ap_orient_report), so directions need no orientation fix-up.
void ap_motion_task(report_mouse_t *r) {
    report_mouse_t live = pointing_device_get_report();
    if (live.x || live.y || live.h || live.v) {
        live.x = live.y = live.h = live.v = 0;
        pointing_device_set_report(live);
    }
    if (layer_changed) {
        layer_changed = false;
        led_update_better_dragscroll(host_keyboard_led_state());
    }
    bool moved = r->x || r->y;
    if (moved) {
        ap_activity = ap_motion_t = timer_read32();
        ap_moved = true;
    }
    if (ap_hc_motion_task(r)) return;
    // A held flick whose button is no longer down (missed release, USB resume clearing keys) ends here.
    if (flick_mode == FLICK_HOLD && !matrix_get_row(0)) flick_release();
    if (flick_mode == FLICK_LIVE && timer_elapsed32(flick_t) >= ap.flick_window * 100UL)
        flick_set(FLICK_OFF); // window over: the flick LED goes out
    if (flick_mode == FLICK_HOLD || flick_mode == FLICK_LIVE) {
        // Clamped so the squares in flick_far cannot overflow.
        flick_x = MIN(MAX(flick_x + r->x, -16384), 16384);
        flick_y = MIN(MAX(flick_y + r->y, -16384), 16384);
        r->x = r->y = 0;
        if (flick_far()) flick_fire();
        return;
    }
    uint8_t top = get_highest_layer(layer_state);
    if (flick_mode == FLICK_OFF && primary_gestures_active(top)) {
        if (top != pri_layer || (!moved && (pri_x || pri_y) && timer_elapsed32(pri_t) >= PRI_IDLE_RESET_MS)) {
            pri_x = pri_y = 0;
            pri_layer = top;
        }
        if (moved) {
            pri_t = timer_read32();
            pri_x = MIN(MAX(pri_x + r->x, -16384), 16384);
            pri_y = MIN(MAX(pri_y + r->y, -16384), 16384);
        }
        r->x = r->y = 0;
        uint32_t t = ap.flick_threshold;
        if ((uint32_t)(pri_x * pri_x + pri_y * pri_y) >= t * t) {
            uint8_t  dir  = flick_dir(pri_x, pri_y);
            uint16_t dist = isqrt32((uint32_t)(pri_x * pri_x + pri_y * pri_y));
            pri_x = pri_y = 0;
            flick_record(dir, dist, 4); // bit 2 = primary ball gesture
            tap_virtual(3, dir);
            if (ap.led_flags & LEDF_FLICK) blink(1);
        }
        return;
    }
    pri_x = pri_y = 0;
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
static void tap_os2(uint16_t a, uint16_t b) {
    tap_code16_delay(a, 10);
    wait_ms(10);
    tap_code16_delay(b, 10);
}
static void hold_os(bool down, uint16_t mac, uint16_t other) {
    uint16_t k = host_mac() ? mac : other;
    if (down) register_code16(k);
    else unregister_code16(k);
}

// Next/Prev App hold Cmd (macOS) or Alt between taps, so quick repeats walk through every app.
static uint8_t  app_mod;  // modifier held for app switching, 0 = none
static uint8_t  app_down; // Next/Prev App keys held: the modifier stays until they are released
static uint32_t app_t;
static void app_release(void) {
    if (app_mod) unregister_mods(app_mod);
    app_mod = 0;
}

bool ap_os_repeat_ok(uint16_t kc) {
    if (kc == OS_DESK_NEXT || kc == OS_DESK_PREV) return true;
    return kc >= OS_COPY && kc <= OS_SEL_LINE_R && kc != OS_APP_NEXT && kc != OS_APP_PREV;
}

// Every OS_* keycode, from a key, tap dance or hold-chord. false = not one of them.
bool ap_os_exec(uint16_t kc, bool down) {
    switch (kc) {
        case OS_APP_NEXT:
        case OS_APP_PREV:
            if (down) {
                app_down++;
                uint8_t m = host_mac() ? MOD_BIT(KC_LGUI) : MOD_BIT(KC_LALT);
                if (app_mod != m) {
                    app_release();
                    register_mods(app_mod = m);
                }
                tap_code16(kc == OS_APP_NEXT ? KC_TAB : S(KC_TAB));
            } else if (app_down) {
                app_down--;
                if (!app_down && !ploopyvia_config.task_switch_delay) app_release();
            }
            app_t = timer_read32(); // the hold window counts from the last release
            break;
        case OS_DESK_NEXT:
        case OS_DESK_PREV:
            if (down) {
                uint16_t     arrow = kc == OS_DESK_NEXT ? KC_RIGHT : KC_LEFT;
                os_variant_t os    = detected_host_os();
                tap_code16(os == OS_WINDOWS ? LCG(arrow) : os == OS_LINUX ? LCA(arrow) : LCTL(arrow));
            }
            break;
        case OS_COPY: if (down) tap_os(G(KC_C), C(KC_C)); break;
        case OS_PASTE: if (down) tap_os(G(KC_V), C(KC_V)); break;
        case OS_CUT: if (down) tap_os(G(KC_X), C(KC_X)); break;
        case OS_UNDO: if (down) tap_os(G(KC_Z), C(KC_Z)); break;
        case OS_REDO: if (down) tap_os(LSG(KC_Z), C(KC_Y)); break;
        case OS_ZOOM_IN: if (down) tap_os(G(KC_EQL), C(KC_EQL)); break;
        case OS_ZOOM_OUT: if (down) tap_os(G(KC_MINS), C(KC_MINS)); break;
        case OS_ZOOM_RST: if (down) tap_os(G(KC_0), C(KC_0)); break;
        case OS_TAB_NEW: if (down) tap_os(G(KC_T), C(KC_T)); break;
        case OS_TAB_CLOSE: if (down) tap_os(G(KC_W), C(KC_W)); break;
        case OS_WIN_CLOSE: if (down) tap_os(G(KC_Q), A(KC_F4)); break;
        case OS_SEL_ALL: if (down) tap_os(G(KC_A), C(KC_A)); break;
        case OS_TAB_NEXT: hold_os(down, C(KC_TAB), C(KC_TAB)); break;
        case OS_TAB_PREV: hold_os(down, LCS(KC_TAB), LCS(KC_TAB)); break;
        case OS_DEL_WORD: hold_os(down, A(KC_DEL), C(KC_DEL)); break;
        case OS_BSPC_WORD: hold_os(down, A(KC_BSPC), C(KC_BSPC)); break;
        case OS_WORD_LEFT: hold_os(down, A(KC_LEFT), C(KC_LEFT)); break;
        case OS_WORD_RIGHT: hold_os(down, A(KC_RGHT), C(KC_RGHT)); break;
        case OS_SEL_WORD_L: hold_os(down, LSA(KC_LEFT), LCS(KC_LEFT)); break;
        case OS_SEL_WORD_R: hold_os(down, LSA(KC_RGHT), LCS(KC_RGHT)); break;
        case OS_LINE_START: hold_os(down, G(KC_LEFT), KC_HOME); break;
        case OS_LINE_END: hold_os(down, G(KC_RGHT), KC_END); break;
        case OS_SEL_LINE_L: hold_os(down, LSG(KC_LEFT), S(KC_HOME)); break;
        case OS_SEL_LINE_R: hold_os(down, LSG(KC_RGHT), S(KC_END)); break;
        case OS_SEL_WORD:
            if (!down) break;
            if (host_mac()) tap_os2(A(KC_LEFT), LSA(KC_RGHT));
            else tap_os2(C(KC_LEFT), LCS(KC_RGHT));
            break;
        case OS_DEL_LINE:
            if (!down) break;
            if (host_mac()) tap_os2(LSG(KC_RGHT), KC_DEL);
            else tap_os2(S(KC_END), KC_DEL);
            break;
        case OS_BSPC_LINE:
            if (!down) break;
            if (host_mac()) tap_code16(G(KC_BSPC));
            else tap_os2(S(KC_HOME), KC_BSPC);
            break;
        case OS_SEL_LINE:
            if (!down) break;
            if (host_mac()) tap_os2(G(KC_LEFT), LSG(KC_RGHT));
            else tap_os2(KC_HOME, S(KC_END));
            break;
        default: return false;
    }
    return true;
}

bool process_record_aplus(uint16_t keycode, keyrecord_t *record) {
    bool down = record->event.pressed;
    ap_activity = timer_read32();
    // A click or any other key picks the highlighted app. Flick (or a tap dance that may hold Flick) does not.
    if (down && keycode != OS_APP_NEXT && keycode != OS_APP_PREV && keycode != AP_FLICK && !IS_QK_TAP_DANCE(keycode)) app_release();
    if (ap_os_exec(keycode, down)) return false;
    switch (keycode) {
        case KB_DPI_CONFIG: // ploopyco.c already cycled; show the step
            if (down && (ap.led_flags & LEDF_DPI)) blink(keyboard_config.dpi_config + 1);
            return true;
        case AP_FLICK:
            if (down) flick_set(FLICK_HOLD);
            else flick_release();
            return false;
        case AP_HAND:
            if (down) {
                uint8_t v = !ap.left_handed;
                aplus_via_set(id_ap_left_handed, &v);
                if (!(ap.led_flags & LEDF_HAND)) blink(ap.left_handed ? 1 : 2); // else the hand animation shows it
            }
            return false;
        case AP_LED:
            if (down) {
                uint8_t v = ap.led_brightness >= 4 ? 1 : ap.led_brightness + 1;
                aplus_via_set(id_ap_led_brightness, &v);
            }
            return false;
        case AP_SCROLL_MODE:
            if (down) ap_toggle_scroll_mode();
            return false;
        case MS_WHLU:
        case MS_WHLD:
        case MS_WHLL:
        case MS_WHLR:
            // QMK mousekeys sends 1 unit, which is 1/120 notch on Windows. Send one real notch per press.
            // ponytail: no repeat while held; use a knob for continuous scrolling.
            if (down) ap_wheel_notch(keycode);
            return false;
    }
    return true;
}

/* ---------- Knobs ---------- */

#define WHEEL_POLL_MS       4    // ~250 Hz (TMAG5273 32x avg conversion is ~2.4 ms)
#define WHEEL_REST_DEADBAND 16   // ~1.0° from rest before scrolling starts (kills ±2-3 Hall jitter)
#define WHEEL_REV_DEADBAND  6    // ~0.375° bounce filter on immediate direction reversal
#define WHEEL_IDLE_RESET_MS 200  // clear partial accumulators & re-anchor rest after 200 ms quiet
#define WHEEL_MAX_DELTA     1440 // 90° in 4 ms is physically impossible -> I2C glitch guard

typedef struct {
    uint8_t  addr;
    uint16_t position, rest_pos;
    bool     resting;
    uint32_t idle;
    uint32_t last_tick_t;
    int32_t  tick_acc;   // discrete notch / key tick accumulator
    int32_t  smooth_acc; // hi-res smooth accumulator
    int16_t  rev_acc;    // micro-bounce accumulator on direction reversal
    uint16_t last_kc;
    uint8_t  last_host;
    int8_t   last_dir;
} wheel_t;
static wheel_t wheels[2] = {{.addr = TMAG5273_D0_I2C_ADDRESS, .resting = true, .last_host = AP_HC_UNUSED},
                            {.addr = TMAG5273_D1_I2C_ADDRESS, .resting = true, .last_host = AP_HC_UNUSED}};
static uint32_t last_read = 0;

static void ap_toggle_scroll_mode(void) {
    uint8_t v = ap.hires == 2 ? 0 : 2;
    aplus_via_set(id_ap_hires, &v);
    for (uint8_t i = 0; i < 2; i++) wheels[i].tick_acc = wheels[i].smooth_acc = wheels[i].rev_acc = 0;
    blink(v == 2 ? 1 : 2);
}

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
    wheel_t *wh  = &wheels[w];
    uint16_t raw = tmag5273_get_angle(wh->addr);
    if (raw >= TMAG5273_MAX_SENSOR_VALUE) return; // failed I2C read leaves junk
    int16_t delta = calculate_wheel_delta(raw, wh->position);
    wh->position  = raw;
    if (abs(delta) > WHEEL_MAX_DELTA) {
        wh->rest_pos = raw;
        wh->resting  = true;
        wh->tick_acc = wh->smooth_acc = wh->rev_acc = 0;
        wh->last_dir = 0;
        return;
    }
    bool inv = (w == 0 && ap.invert_l) || (w == 1 && ap.invert_r);
    if (inv) delta = -delta;

    // Idle tracking: while resting, stay locked against ±2-3 Hall jitter; while active, track 6-count motion
    // so very slow deliberate turns keep scrolling, and re-anchor once after 200 ms quiet.
    if (wh->resting) {
        if (abs(delta) > 2 || (wh->idle >= WHEEL_IDLE_RESET_MS * 2 && abs(calculate_wheel_delta(raw, wh->rest_pos)) >= 4))
            wh->idle = 0;
        else if (wh->idle < WHEEL_IDLE_RESET_MS) wh->idle += elapsed;
    } else {
        if (abs(delta) > 2 || abs(calculate_wheel_delta(raw, wh->rest_pos)) >= 6) {
            wh->idle     = 0;
            wh->rest_pos = raw;
        } else if (wh->idle < WHEEL_IDLE_RESET_MS) {
            wh->idle += elapsed;
        }
    }
    if (wh->idle >= WHEEL_IDLE_RESET_MS && wh->idle < WHEEL_IDLE_RESET_MS * 2) {
        wh->rest_pos = raw;
        wh->resting  = true;
        wh->tick_acc = wh->smooth_acc = wh->rev_acc = 0;
        wh->last_dir = 0;
        wh->idle     = WHEEL_IDLE_RESET_MS * 2;
    }
    // As stock: no scrolling while this knob's own button is pressed.
    if (matrix_is_on(0, 6 + w)) {
        wh->tick_acc = wh->smooth_acc = wh->rev_acc = 0;
        wh->rest_pos = raw;
        wh->resting  = true;
        wh->last_dir = 0;
        return;
    }
    if (delta == 0) return;

    if (wh->resting) {
        int16_t rest_off = calculate_wheel_delta(raw, wh->rest_pos);
        if (inv) rest_off = -rest_off;
        if (abs(rest_off) < WHEEL_REST_DEADBAND) return;
        wh->resting  = false;
        wh->rest_pos = raw;
        wh->idle     = 0;
    }

    int8_t dir = delta > 0 ? 1 : -1;
    if (wh->last_dir != 0 && dir != wh->last_dir) {
        wh->rev_acc += delta;
        if (abs(wh->rev_acc) < WHEEL_REV_DEADBAND) return;
        delta       = wh->rev_acc;
        wh->rev_acc = 0;
    } else {
        wh->rev_acc = 0;
    }

    // Positive delta = "down" key (col 1 / 3), negative = "up" key (col 0 / 2).
    uint8_t  col     = w * 2 + (delta > 0);
    uint8_t  hc_kcol = (is_swap_hands_on() && ap_combo_mirror()) ? (col ^ 2) : col;
    uint8_t  hc_host = AP_HC_UNUSED;
    uint16_t hc_kc   = ap_hc_knob_lookup(hc_kcol, &hc_host);
    bool     from_hc = hc_kc != KC_NO;
    uint16_t kc      = from_hc ? hc_kc : virtual_keycode(2, col);
    if (kc == KC_NO) return;
    // Reset accumulators when effective binding, host, or direction changes.
    if (kc != wh->last_kc || hc_host != wh->last_host || dir != wh->last_dir) {
        wh->tick_acc = wh->smooth_acc = 0;
        wh->last_kc   = kc;
        wh->last_host = hc_host;
        wh->last_dir  = dir;
    }

    if (is_wheel_kc(kc)) {
        bool smooth = ap.hires == 1 || (ap.hires == 0 && host_hires());
        if (smooth) {
            bool vertical = kc == MS_WHLU || kc == MS_WHLD;
            wh->smooth_acc += abs(delta);
            uint8_t div = vertical ? ap.div_v : ap.div_h;
            int16_t amt = sat16(wh->smooth_acc / div);
            if (amt) {
                add_scroll(r, kc, amt);
                if (from_hc) ap_hc_knob_commit(hc_host, false);
                wh->smooth_acc %= div;
            }
        } else {
            wh->tick_acc += delta;
            int32_t step = ap.lowres_tick;
            if (abs(wh->tick_acc) >= step) {
                uint8_t pace = host_hires() ? 0 : ap.mac_scroll_pace;
                if (!pace || timer_elapsed32(wh->last_tick_t) >= pace) {
                    add_scroll(r, kc, notch());
                    wh->last_tick_t = timer_read32();
                    if (from_hc) ap_hc_knob_commit(hc_host, false);
                    wh->tick_acc += wh->tick_acc > 0 ? -step : step;
                    int32_t cap = pace ? (step / 2) : (step * 2);
                    if (wh->tick_acc > cap) wh->tick_acc = cap;
                    else if (wh->tick_acc < -cap) wh->tick_acc = -cap;
                } else {
                    if (wh->tick_acc > step) wh->tick_acc = step;
                    else if (wh->tick_acc < -step) wh->tick_acc = -step;
                }
            }
        }
        return;
    }
    wh->tick_acc += delta;
    for (uint8_t n = 0; abs(wh->tick_acc) >= ap.key_tick; n++) {
        if (n == 4) { wh->tick_acc = 0; break; } // a jump this big is a glitch, not a turn
        if (from_hc) {
            ap_hc_knob_commit(hc_host, true);
            ap_hc_knob_fire(kc);
        } else {
            tap_virtual(2, col);
        }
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
    if (app_mod && !app_down && timer_elapsed32(app_t) >= ploopyvia_config.task_switch_delay) app_release();
    // Toggled layers clear after idle time, same rules as drag scroll below. Held MO() layers keep a button down.
    if (ap.layer_timeout && layer_state && !matrix_get_row(0) && timer_elapsed32(ap_activity) >= ap.layer_timeout * 1000UL) {
        layer_clear();
        blink(1);
    }
    // Toggled drag scroll ends after ds_timeout idle seconds. Only row 0 is real buttons: while any is held
    // (the P_DRGTD hold or a combo) it stays. Lock, layer and permanent modes are separate flags.
    if (ap.ds_timeout && ds_state.enabled_bypress && !matrix_get_row(0) && timer_elapsed32(ap_activity) >= ap.ds_timeout * 1000UL) {
        better_dragscroll_set_toggled(false);
        blink(1);
    }
    if (layer_changed) {
        layer_changed = false;
        led_update_better_dragscroll(host_keyboard_led_state());
    }
    uint32_t elapsed = timer_elapsed32(last_read);
    if (elapsed >= WHEEL_POLL_MS) {
        last_read = timer_read32();
        wheel_task(0, &r, elapsed);
        wheel_task(1, &r, elapsed);
    }
    // Sync button bits in case a Smart unblock or Live early-release updated QMK's live report mid-task.
    r.buttons = pointing_device_get_report().buttons;
    return r;
}

/* ---------- Housekeeping: action LEDs, USB remote wakeup, sensor health (every main-loop pass) ---------- */

#define COMBO_FLASH_MS 220
#define ALERT_BLINK_MS 150 // sensor recovery alert: 3 blinks
#define WAKE_RETRY_MS 500
#define HEALTH_IDLE_MS 5000 // check the sensor after this long without motion, then at most this often

static uint32_t combo_flash_t;
static bool     combo_flash_on;
static uint32_t alert_t;
static bool     alert_on;

void ap_led_combo_flash(void) {
    if (!aplus_ready || !(ap.led_flags & LEDF_COMBO)) return;
    combo_flash_t  = timer_read32();
    combo_flash_on = true;
    rgblight_set_layer_state(LED_COMBO, true);
}

static void rgb_layer_set(uint8_t layer, bool on) {
    if (rgblight_get_layer_state(layer) != on) rgblight_set_layer_state(layer, on);
}

// Old-hand colour 180 ms, then the new colour sweeps LED by LED toward the new hand (140 ms) and holds (280 ms).
static void hand_anim_task(void) {
    if (!hand_anim_on) return;
    uint32_t e     = timer_elapsed32(hand_t);
    uint8_t  phase = e < 180 ? 0 : e < 320 ? 1 : e < 600 ? 2 : 3;
    if (phase == hand_phase) return;
    hand_phase = phase;
    if (phase == 3) {
        hand_anim_on = false;
        rgblight_set_layer_state(LED_HAND, false);
        return;
    }
    uint8_t c_old = hand_to_left ? COL_RIGHT : COL_LEFT, c_new = hand_to_left ? COL_LEFT : COL_RIGHT;
    // ponytail: assumes LED 0 is the left one; swap `first` if the sweep runs the wrong way on the device.
    uint8_t first = hand_to_left ? 1 : 0;
    uint8_t c_first = phase >= 1 ? c_new : c_old, c_second = phase >= 2 ? c_new : c_old;
    led_hand_seg[first].hue      = dyn.colour[c_first][0];
    led_hand_seg[first].sat      = dyn.colour[c_first][1];
    led_hand_seg[first ^ 1].hue  = dyn.colour[c_second][0];
    led_hand_seg[first ^ 1].sat  = dyn.colour[c_second][1];
    rgblight_set_layer_state(LED_HAND, true); // also redraws with the new segment colours
}

// NO_USB_STARTUP_CHECK skips QMK's suspend loop (and its remote wakeup), so wake the host here.
static void usb_wake_task(void) {
    static uint32_t wake_t;
    bool            want = ap_moved || matrix_get_row(0);
    ap_moved             = false;
    if (USB_DRIVER.state != USB_SUSPENDED || !want || timer_elapsed32(wake_t) < WAKE_RETRY_MS) return;
    wake_t = timer_read32();
    if (USB_DRIVER.status & USB_GETSTATUS_REMOTE_WAKEUP_ENABLED) usbWakeupHost(&USB_DRIVER);
}

// A PMW3360 that browned out or lost its SROM answers with a bad signature; re-init it and restore settings.
// Runs here, not in the pointing task: QMK skips that task entirely once the status is not SUCCESS.
static void sensor_health_task(void) {
    static uint32_t check_t;
    if (timer_elapsed32(ap_motion_t) < HEALTH_IDLE_MS || timer_elapsed32(check_t) < HEALTH_IDLE_MS) return;
    check_t = timer_read32();
    bool ok = pointing_device_get_status() == POINTING_DEVICE_STATUS_SUCCESS &&
              (pmw33xx_check_signature(0) || pmw33xx_check_signature(0)) && // one retry: a single bad read is noise
              pmw33xx_read(0, REG_Config2) == 0x00;                         // init clears REST_En (reset default is 0x20)
    if (ok) {
        // A register read ends burst mode on the chip; re-arm it (the driver still thinks it is in burst).
        pmw33xx_write(0, REG_Motion_Burst, 0x00);
        return;
    }
    pointing_device_init(); // pmw33xx_init(0), resets the status flag, DPI from the preset
    dpi_set_dpi();          // sniper DPI if one is on
#ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
    pmw_rotation_config_to_sensor();
#endif
    alert_t  = timer_read32();
    alert_on = true;
}

void ap_housekeeping(void) {
    usb_wake_task();
    sensor_health_task();
    if (!aplus_ready) return;
    // Persistent action colours (priority is the RGB layer order)
    rgb_layer_set(LED_DRAG, (ap.led_flags & LEDF_DRAG) && (ds_state.enabled_bylock || ds_state.enabled_bypress));
    rgb_layer_set(LED_SNIPER, (ap.led_flags & LEDF_SNIPER) && (ds_state.sniper_a_enabled || ds_state.sniper_b_enabled));
    if (combo_flash_on && timer_elapsed32(combo_flash_t) >= COMBO_FLASH_MS) {
        combo_flash_on = false;
        rgblight_set_layer_state(LED_COMBO, false);
    }
    hand_anim_task();
    if (alert_on) {
        uint32_t step = timer_elapsed32(alert_t) / ALERT_BLINK_MS;
        if (step >= 6) alert_on = false;
        rgb_layer_set(LED_ALERT, alert_on && !(step & 1));
    }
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
    wheels[w].position = wheels[w].rest_pos = tmag5273_get_angle(wheels[w].addr);
    wheels[w].resting  = true;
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
    ap.led_flags &= LEDF_ALL;
    ap.taphold_flags &= 7;
    ap.tapping_term = MIN(MAX(ap.tapping_term, 50), 1000);
    ap.quick_tap_term = MIN(ap.quick_tap_term, 500);
    ap.mac_scroll_pace = MIN(ap.mac_scroll_pace, 120);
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
