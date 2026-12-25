/* Ploopy A+ v24: free-ball gestures, Click Lock, cruise scroll, chord counter, 1 flat layer, 128 Nested Hold-Chords (incl. push-and-turn knobs, 4-way ball gestures with movement-rate repeat curve, and Deferred drag),
 * 16 Tap Dances, TD(0) drag scroll, cross-platform knob scrolling, left-hand mirror, and 8 LED colours.
 * Combos of two buttons, double and triple click keys (v22).
 * Copyright 2023 Colin Lam (Ploopy Corporation), 2025 Plodah, 2026 AJ.
 * GPL-2.0-or-later.
 *
 * Matrix row 0 = the 8 real buttons. Row 1 cols 0-3 are virtual knob tick keys:
 *   row 1, cols 0-3: left knob up, left knob down, right knob up, right knob down
 * A knob key set to a wheel keycode (MS_WHLU/D/L/R) scrolls smoothly on hi-res hosts or paces
 * discrete notches on macOS; other keys tap every key_tick sensor units.
 * Left-hand mode is QMK swap-hands: buttons and knobs are mirrored left to right.
 */
#include QMK_KEYBOARD_H
#include "keymap_introspection.h"
#include "rgblight.h"
#include "../../../common/tmag5273wheel.h"
#include "raw_hid.h"
#include "usb_main.h"                       // USB_DRIVER, usbWakeupHost (ChibiOS)
#include "drivers/sensors/pmw33xx_common.h" // pmw33xx_write, REG_Motion_Burst
#ifndef USB_GETSTATUS_REMOTE_WAKEUP_ENABLED
#    define USB_GETSTATUS_REMOTE_WAKEUP_ENABLED (2U) // as chibios.c, which keeps it private
#endif
bool pmw33xx_check_signature(uint8_t sensor); // pmw33xx_common.c, not in its header

enum layers { _BASE };

// QK_KB range: Via names these from customKeycodes, in this order. Max 32.
enum keymap_keycodes {
    KB_DPI_CONFIG = QK_KB_0,
    DPI_SNIPER_A_MOMENTARY = QK_KB_7, // 1-6 retired; keep saved keycodes stable
    DPI_SNIPER_A_TOGGLE,
    AP_HAND = QK_KB_28, // 9-27 retired; swap right/left-hand mode
    AP_LED,             // LED brightness step
    OS_DESK_NEXT,       // next desktop / space, OS aware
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
    // 0x7E5F-0x7E62: AP_CLICK_LOCK, AP_CRUISE, AP_DBLCLK, AP_TPLCLK (aplus_dynamic.h)
};
_Static_assert((uint16_t)OS_SEL_LINE_R == 0x7E5D, "OS keycode table out of sync with via.js");
_Static_assert((uint16_t)AP_SCROLL_MODE == 0x7E5E, "AP_SCROLL_MODE out of sync with via.js");

enum { TD_DRAGSCROLL };

#include "common.c"

// LAYOUT order: TLL, TL, TR, TRR, BL, BR, knob-left button, knob-right button,
//               knobs L-up, L-down, R-up, R-down (row 1 cols 0-3).
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [_BASE] = LAYOUT(
        MS_BTN4, MS_BTN5, P_DRGTD, MS_BTN2, MS_BTN1, MS_BTN3, KC_MUTE, KB_DPI_CONFIG,
        MS_WHLU, MS_WHLD, MS_WHLL, MS_WHLR),
};

// Left-hand mirror ({col, row} each). Row 0: BL<->BR, TLL<->TRR, TL<->TR, knob buttons.
// Row 1: left knob <-> right knob.
const keypos_t PROGMEM hand_swap_config[MATRIX_ROWS][MATRIX_COLS] = {
    {{5, 0}, {4, 0}, {3, 0}, {2, 0}, {1, 0}, {0, 0}, {7, 0}, {6, 0}},
    {{2, 1}, {3, 1}, {0, 1}, {1, 1}, {4, 1}, {5, 1}, {6, 1}, {7, 1}},
};

// QMK requires COMBO_ENABLE for keyrecord_t.keycode (used by Hold-Chords/TD dispatch
// and action_tapping.c). Hardcoded QMK combos are disabled by combo_count() -> 0 in aplus_dynamic.c.
static const uint16_t PROGMEM _no_combo[] = {COMBO_END};
combo_t key_combos[] = {COMBO(_no_combo, KC_NO)};

/* ---------- LEDs: 8 colours for base, actions and alerts (set over Via, id 143) ---------- */

// HSV values here are placeholders; leds_refresh() copies the stored colours in.
// Later RGB layers draw over earlier ones, so the list order is the priority (last wins).
static rgblight_segment_t led_base_seg[]    = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_sniper_seg[]  = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_drag_seg[]    = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_changed_seg[] = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_OPTIONCHANGED});
static rgblight_segment_t led_combo_seg[]   = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_NAVBLUE});
static rgblight_segment_t led_hand_seg[]    = RGBLIGHT_LAYER_SEGMENTS({0, 1, HSV_NAVBLUE}, {1, 1, HSV_NAVBLUE});
static rgblight_segment_t led_alert_seg[]   = RGBLIGHT_LAYER_SEGMENTS({0, 2, HSV_RED});
const rgblight_segment_t *const PROGMEM my_rgb_layers[] = RGBLIGHT_LAYERS_LIST(
    led_base_seg, led_sniper_seg, led_drag_seg, led_changed_seg, led_combo_seg, led_hand_seg, led_alert_seg);
enum { LED_BASE, LED_SNIPER, LED_DRAG, LED_CHANGED, LED_COMBO, LED_HAND, LED_ALERT, LED_COUNT };
_Static_assert(LED_COUNT <= RGBLIGHT_MAX_LAYERS, "raise RGBLIGHT_MAX_LAYERS");
// Colour slots (dyn.colour index)
enum { COL_BASE = 0, COL_CONFIRM, COL_RIGHT, COL_LEFT, COL_DRAG, COL_SNIPER, COL_COMBO, COL_ALERT };
// ap.led_flags bits: which action lighting is on
#define LEDF_HAND   0x01 // hand-swap animation
#define LEDF_DRAG   0x02 // drag scroll colour while it is on
#define LEDF_SNIPER 0x04 // sniper colour while it is on
#define LEDF_DPI    0x08 // DPI step blink
#define LEDF_COMBO  0x10 // combo / hold-chord fired flash
#define LEDF_ALL    0x1F

static void blink(uint8_t times) {
    if (times <= 1) rgblight_blink_layer(LED_CHANGED, OPTION_CHANGE_BLINK_TIMEOUT * 2);
    else rgblight_blink_layer_repeat(LED_CHANGED, OPTION_CHANGE_BLINK_TIMEOUT, times);
}

#include "aplus_dynamic.h"
#include "aplus_motion.h"
#include "aplus_gesture.h"
#include "eeprom.h"
_Static_assert((uint16_t)AP_CLICK_LOCK == (uint16_t)AP_SCROLL_MODE + 1, "AP_CLICK_LOCK overlaps another key");
_Static_assert(APLUS_DYN_OFFSET + sizeof(ap_dyn_t) <= AP_MOTION_OFFSET, "profile overlap");

static void set_seg(rgblight_segment_t *seg, uint8_t i) {
    seg[0].hue = dyn.colour[i][0];
    seg[0].sat = dyn.colour[i][1];
}

void leds_refresh(void) {
    set_seg(led_base_seg, COL_BASE);
    set_seg(led_sniper_seg, COL_SNIPER);
    set_seg(led_drag_seg, COL_DRAG);
    set_seg(led_changed_seg, COL_CONFIRM);
    set_seg(led_combo_seg, COL_COMBO);
    set_seg(led_alert_seg, COL_ALERT);
    rgblight_set_layer_state(LED_BASE, true); // flags a redraw with the new colours
}

/* ---------- Settings (stored after plodah's block at APLUS_EE_OFFSET) ---------- */

#define APLUS_MAGIC 0xA7
typedef struct PACKED {
    uint8_t  magic;
    uint8_t  cfg_rev;         // fields newer than this revision get defaults at boot (ap_upgrade)
    bool     left_handed;
    uint8_t  led_brightness;  // 0-4 steps of 63
    uint8_t  led_flags;       // LEDF_* action lighting bits
    uint8_t  hires;           // 0 auto (Win/Linux smooth), 1 always smooth, 2 never
    uint8_t  div_v;           // smooth scroll divisor, vertical
    uint8_t  div_h;           // smooth scroll divisor, horizontal
    uint16_t lowres_tick;     // sensor units per scroll notch when not smooth (5760 = 1 turn)
    uint16_t key_tick;        // sensor units per key tap when a knob key is not a wheel key
    uint8_t  mac_scroll_pace; // min ms between discrete ticks on non-hires hosts like macOS (0 = off)
    bool     invert_l;
    bool     invert_r;
    bool     drag_lines;      // drag scroll in whole notches instead of smooth (Windows/Linux)
    uint8_t  orientation;     // 0-7: device turned clockwise by 45° steps (4 = upside down)
    uint8_t  ds_timeout;      // toggled drag scroll ends after this many idle seconds, 0 = never
    bool     combo_mirror;    // unused since v24, which always mirrors. Kept for a return to v23 or older
    uint16_t ball_thresh;     // rev 2: Hold-Chord ball gesture distance threshold (counts, 10..1000)
    uint8_t  ball_rate_min;   // rev 3: slow repeat rate (0 = fixed-distance, 1..60 repeats/s)
    uint8_t  ball_rate_max;   // rev 3: fast / max repeat rate (0 = unlimited when min=0, 1..100 repeats/s)
    uint16_t ball_speed_low;  // rev 3: slow ball movement rate (50..4000 counts/s)
    uint16_t ball_speed_high; // rev 3: fast ball movement rate (200..8000 counts/s)
    uint8_t  ball_rate_curve; // rev 3: curve exponent in tenths (5..30 = 0.5..3.0, default 10)
    // v21, no cfg_rev bump: this byte was never written, so it reads 0 (Auto). v20 treats a newer
    // cfg_rev as 0 and re-runs dyn_grow(), which would wipe Hold-Chords 32+ after a rollback.
    uint8_t  host_os;         // AP_OS_*: overrides detected_host_os()
    uint8_t  cruise_limit;    // v22: seconds XOR 60, so the unwritten 0 reads as the 60 s default. 0 s = no limit
} aplus_config_t;
#define CRUISE_LIMIT_DEFAULT 60
_Static_assert(sizeof(aplus_config_t) == 30, "append new fields; bump APLUS_CFG_REV if 0 is not their default");
_Static_assert(sizeof(via_ploopystuff_config) <= APLUS_EE_OFFSET, "plodah block overlaps A+ block");
_Static_assert(APLUS_EE_OFFSET + sizeof(aplus_config_t) <= APLUS_DYN_OFFSET, "A+ block overlaps dynamic block");

enum { AP_OS_AUTO, AP_OS_MAC, AP_OS_PC };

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
    id_ap_version = 130, // read-only
    id_ap_drag_lines,
    id_ap_orientation = 132,
    id_ap_ds_timeout,    // 133
    id_ap_mac_pace = 139,
    id_ap_led_flags = 144,
    id_ap_combo_mirror,  // 145 (151-155: hold-chords in aplus_dynamic.c)
    id_ap_hc_ball_thresh = 156,
    id_ap_hc_ball_rate_min,
    id_ap_hc_ball_rate_max,
    id_ap_hc_ball_speed_low,
    id_ap_hc_ball_speed_high,
    id_ap_hc_ball_rate_curve,
    id_ap_host_os = 166,     // 162-165: motion (aplus_motion.c)
    id_ap_cruise_limit,      // 168-170: chord counter and combos (aplus_dynamic.c)
    id_ap_gesture = 171,     // free-ball gestures
    id_ap_circle_scroll,
    id_ap_practice,
    id_ap_practice_counts,   // not a setting and not in backups
};
#define APLUS_FW_VERSION 24
#define APLUS_CFG_REV 4

static uint32_t ap_activity; // last ball motion or key event
static uint32_t ap_motion_t; // last ball motion
static uint32_t ap_scroll_t; // last scroll sent
static bool     ap_moved;    // ball moved since the last housekeeping pass (USB remote wakeup)

static void ap_save(void) {
    eeconfig_update_user_datablock(&ap, APLUS_EE_OFFSET, sizeof(ap));
}

static void ap_apply_led(void);
static void gesture_defaults(void);
static bool gesture_via(uint8_t id, uint8_t *d, bool set);
static bool gesture_task(report_mouse_t *r);

static void ap_upgrade(void) {
    if (ap.cfg_rev > APLUS_CFG_REV) ap.cfg_rev = 0;
    if (ap.cfg_rev < 2) ap.ball_thresh = 40;
    if (ap.cfg_rev < 3) {
        ap.ball_rate_min   = 0;
        ap.ball_rate_max   = 0;
        ap.ball_speed_low  = 200;
        ap.ball_speed_high = 2000;
        ap.ball_rate_curve = 10;
    }
    if (ap.cfg_rev < 4) dyn_grow();
    ap.cfg_rev = APLUS_CFG_REV;
}

void eeconfig_init_aplus(void) {
    ap = (aplus_config_t){
        .magic = APLUS_MAGIC, .cfg_rev = APLUS_CFG_REV,
        .left_handed = false, .led_brightness = 4, .led_flags = LEDF_ALL,
        .hires = 0, .div_v = 2, .div_h = 1,
        .lowres_tick = 240, .key_tick = 240, .mac_scroll_pace = 45,
        .invert_l = false, .invert_r = false,
        .drag_lines = false, .orientation = 0, .ds_timeout = 30, .combo_mirror = true,
        .ball_thresh = 40,
        .ball_rate_min = 0, .ball_rate_max = 0,
        .ball_speed_low = 200, .ball_speed_high = 2000,
        .ball_rate_curve = 10,
    };
    // Quarter units, scaled per OS in drag scroll: 32 = 8 ball counts per notch.
    ploopyvia_config.dragscroll_divisor_h = 32;
    ploopyvia_config.dragscroll_divisor_v = 32;
    ap_save();
    dyn_defaults();
    gesture_defaults();
    motion_init(true);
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

static uint32_t hand_t;     // hand-swap animation start
static uint8_t  hand_phase; // 0 old colour, 1 sweep, 2 new colour, 3 done
static bool     hand_anim_on;
static bool     hand_to_left;
static void hand_anim_start(bool to_left) {
    hand_anim_on = true;
    hand_to_left = to_left;
    hand_phase   = 0xFF; // forces the first draw
    hand_t       = timer_read32();
}

void aplus_via_set(uint8_t id, uint8_t *d) {
    if (motion_via(id, d, true) || dyn_via_set(id, d) || gesture_via(id, d, true)) return;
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
        case id_ap_ds_timeout: ap.ds_timeout = d[0]; break;
        case id_ap_led_flags: ap.led_flags = d[0] & LEDF_ALL; break;
        case id_ap_combo_mirror: ap.combo_mirror = d[0] != 0; break;
        case id_ap_mac_pace: ap.mac_scroll_pace = MIN(d[0], 120); break;
        case id_ap_hc_ball_thresh: ap.ball_thresh = MIN(MAX(u16(d), 10), 1000); break;
        case id_ap_hc_ball_rate_min: ap.ball_rate_min = MIN(d[0], 60); break;
        case id_ap_hc_ball_rate_max: ap.ball_rate_max = MIN(d[0], 100); break;
        case id_ap_hc_ball_speed_low: ap.ball_speed_low = MIN(MAX(u16(d), 50), 4000); break;
        case id_ap_hc_ball_speed_high: ap.ball_speed_high = MIN(MAX(u16(d), 200), 8000); break;
        case id_ap_hc_ball_rate_curve: ap.ball_rate_curve = MIN(MAX(d[0], 5), 30); break;
        case id_ap_host_os: ap.host_os = MIN(d[0], AP_OS_PC); break;
        case id_ap_cruise_limit: ap.cruise_limit = MIN(d[0], 240) ^ CRUISE_LIMIT_DEFAULT; break;
        default: return;
    }
    ap_save();
}

void aplus_via_get(uint8_t id, uint8_t *d) {
    if (motion_via(id, d, false) || dyn_via_get(id, d) || gesture_via(id, d, false)) return;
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
        case id_ap_ds_timeout: d[0] = ap.ds_timeout; break;
        case id_ap_led_flags: d[0] = ap.led_flags; break;
        case id_ap_combo_mirror: d[0] = 1; break; // always, whatever older firmware stored
        case id_ap_mac_pace: d[0] = ap.mac_scroll_pace; break;
        case id_ap_hc_ball_thresh: put16(d, ap.ball_thresh); break;
        case id_ap_hc_ball_rate_min: d[0] = ap.ball_rate_min; break;
        case id_ap_hc_ball_rate_max: d[0] = ap.ball_rate_max; break;
        case id_ap_hc_ball_speed_low: put16(d, ap.ball_speed_low); break;
        case id_ap_hc_ball_speed_high: put16(d, ap.ball_speed_high); break;
        case id_ap_hc_ball_rate_curve: d[0] = ap.ball_rate_curve; break;
        case id_ap_host_os: d[0] = ap.host_os; break;
        case id_ap_cruise_limit: d[0] = ap.cruise_limit ^ CRUISE_LIMIT_DEFAULT; break;
        case id_ap_version: d[0] = APLUS_FW_VERSION; break;
        case 0: d[0] = VIA_FIRMWARE_VERSION; break;
    }
}

/* ---------- Virtual keys ---------- */

static void tap_virtual(uint8_t row, uint8_t col) {
    action_exec(MAKE_KEYEVENT(row, col, true));
    action_exec(MAKE_KEYEVENT(row, col, false));
}

// The knob of the right-hand layout that this knob stands for: itself, or the other one in left-hand mode.
// Everything set per knob goes through this. The turn itself keeps its direction. Also works backwards.
static uint8_t knob_side(uint8_t w) { return is_swap_hands_on() ? w ^ 1 : w; }

static uint16_t virtual_keycode(uint8_t row, uint8_t col) {
    keypos_t pos = {.row = row, .col = col};
    if (is_swap_hands_on()) {
        pos.row = pgm_read_byte(&hand_swap_config[row][col].row);
        pos.col = pgm_read_byte(&hand_swap_config[row][col].col);
    }
    return keymap_key_to_keycode(0, pos);
}

/* ---------- Motion & Deferred Hold-Chord drag ---------- */

static bool hc_drag_was_toggled;
void ap_hc_ball_rate_cfg(ap_ball_rate_t *out) {
    out->thresh     = ap.ball_thresh;
    out->speed_low  = ap.ball_speed_low;
    out->speed_high = ap.ball_speed_high;
    out->rate_min   = ap.ball_rate_min;
    out->rate_max   = ap.ball_rate_max;
    out->curve      = ap.ball_rate_curve;
}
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

static void ap_toggle_scroll_mode(void);
static void ap_cruise_toggle(void);

// Custom keys supported inside tap dance slots (aplus_dynamic.c).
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
    if (kc == AP_CLICK_LOCK) {
        if (down) ap_click_lock();
        return true;
    }
    if (kc == AP_CRUISE) {
        if (down) ap_cruise_toggle();
        return true;
    }
    if (kc == AP_DBLCLK || kc == AP_TPLCLK) {
        if (down) ap_multi_click(kc == AP_DBLCLK ? 2 : 3);
        return true;
    }
    return ap_os_exec(kc, down);
}

// Called with the rotated ball (after ap_orient_report).
void ap_motion_task(report_mouse_t *r) {
    report_mouse_t live = pointing_device_get_report();
    if (live.x || live.y || live.h || live.v) {
        live.x = live.y = live.h = live.v = 0;
        pointing_device_set_report(live);
    }
    if (r->x || r->y) {
        ap_activity = ap_motion_t = timer_read32();
        ap_moved = true;
    }
    if (gesture_task(r)) r->x = r->y = 0; // circle to scroll holds the pointer still
    if (ap_hc_motion_task(r) || ds_state.enabled_bypress || ds_state.sniper_a_enabled) motion_reset_cursor();
    else motion_cursor(r);
}

/* ---------- Keys ---------- */

// Behind a USB-to-wireless adapter (SterlingKey) QMK sees the adapter's USB host, not the computer,
// so Host OS can override the detection.
static os_variant_t host_os(void) {
    os_variant_t os = detected_host_os();
    if (ap.host_os == AP_OS_MAC) return OS_MACOS;
    if (ap.host_os == AP_OS_PC && os != OS_LINUX) return OS_WINDOWS;
    return os;
}

// Windows and Linux use the descriptor's x120 hi-res multiplier, so one notch is 120 units there.
// Smooth scrolling = Never also means 1-unit notches, unless Host OS is set to Windows / Linux.
static bool host_hires(void) {
    if (ap.hires == 2 && ap.host_os != AP_OS_PC) return false;
    os_variant_t os = host_os();
    return os == OS_WINDOWS || os == OS_LINUX;
}
static int16_t notch(void) { return host_hires() ? POINTING_DEVICE_HIRES_SCROLL_MULTIPLIER : 1; }
int16_t ap_scroll_notch(void) { return notch(); }
static report_mouse_t wheel_pending; // wheel keys on buttons/combos/chords, sent with the next report
static void add_scroll(report_mouse_t *r, uint16_t kc, int16_t amount);
void ap_wheel_notch(uint16_t kc) { add_scroll(&wheel_pending, kc, notch()); }

static bool host_mac(void) {
    os_variant_t os = host_os();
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
                os_variant_t os    = host_os();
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
    // A click or any other key picks the highlighted app. A tap dance may hold Next/Prev app itself.
    if (down && keycode != OS_APP_NEXT && keycode != OS_APP_PREV && !IS_QK_TAP_DANCE(keycode)) app_release();
    if (ap_os_exec(keycode, down)) return false;
    switch (keycode) {
        case KB_DPI_CONFIG: // ploopyco.c already cycled; show the step
            if (down && (ap.led_flags & LEDF_DPI)) blink(keyboard_config.dpi_config + 1);
            return true;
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
        case AP_CLICK_LOCK:
            if (down) ap_click_lock();
            return false;
        case AP_CRUISE:
            if (down) ap_cruise_toggle();
            return false;
        case AP_DBLCLK:
        case AP_TPLCLK:
            if (down) ap_multi_click(keycode == AP_DBLCLK ? 2 : 3);
            return false;
        case MS_WHLU:
        case MS_WHLD:
        case MS_WHLL:
        case MS_WHLR:
            // QMK mousekeys sends 1 unit, which is 1/120 notch on Windows. Send one real notch per press.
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
#define WHEEL_MAX_DELTA       1440 // 90° in 4 ms is physically impossible -> I2C glitch guard
#define WHEEL_PRESS_SETTLE_MS 25   // ignore knob-click snap wobble on press/release
#define WHEEL_PRESS_DEADBAND  64   // ~4.0° breakout from rest while knob's own button is held

typedef struct {
    uint8_t  addr;
    uint16_t position, rest_pos;
    bool     resting;
    bool     btn_down;
    uint16_t settle_ms;
    uint32_t idle;
    uint32_t last_tick_t;
    int32_t  tick_acc;   // discrete notch / key tick accumulator
    int32_t  fraction;   // v17 wheel scaling carry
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
    for (uint8_t i = 0; i < 2; i++) wheels[i].fraction = wheels[i].tick_acc = wheels[i].smooth_acc = wheels[i].rev_acc = 0;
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

/* ---------- Cruise scroll: a knob sets a steady scroll speed, any button press stops it ----------
 * Always whole notches at an even pace, whatever the smooth scrolling setting: PACS viewers step one image per notch.
 * The stop on a press lives in ap_hc_pre_process(), so that press never clicks. */
#define CRUISE_STEP 240 // knob travel per speed step: 15°
static const uint8_t cruise_rate[] = {0, 1, 2, 3, 4, 6, 8, 12, 16, 20, 26, 32, 40, 50, 60}; // half notches per second
static bool     cruise_on;
static int8_t   cruise_level;  // index into cruise_rate, negative = up
static uint16_t cruise_pos[2]; // knob angle at the last step
static uint32_t cruise_sent_t; // when the last notch was due
static uint32_t cruise_turn_t; // last speed change, for the time limit

bool ap_cruise_stop(void) {
    bool was  = cruise_on;
    cruise_on = false;
    return was;
}

static void ap_cruise_toggle(void) {
    if (ap_cruise_stop()) return;
    cruise_on     = true;
    cruise_level  = 0;
    for (uint8_t i = 0; i < 2; i++) cruise_pos[i] = wheels[i].position;
    cruise_turn_t = timer_read32();
}

// Steps on the knob's real angle from a fixed point, not on summed movement: sensor noise on a resting knob
// must not creep the speed up or restart the time limit.
static void cruise_turn(uint8_t w, uint16_t raw, bool inv) {
    int16_t d = calculate_wheel_delta(raw, cruise_pos[w]);
    if (inv) d = -d;
    int8_t dir = d > 0 ? 1 : -1;
    if (abs(cruise_level + dir) >= (int)ARRAY_SIZE(cruise_rate)) {
        cruise_pos[w] = raw; // already at full speed: turning back responds without unwinding the extra travel
        return;
    }
    if (abs(d) < CRUISE_STEP) return;
    cruise_pos[w] = (cruise_pos[w] + TMAG5273_MAX_SENSOR_VALUE + (inv ? -dir : dir) * CRUISE_STEP) % TMAG5273_MAX_SENSOR_VALUE;
    if (!cruise_level) cruise_sent_t = timer_read32() - 2000; // leaving zero scrolls one notch right away
    cruise_level += dir;
    cruise_turn_t = timer_read32();
}

static void cruise_task(report_mouse_t *r) {
    if (!cruise_on) return;
    uint8_t limit = ap.cruise_limit ^ CRUISE_LIMIT_DEFAULT;
    if (limit && timer_elapsed32(cruise_turn_t) >= limit * 1000UL) {
        ap_cruise_stop();
        blink(1);
        return;
    }
    if (!cruise_level) return;
    uint32_t every = 2000 / cruise_rate[abs(cruise_level)];
    if (!host_hires()) every = MAX(every, ap.mac_scroll_pace);
    uint32_t e = timer_elapsed32(cruise_sent_t);
    if (e < every) return;
    cruise_sent_t = e < 2 * every ? cruise_sent_t + every : timer_read32(); // keeps the average pace, never catches up in a burst
    r->v += cruise_level > 0 ? -notch() : notch();
}

// The hand switched: a knob that was turning stands for the other one now, so both start again from rest.
void ap_hand_changed(void) {
    ap_cruise_stop();
    for (uint8_t i = 0; i < 2; i++) {
        wheel_t *w     = &wheels[i];
        w->rest_pos    = w->position;
        w->resting     = true;
        w->idle        = 0;
        w->fraction    = w->tick_acc = w->smooth_acc = w->rev_acc = 0;
        w->last_dir    = 0;
        w->last_kc     = KC_NO;
        w->last_host   = AP_HC_UNUSED;
        w->settle_ms   = WHEEL_PRESS_SETTLE_MS;
        w->last_tick_t = timer_read32() - 1000;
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
        wh->fraction = wh->tick_acc = wh->smooth_acc = wh->rev_acc = 0;
        wh->last_dir = 0;
        return;
    }
    bool inv = knob_side(w) ? ap.invert_r : ap.invert_l;
    if (inv) delta = -delta;

    if (cruise_on) { // both knobs set the speed, ahead of their keys and Hold-Chords
        wh->btn_down = matrix_is_on(0, 6 + w);
        if (wh->btn_down) cruise_pos[w] = raw;
        else cruise_turn(w, raw, inv);
        // The knob's own key starts from rest afterwards.
        wh->rest_pos = raw;
        wh->resting  = true;
        wh->last_kc  = KC_NO;
        wh->last_dir = 0;
        return;
    }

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
        wh->fraction = wh->tick_acc = wh->smooth_acc = wh->rev_acc = 0;
        wh->last_dir = 0;
        wh->idle     = WHEEL_IDLE_RESET_MS * 2;
    }
    // Allow knob turns while its own button is pressed only when a same-knob Hold-Chord is mapped.
    bool btn_now = matrix_is_on(0, 6 + w);
    if (btn_now != wh->btn_down) {
        wh->btn_down  = btn_now;
        wh->settle_ms = WHEEL_PRESS_SETTLE_MS;
        wh->tick_acc  = wh->smooth_acc = wh->rev_acc = 0;
        wh->rest_pos  = raw;
        wh->resting   = true;
        wh->last_dir  = 0;
        wh->idle      = 0;
        return;
    }
    if (wh->settle_ms) {
        wh->settle_ms = elapsed >= wh->settle_ms ? 0 : wh->settle_ms - (uint16_t)elapsed;
        wh->rest_pos  = raw;
        wh->resting   = true;
        wh->tick_acc  = wh->smooth_acc = wh->rev_acc = 0;
        wh->last_dir  = 0;
        return;
    }
    if (btn_now) {
        uint8_t kbase  = knob_side(w) * 2;
        bool    has_hc = ap_hc_knob_lookup(kbase, NULL) != KC_NO ||
                         ap_hc_knob_lookup(kbase + 1, NULL) != KC_NO;
        if (!has_hc) {
            wh->fraction = wh->tick_acc = wh->smooth_acc = wh->rev_acc = 0;
            wh->rest_pos = raw;
            wh->resting  = true;
            wh->last_dir = 0;
            return;
        }
    }
    if (delta == 0) return;

    if (wh->resting) {
        int16_t rest_off = calculate_wheel_delta(raw, wh->rest_pos);
        if (inv) rest_off = -rest_off;
        int16_t deadband = btn_now ? WHEEL_PRESS_DEADBAND : WHEEL_REST_DEADBAND;
        if (abs(rest_off) < deadband) return;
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
    uint8_t  hc_kcol = knob_side(w) * 2 + (delta > 0);
    uint8_t  hc_host = AP_HC_UNUSED;
    uint16_t hc_kc   = ap_hc_knob_lookup(hc_kcol, &hc_host);
    bool     from_hc = hc_kc != KC_NO;
    if (btn_now && !from_hc) return;
    uint16_t kc      = from_hc ? hc_kc : virtual_keycode(1, col);
    if (kc == KC_NO) return;
    // Reset accumulators when effective binding, host, or direction changes.
    if (kc != wh->last_kc || hc_host != wh->last_host || dir != wh->last_dir) {
        wh->fraction = wh->tick_acc = wh->smooth_acc = 0;
        wh->last_kc   = kc;
        wh->last_host = hc_host;
        wh->last_dir  = dir;
    }

    if (is_wheel_kc(kc)) {
        delta = motion_knob(delta, elapsed, &wh->fraction);
        if (!delta) return;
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
            tap_virtual(1, col);
        }
        wh->tick_acc += delta > 0 ? -(int32_t)ap.key_tick : ap.key_tick;
    }
}

/* ---------- Free-ball gestures (v24): no button held. The detector is aplus_gesture.c ---------- */

// In front of the combos in the EEPROM (config.h). v22 and v23 use these bytes for macros, so they may hold anything.
#define GESTURE_MAGIC 0x6B
#define GESTURE_RELEASE_MS 250 // after a button, knob, drag scroll and so on
typedef struct {
    uint8_t  magic, on;         // on: one bit per gesture
    uint8_t  scroll, practice;  // circle to scroll; practice = watch and count only
    uint16_t key[BG_COUNT];
    uint8_t  check;
    uint8_t  zero;              // the last macro byte of v22 and v23: they ignore every macro unless it is 0
} ap_gesture_t;
_Static_assert(sizeof(ap_gesture_t) == 22 && AP_GESTURE_ADDR + sizeof(ap_gesture_t) == AP_COMBO_ADDR, "gesture storage");
_Static_assert(offsetof(ap_gesture_t, zero) == sizeof(ap_gesture_t) - 1, "the zero byte must stay last");
static ap_gesture_t gest;
static uint16_t     gest_n[BG_COUNT];         // practice counts, RAM only
static uint8_t      gest_last = BG_NONE;
static uint32_t     gest_since, gest_last_t;  // counting began; last one seen
static uint32_t     gest_busy_t;              // last time something else used the ball or buttons

static uint8_t gesture_check(void) {
    uint8_t sum = 0;
    for (size_t i = 0; i < offsetof(ap_gesture_t, check); i++) sum = sum * 31 + ((uint8_t *)&gest)[i];
    return sum;
}
static void gesture_save(void) {
    gest.check = gesture_check();
    eeprom_update_block(&gest, (void *)AP_GESTURE_ADDR, sizeof(gest));
}
static void practice_reset(void) {
    memset(gest_n, 0, sizeof(gest_n));
    gest_last  = BG_NONE;
    gest_since = timer_read32();
}
static void gesture_defaults(void) { // everything off, nothing assigned
    gest = (ap_gesture_t){.magic = GESTURE_MAGIC};
    gesture_save();
}
static void gesture_load(void) {
    eeprom_read_block(&gest, (void *)AP_GESTURE_ADDR, sizeof(gest));
    // Nothing is written until a setting changes, so v22 finds its macro space as it left it.
    if (gest.magic != GESTURE_MAGIC || gest.check != gesture_check() || gest.zero) {
        gest = (ap_gesture_t){.magic = GESTURE_MAGIC};
    }
    practice_reset();
    // QMK ignores every macro unless the last byte of the space is 0. v22's space was longer, so junk behind the last
    // macro may sit there now. If the macros themselves reach that far, leave them for a return to v22.
    uint16_t last = dynamic_keymap_macro_get_buffer_size() - 1;
    uint8_t  b, macros = 0;
    dynamic_keymap_macro_get_buffer(last, 1, &b);
    for (uint16_t i = 0; b && i < last; i++) {
        uint8_t c;
        dynamic_keymap_macro_get_buffer(i, 1, &c);
        if (!c && ++macros == dynamic_keymap_macro_get_count()) {
            b = 0;
            dynamic_keymap_macro_set_buffer(last, 1, &b);
        }
    }
}

// 171: d = [gesture, field, value]: field 0 = on (1 byte), 1 = key (2 bytes). 172, 173: d = [on].
// 174: get = 8 counts, last gesture (0xFF = none), seconds since counting began and since the last one (4 bytes each);
// set = start over. Numbers are big-endian.
static bool gesture_via(uint8_t id, uint8_t *d, bool set) {
    if (id < id_ap_gesture || id > id_ap_practice_counts) return false;
    if (id == id_ap_practice_counts) {
        if (set) {
            practice_reset();
            return true;
        }
        uint32_t t[2] = {timer_elapsed32(gest_since) / 1000, gest_last == BG_NONE ? 0 : timer_elapsed32(gest_last_t) / 1000};
        for (uint8_t i = 0; i < BG_COUNT; i++) put16(d + 2 * i, gest_n[i]);
        d[16] = gest_last;
        for (uint8_t i = 0; i < 2; i++) {
            put16(d + 17 + 4 * i, t[i] >> 16);
            put16(d + 19 + 4 * i, t[i]);
        }
        return true;
    }
    uint8_t g = d[0];
    if (id == id_ap_gesture && (g >= BG_COUNT || d[1] > 1)) return true;
    if (!set) {
        if (id == id_ap_circle_scroll) d[0] = gest.scroll;
        else if (id == id_ap_practice) d[0] = gest.practice;
        else if (d[1]) put16(d + 2, gest.key[g]);
        else d[2] = gest.on >> g & 1;
        return true;
    }
    if (id == id_ap_circle_scroll) gest.scroll = d[0] != 0;
    else if (id == id_ap_practice) {
        if (d[0] && !gest.practice) practice_reset();
        gest.practice = d[0] != 0;
    } else if (d[1]) gest.key[g] = u16(d + 2);
    else if (d[2]) gest.on |= 1U << g;
    else gest.on &= ~(1U << g);
    gesture_save();
    bg_reset(timer_read32());
    return true;
}

// Whatever uses the ball or the buttons for something else.
static bool gesture_blocked(void) {
    return matrix_get_row(0) || pointing_device_get_report().buttons // held, or locked down
           || ap_hc_busy()                                           // Hold-Chord, combo, tap dance, click lock, double click
           || ds_state.enabled_bypress                               // drag scroll, held or toggled
           || ds_state.sniper_a_enabled || cruise_on
           || !wheels[0].resting || !wheels[1].resting;              // a knob is turning, or did 200 ms ago
}

// Circling to scroll: clockwise is down. Whole notches or smooth, like the knobs and drag scroll on this computer.
#define CIRCLE_NOTCH 21 // 12 notches per circle (256 / 12)
static void gesture_scroll(int16_t turn, bool start) {
    static int32_t  acc;
    static uint32_t tick_t;
    if (start) acc = 0;
    if (ap.hires != 2 && !ap.drag_lines && host_hires()) {
        acc += turn * notch();
        add_scroll(&wheel_pending, MS_WHLD, sat16(acc / CIRCLE_NOTCH));
        acc %= CIRCLE_NOTCH;
        return;
    }
    acc += turn;
    if (abs(acc) < CIRCLE_NOTCH) return;
    int8_t dir = acc > 0 ? 1 : -1;
    if (host_hires() || timer_elapsed32(tick_t) >= ap.mac_scroll_pace) {
        tick_t = timer_read32();
        add_scroll(&wheel_pending, MS_WHLD, dir * notch());
        acc -= dir * CIRCLE_NOTCH;
    }
    if (abs(acc) > CIRCLE_NOTCH) acc = dir * CIRCLE_NOTCH; // too fast for the pace: drop it, never scroll on after the stop
}

// Sees the rotated ball before cursor shaping, and never changes it. true = circle to scroll has the ball.
static bool gesture_task(report_mouse_t *r) {
    if (!gest.on && !gest.scroll && !gest.practice) return false;
    uint32_t now = timer_read32();
    if (gesture_blocked()) gest_busy_t = now;
    if (now - gest_busy_t < GESTURE_RELEASE_MS) {
        bg_reset(now);
        return false;
    }
    // Directions as the pointer moves on the screen, so Invert X / Y count.
    int16_t x = ploopyvia_config.pointer_invert_h ? sat16(-(int32_t)r->x) : r->x;
    int16_t y = ploopyvia_config.pointer_invert_v ? sat16(-(int32_t)r->y) : r->y;
    bool    was = bg_scrolling();
    uint8_t g   = bg_feed(x, y, dpi_array[keyboard_config.dpi_config], now, gest.scroll && !gest.practice);
    if (g != BG_NONE) {
        if (gest.practice) {
            if (gest_n[g] < UINT16_MAX) gest_n[g]++;
            gest_last   = g;
            gest_last_t = now;
        } else if ((gest.on >> g & 1) && gest.key[g] > KC_TRNS) {
            ap_led_hc_flash();
            ap_hc_knob_fire(gest.key[g]);
        }
    }
    if (!bg_scrolling()) return false;
    gesture_scroll(bg_take_turn(), !was);
    return true;
}

// Drag scroll output in whole notches (Windows/Linux; elsewhere one unit already is a line).
static int32_t acc_v, acc_h;
void ap_clear_drag_lines(uint8_t axes) {
    if (axes & AP_CANCEL_X) acc_h = 0;
    if (axes & AP_CANCEL_Y) acc_v = 0;
}
void ap_motion_changed(void) {
    better_dragscroll_resetacc();
    for (uint8_t i = 0; i < 2; ++i) {
        wheel_t *w = &wheels[i];
        w->fraction = w->smooth_acc = 0;
        if (is_wheel_kc(w->last_kc)) w->tick_acc = w->rev_acc = 0;
    }
}
static void drag_to_lines(report_mouse_t *r) {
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
    // Toggled drag scroll ends after ds_timeout idle seconds while no real button is held.
    if (ap.ds_timeout && ds_state.toggled && !matrix_get_row(0) && timer_elapsed32(ap_activity) >= ap.ds_timeout * 1000UL) {
        better_dragscroll_set_toggled(false);
        blink(1);
    }
    uint32_t elapsed = timer_elapsed32(last_read);
    if (elapsed >= WHEEL_POLL_MS) {
        last_read = timer_read32();
        for (uint8_t i = 0; i < 2; i++) wheel_task(knob_side(i), &r, elapsed); // the layout's left knob first, in either hand
    }
    cruise_task(&r);
    if (r.v || r.h) ap_scroll_t = timer_read32();
    // Sync button bits in case a Smart unblock or Live early-release updated QMK's live report mid-task.
    r.buttons = pointing_device_get_report().buttons;
    return r;
}

/* ---------- Housekeeping: action LEDs, USB remote wakeup, sensor health (every main-loop pass) ---------- */

#define COMBO_FLASH_MS 220
#define ALERT_BLINK_MS 150 // sensor recovery alert: 3 blinks
#define WAKE_RETRY_MS  500
#define HEALTH_IDLE_MS 5000 // check the sensor after this long without motion, then at most this often

static uint32_t combo_flash_t;
static bool     combo_flash_on;
static uint32_t alert_t;
static bool     alert_on;

void ap_led_hc_flash(void) {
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
    uint8_t c_old   = hand_to_left ? COL_RIGHT : COL_LEFT, c_new = hand_to_left ? COL_LEFT : COL_RIGHT;
    uint8_t first   = hand_to_left ? 1 : 0;
    uint8_t c_first = phase >= 1 ? c_new : c_old, c_second = phase >= 2 ? c_new : c_old;
    led_hand_seg[first].hue     = dyn.colour[c_first][0];
    led_hand_seg[first].sat     = dyn.colour[c_first][1];
    led_hand_seg[first ^ 1].hue = dyn.colour[c_second][0];
    led_hand_seg[first ^ 1].sat = dyn.colour[c_second][1];
    rgblight_set_layer_state(LED_HAND, true);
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

// Stop cruise scroll, click locks and running clicks when the computer suspends or resets USB. Releases cannot be
// sent until USB is back, so send the button and key state again then. QMK would not: it skips a report equal to the
// last one it tried to send, so a key let go during sleep (push-to-talk, Cmd) stayed down on the computer.
static void click_lock_usb_task(void) {
    static bool resend;
    if (USB_DRIVER.state != USB_ACTIVE) {
        ap_cruise_stop();
        ap_multi_click_cancel();
        ap_click_unlock(0xFF);
        resend = true;
    } else if (resend) {
        resend           = false;
        report_mouse_t r = {.buttons = pointing_device_get_report().buttons};
        host_mouse_send(&r);
#ifdef NKRO_ENABLE
        if (host_can_send_nkro() && keymap_config.nkro) host_nkro_send(nkro_report);
        else
#endif
            host_keyboard_send(keyboard_report);
    }
}

// Reboot, bootloader and Clear EEPROM: let go before USB drops, in case a wireless adapter misses the disconnect.
bool shutdown_user(bool jump_to_bootloader) {
    ap_count_save();
    bool clicking = ap_multi_click_cancel();
    if (ap_click_unlock(0xFF) || clicking) wait_ms(20);
    // Bottom left held at start-up is bootmagic: it erases every setting and opens the bootloader. Wait for its release.
    while (!jump_to_bootloader && (matrix_scan(), matrix_get_row(0) & 1)) wait_ms(1);
    return true;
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
    motion_tick();
    usb_wake_task();
    click_lock_usb_task();
    ap_count_task(!cruise_on && !matrix_get_row(0) && !pointing_device_get_report().buttons &&
                  timer_elapsed32(ap_activity) >= HEALTH_IDLE_MS && timer_elapsed32(ap_scroll_t) >= HEALTH_IDLE_MS);
    sensor_health_task();
    if (!aplus_ready) return;
    // Persistent action colours (priority is the RGB layer order)
    // Cruise scroll uses the drag scroll colour: blinking at zero, steady while it scrolls.
    rgb_layer_set(LED_DRAG, (ap.led_flags & LEDF_DRAG) &&
                                (ds_state.enabled_bypress || (cruise_on && (cruise_level || (timer_read32() & 512)))));
    rgb_layer_set(LED_SNIPER, (ap.led_flags & LEDF_SNIPER) && ds_state.sniper_a_enabled);
    if (combo_flash_on && timer_elapsed32(combo_flash_t) >= COMBO_FLASH_MS) combo_flash_on = false;
    // Stays lit while a click is locked. Cruise scroll shows instead if both are on.
    rgb_layer_set(LED_COMBO, combo_flash_on || (ap_click_locked() && !cruise_on && (ap.led_flags & LEDF_COMBO)));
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
    if (ap.cfg_rev != APLUS_CFG_REV) {
        ap_upgrade();
        ap_save();
    }
    // Guard against bad EEPROM bytes: these are divisors / loop steps.
    ap.div_v           = MAX(ap.div_v, 1);
    ap.div_h           = MAX(ap.div_h, 1);
    ap.key_tick        = MAX(ap.key_tick, 16);
    ap.lowres_tick     = MAX(ap.lowres_tick, 16);
    ap.led_brightness  = MIN(ap.led_brightness, 4);
    ap.orientation    &= 7;
    ap.led_flags      &= LEDF_ALL;
    ap.mac_scroll_pace = MIN(ap.mac_scroll_pace, 120);
    ap.ball_thresh     = MIN(MAX(ap.ball_thresh, 10), 1000);
    ap.ball_rate_min   = MIN(ap.ball_rate_min, 60);
    ap.ball_rate_max   = MIN(ap.ball_rate_max, 100);
    ap.ball_speed_low  = MIN(MAX(ap.ball_speed_low, 50), 4000);
    ap.ball_speed_high = MIN(MAX(ap.ball_speed_high, 200), 8000);
    ap.ball_rate_curve = MIN(MAX(ap.ball_rate_curve, 5), 30);
    if (ap.host_os > AP_OS_PC) ap.host_os = AP_OS_AUTO;
    if (ap.left_handed) swap_hands_on();
    dyn_init();
    gesture_load();
    motion_init(false);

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
