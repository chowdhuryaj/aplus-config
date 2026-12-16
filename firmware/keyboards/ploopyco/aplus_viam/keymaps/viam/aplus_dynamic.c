/* A+: 16 tap dances, 16 physical-button combos (global or per-layer), LED colours, and 24 Hold-Chords
 * (button + knob + deferred ball overrides) edited over Via (values 140-143, 151-154), stored in EEPROM.
 * Tap dance n is TD(n), n = 1..16 (TD(0) is plodah's drag scroll dance).
 * Physical combos and Hold-Chords match row-0 button columns. QMK swap_hands has already mirrored
 * the column; with "combo mirror" off it is mapped back so combos/chords stay on the same physical
 * buttons in left-hand mode.
 * Own compilation unit: QMK compiles keymap.c inside keymap_introspection.c, whose weak
 * tap_dance_get we override here. GPL-2.0-or-later. */
#include QMK_KEYBOARD_H
#include "keymap_introspection.h"
#include "dynamic_keymap.h"
#include "process_quantum.h"
#include "process_default_layer.h"
#ifndef NO_ACTION_TAPPING
#    include "action_tapping.h"
#endif
#include "aplus_dynamic.h"
#include <string.h>

#ifndef HSV_NAVBLUE
#    error "keyboard config.h colours missing"
#endif

ap_dyn_t dyn;
enum {
    id_ap_td             = 140,
    id_ap_combo          = 141,
    id_ap_combo_term     = 142,
    id_ap_colour         = 143,
    id_ap_hc             = 151,
    id_ap_hc_host        = 152,
    id_ap_hc_move_thresh = 153,
    id_ap_hc_unblock_ms  = 154,
};

static int16_t hc_sat16(int32_t v) {
    return v > INT16_MAX ? INT16_MAX : v < INT16_MIN ? INT16_MIN : (int16_t)v;
}

/* ---- Tap dance ---- */

static uint16_t td_active[AP_TD_COUNT]; // what finished() pressed, so reset() can release it
static uint8_t  td_taps[AP_TD_COUNT];   // same resolved tap/hold state on press and release

static bool kc_plain(uint16_t kc) {
    return IS_QK_BASIC(kc) || IS_QK_MODS(kc);
}
// Wheel keys send one real notch (keymap.c); mousekeys would send 1/120 of one on Windows and Linux.
static bool kc_wheel(uint16_t kc) {
    return kc >= MS_WHLU && kc <= MS_WHLR;
}
// A dance is already being resolved. Dispatch directly to the relevant handler:
// re-entering QMK's tap dance / tapping engine here can finish the same dance again.
static void td_event(uint16_t kc, bool down, uint8_t taps) {
    keyrecord_t r = {.event = MAKE_COMBOEVENT(down), .keycode = kc, .tap = {.count = taps}};
    if (kc <= KC_TRNS) return;
    if (ap_td_custom(kc, down, !taps)) return;
    if (kc_wheel(kc)) {
        if (down) ap_wheel_notch(kc);
    } else if (kc_plain(kc)) {
        if (down) register_code16(kc);
        else unregister_code16(kc);
    } else if (IS_QK_KB(kc)) {
        process_record_kb(kc, &r);
    } else if (kc >= QK_MACRO_0 && kc <= QK_MACRO_15) {
        if (down) dynamic_keymap_macro_send(kc - QK_MACRO_0);
    } else if (kc == QK_BOOTLOADER || kc == QK_REBOOT || kc == QK_CLEAR_EEPROM) {
        process_quantum(kc, &r);
    } else if (IS_QK_PERSISTENT_DEF_LAYER(kc)) {
        process_default_layer(kc, &r);
    } else if (IS_QK_MOD_TAP(kc) || IS_QK_LAYER_TAP(kc) || IS_QK_LAYER_MOD(kc) || IS_QK_SWAP_HANDS(kc) ||
               (kc >= QK_TO && kc <= QK_LAYER_TAP_TOGGLE_MAX)) {
        process_record_handler(&r);
    }
}

static void td_finished(tap_dance_state_t *s, void *ud) {
    uint8_t  i    = (uintptr_t)ud;
    ap_td_t *t    = &dyn.td[i];
    bool     held = s->pressed; // hold wins even if another button interrupts
    uint16_t kc   = KC_NO;
    if (s->count == 1) {
        kc = held && t->hold ? t->hold : t->tap;
    } else if (s->count == 2 && held && t->tap_hold) {
        kc = t->tap_hold;
    } else if (s->count == 2 && t->double_tap) {
        kc = t->double_tap;
    } else { // no action for this count: repeat the tap
        kc = t->tap;
        for (uint8_t n = 1; n < s->count; n++) {
            if (kc <= KC_TRNS) break;
            if (kc_plain(kc) && !kc_wheel(kc)) tap_code16(kc);
            else if (kc_wheel(kc) || ap_os_repeat_ok(kc) || IS_QK_MACRO(kc) || IS_QK_MOD_TAP(kc) || IS_QK_LAYER_TAP(kc)) {
                td_event(kc, true, 1);
                td_event(kc, false, 1);
            }
        }
    }
    td_active[i] = kc;
    td_taps[i]   = held ? 0 : 1;
    if (!held && IS_QK_LAYER_TAP_TOGGLE(kc) && s->count >= TAPPING_TOGGLE) td_taps[i] = TAPPING_TOGGLE;
    if (kc) td_event(kc, true, td_taps[i]);
}

static void td_reset(tap_dance_state_t *s, void *ud) {
    uint8_t i = (uintptr_t)ud;
    if (td_active[i]) td_event(td_active[i], false, td_taps[i]);
    td_active[i] = KC_NO;
}

static tap_dance_action_t td_actions[AP_TD_COUNT];

uint16_t tap_dance_count(void) {
    return tap_dance_count_raw() + AP_TD_COUNT; // plodah's TD(0), then TD(1..16)
}
tap_dance_action_t *tap_dance_get(uint16_t i) {
    if (i < tap_dance_count_raw()) return tap_dance_get_raw(i);
    i -= tap_dance_count_raw();
    return i < AP_TD_COUNT ? &td_actions[i] : NULL;
}

uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    if (IS_QK_TAP_DANCE(keycode)) {
        uint8_t  i   = QK_TAP_DANCE_GET_INDEX(keycode);
        uint16_t raw = tap_dance_count_raw();
        if (i >= raw && i < raw + AP_TD_COUNT) return dyn.td[i - raw].term;
    }
    return ap_tapping_term(); // keymap.c: tap-hold keys (LT/MT), set over Via
}

/* ---- Physical-button combos (global or per-layer) ---- */

static bool        cb_replaying;
static keyrecord_t cb_buf[8];
static uint8_t     cb_n;
static uint8_t     cb_mask;
static uint16_t    cb_timer;
static uint16_t    cb_active_out[AP_COMBO_COUNT];
static uint8_t     cb_active_mask[AP_COMBO_COUNT];
static uint8_t     cb_swallow_up;
static uint8_t     cb_unmirrored; // post-swap cols whose press was mapped back, so the release maps the same way

static uint8_t cur_layer_get(void) {
    return get_highest_layer(layer_state | default_layer_state);
}

// Row-0 column a combo / Hold-Chord sees. QMK swap_hands already mirrored it; un-mirror when combo mirror is off.
// hand_swap_config is an involution, so applying it again gives the physical button.
static uint8_t cb_col(keyrecord_t *r) {
    uint8_t col = r->event.key.col, bit = 1U << col;
    if (r->event.pressed) {
        if (is_swap_hands_on() && !ap_combo_mirror()) cb_unmirrored |= bit;
        else cb_unmirrored &= ~bit;
    }
    return (cb_unmirrored & bit) ? pgm_read_byte(&hand_swap_config[0][col].col) : col;
}

static bool cb_valid(uint8_t i, uint8_t cur_layer) {
    uint8_t m = dyn.combo[i].mask;
    return (m & (m - 1)) != 0 && dyn.combo[i].out != KC_NO &&
           (dyn.combo[i].layer == AP_COMBO_GLOBAL || dyn.combo[i].layer == cur_layer);
}

static int8_t cb_find_exact(uint8_t mask, uint8_t cur_layer) {
    int8_t global_hit = -1;
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++) {
        if (!cb_valid(i, cur_layer) || dyn.combo[i].mask != mask) continue;
        if (dyn.combo[i].layer == cur_layer) return (int8_t)i; // layer-specific beats global
        if (global_hit < 0) global_hit = (int8_t)i;
    }
    return global_hit;
}

static bool cb_has_superset(uint8_t mask, uint8_t cur_layer, bool strict) {
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++) {
        if (!cb_valid(i, cur_layer)) continue;
        if ((dyn.combo[i].mask & mask) == mask && (!strict || dyn.combo[i].mask != mask)) return true;
    }
    return false;
}

static void cb_send_record(keyrecord_t r) {
    cb_replaying = true;
#ifndef NO_ACTION_TAPPING
    action_tapping_process(r);
#else
    process_record(&r);
#endif
    cb_replaying = false;
}

static void cb_dispatch(uint16_t kc, bool pressed) {
    keyrecord_t r = {.event = MAKE_COMBOEVENT(pressed), .keycode = kc};
    cb_send_record(r);
}

static void cb_flush(void) {
    if (!cb_n) return;
    keyrecord_t local[8];
    uint8_t     n = cb_n;
    memcpy(local, cb_buf, n * sizeof(keyrecord_t));
    cb_n    = 0;
    cb_mask = 0;
    for (uint8_t i = 0; i < n; i++) cb_send_record(local[i]);
}

static void cb_fire(int8_t idx, bool release_now) {
    uint16_t out  = dyn.combo[idx].out;
    uint8_t  mask = dyn.combo[idx].mask;
    cb_n          = 0;
    cb_mask       = 0;
    cb_swallow_up |= mask;
    if (!release_now) {
        cb_active_out[idx]  = out;
        cb_active_mask[idx] = mask;
    }
    cb_dispatch(out, true);
    if (release_now) cb_dispatch(out, false);
    ap_led_combo_flash();
}

/* ---- Hold-Chords: per-host modes (Live / Smart / Deferred), button/knob triggers, Deferred ball overrides ---- */

#define HC_TAP_HOLD_MS 10

static uint8_t  hc_mode(uint8_t c) { return dyn.hc_host[c] & 0x03; }
static bool     hc_live_rel(uint8_t c) { return !!(dyn.hc_host[c] & 0x04); }
static uint8_t  hc_ball(uint8_t c) { return (dyn.hc_host[c] >> 3) & 0x03; }

static uint8_t     hc_held;            // physical/mirrored host buttons currently down
static uint8_t     hc_deferred;        // hosts whose initial press was buffered (Smart or Deferred)
static uint8_t     hc_used;            // hosts that triggered a chord or Deferred ball action
static uint8_t     hc_live_released;   // unblocked/Live hosts whose synthetic UP was sent early
static keyrecord_t hc_down_rec[AP_HOST_COUNT];

// Non-blocking release queue for tap-on-release hosts (guarantees >= 10 ms between press and release).
static uint8_t     hc_pend_up_mask;
static uint16_t    hc_pend_up_time[AP_HOST_COUNT];

// Button trigger chord buffering (for multi-button child triggers).
static uint16_t    hc_pend;            // bits 0..7: child button triggers pending resolution
static keyrecord_t hc_buf[8];
static uint8_t     hc_n;
static uint16_t    hc_timer;
static uint16_t    hc_out;             // active chord output held down, 0 = none
static uint8_t     hc_out_mask;        // child trigger buttons holding hc_out down
static uint8_t     hc_swallow;         // child button releases to eat

// Motion state for Smart move-unblock and Deferred ball Drag/Flick.
static int32_t     hc_ball_x, hc_ball_y;
static uint8_t     hc_ball_drag_col  = AP_HC_UNUSED;
static uint8_t     hc_ball_flick_col = AP_HC_UNUSED;

static bool hc_btn_valid(uint8_t i, uint8_t layer) {
    ap_hc_t *h = &dyn.hc[i];
    return h->hold_btn < AP_HOST_COUNT && (h->trigger_mask & AP_HC_BTN_MASK) && !(h->trigger_mask & AP_HC_KNOB_MASK) &&
           h->out > KC_TRNS && (hc_held & (1U << h->hold_btn)) && (h->layer == AP_COMBO_GLOBAL || h->layer == layer);
}

static bool hc_is_active_host(uint8_t col, uint8_t layer) {
    if (hc_mode(col) == HC_MODE_DEFERRED && hc_ball(col) != HC_BALL_NONE) return true;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->hold_btn == col && h->trigger_mask != 0 && h->out > KC_TRNS &&
            (h->layer == AP_COMBO_GLOBAL || h->layer == layer)) {
            return true;
        }
    }
    return false;
}

// exact: trigger_mask == mask (layer-specific beats global); else any slot whose trigger contains mask.
static int8_t hc_find(uint16_t mask, uint8_t layer, bool exact, bool strict) {
    int8_t hit = -1;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        if (!hc_btn_valid(i, layer)) continue;
        uint16_t t = dyn.hc[i].trigger_mask;
        if (exact ? t != mask : ((t & mask) != mask || (strict && t == mask))) continue;
        if (!exact || dyn.hc[i].layer == layer) return (int8_t)i;
        if (hit < 0) hit = (int8_t)i;
    }
    return hit;
}

static void hc_flush_pend_up(uint8_t col) {
    uint8_t bit = 1U << col;
    if (!(hc_pend_up_mask & bit)) return;
    hc_pend_up_mask &= ~bit;
    keyrecord_t r   = hc_down_rec[col];
    r.event.pressed = false;
    r.event.time    = timer_read();
    cb_send_record(r);
}

static void hc_mark_used(uint8_t host_col) {
    if (host_col >= AP_HOST_COUNT) return;
    uint8_t bit = 1U << host_col;
    hc_used |= bit;
    if (!(hc_deferred & bit) && (cb_mask & bit)) {
        if (hc_live_rel(host_col) && cb_n == 1) {
            cb_n = cb_mask = 0;
            hc_live_released |= bit;
            return;
        }
        cb_flush();
    }
    if (!(hc_deferred & bit) && hc_live_rel(host_col) && !(hc_live_released & bit)) {
        keyrecord_t rel   = hc_down_rec[host_col];
        rel.event.pressed = false;
        rel.event.time    = timer_read();
        hc_live_released |= bit;
        cb_send_record(rel);
    }
}

static void hc_unblock_host(uint8_t col) {
    uint8_t bit = 1U << col;
    if (!(hc_deferred & bit)) return;
    hc_deferred &= ~bit;
    if (hc_ball_flick_col == AP_HC_UNUSED) hc_ball_x = hc_ball_y = 0;
    cb_send_record(hc_down_rec[col]);
}

static void hc_release_out(void) {
    if (!hc_out) return;
    uint16_t out = hc_out;
    hc_out       = 0;
    hc_out_mask  = 0;
    cb_dispatch(out, false);
}

static void hc_resolve(bool keep) {
    uint8_t pend = (uint8_t)hc_pend;
    int8_t  ex   = hc_find(pend, cur_layer_get(), true, false);
    hc_pend      = 0;
    if (ex < 0) { // no exact match: replay buffered child presses normally
        keyrecord_t local[8];
        uint8_t     n = hc_n;
        memcpy(local, hc_buf, n * sizeof(keyrecord_t));
        hc_n = 0;
        for (uint8_t i = 0; i < n; i++) cb_send_record(local[i]);
        return;
    }
    hc_n = 0;
    hc_release_out();
    hc_mark_used(dyn.hc[ex].hold_btn);
    hc_swallow |= pend;
    uint16_t out = dyn.hc[ex].out;
    cb_dispatch(out, true);
    if (keep) {
        hc_out      = out;
        hc_out_mask = pend;
    } else {
        cb_dispatch(out, false);
    }
    ap_led_combo_flash();
}

// false = the event was swallowed.
static bool hc_pre_process(keyrecord_t *record, uint8_t col, uint8_t bit, uint8_t layer) {
    if (record->event.pressed) {
        hc_flush_pend_up(col);
        uint16_t want = hc_pend | bit;
        if (hc_find(want, layer, false, false) >= 0) { // Hold-Chord beats a simultaneous combo while host is down
            if (cb_n) cb_flush();
            if (!hc_pend) hc_timer = timer_read();
            if (hc_n < 8) hc_buf[hc_n++] = *record;
            hc_pend = want;
            if (hc_find(want, layer, false, true) < 0) hc_resolve(true); // nothing bigger to wait for
            return false;
        }
        if (hc_pend) { // another button breaks pending multi-trigger chord
            hc_resolve(true);
            if (hc_find(bit, layer, false, false) >= 0) {
                hc_timer  = timer_read();
                hc_buf[0] = *record;
                hc_n      = 1;
                hc_pend   = bit;
                if (hc_find(bit, layer, false, true) < 0) hc_resolve(true);
                return false;
            }
        }
        // Unblock any unused Smart host so an unrelated button press never overtakes a held Smart button.
        for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
            uint8_t b = 1U << c;
            if ((hc_deferred & b) && hc_mode(c) == HC_MODE_SMART && !(hc_used & b)) hc_unblock_host(c);
        }
        hc_held |= bit;
        hc_down_rec[col]            = *record;
        hc_down_rec[col].event.time = timer_read();
        hc_used &= ~bit;
        hc_live_released &= ~bit;
        if (hc_is_active_host(col, layer) && hc_mode(col) != HC_MODE_LIVE) {
            if (cb_n) cb_flush();
            hc_deferred |= bit;
            if (hc_ball_flick_col == AP_HC_UNUSED) hc_ball_x = hc_ball_y = 0;
            return false;
        }
        return true;
    }

    // Release
    if (hc_pend) hc_resolve(false); // released before combo_term: a tap
    hc_held &= ~bit;
    if (hc_ball_drag_col == col) {
        hc_ball_drag_col = AP_HC_UNUSED;
        ap_hc_drag_set(false);
    }
    if (hc_ball_flick_col == col) {
        hc_ball_flick_col = AP_HC_UNUSED;
        hc_ball_x = hc_ball_y = 0;
        ap_hc_flick_led(false);
    }
    if (hc_out_mask & bit) hc_release_out();
    if (hc_swallow & bit) {
        hc_swallow &= ~bit;
        return false;
    }
    if (hc_live_released & bit) {
        hc_live_released &= ~bit;
        hc_used &= ~bit;
        return false;
    }
    if (hc_deferred & bit) {
        hc_deferred &= ~bit;
        bool used = !!(hc_used & bit);
        hc_used &= ~bit;
        if (hc_ball_flick_col == AP_HC_UNUSED) hc_ball_x = hc_ball_y = 0;
        if (used) return false; // Skip parent release!
        // Unused tap-on-release: send press now and queue release 10 ms later (non-blocking).
        keyrecord_t down = hc_down_rec[col];
        down.event.time  = timer_read();
        cb_send_record(down);
        hc_pend_up_time[col] = timer_read();
        hc_pend_up_mask |= bit;
        return false;
    }
    hc_used &= ~bit;
    return true;
}

bool ap_hc_motion_task(report_mouse_t *r) {
    // 1. Continue an active Deferred ball action first.
    if (hc_ball_drag_col != AP_HC_UNUSED) return true; // let r->x / r->y flow to better_dragscroll
    if (hc_ball_flick_col != AP_HC_UNUSED) {
        if (r->x || r->y) {
            hc_ball_x = MIN(MAX(hc_ball_x + r->x, -16384), 16384);
            hc_ball_y = MIN(MAX(hc_ball_y + r->y, -16384), 16384);
            r->x = r->y = 0;
            uint32_t ft = ap_flick_threshold();
            if ((uint32_t)(hc_ball_x * hc_ball_x + hc_ball_y * hc_ball_y) >= ft * ft) {
                hc_mark_used(hc_ball_flick_col);
                ap_hc_flick_fire_vec(hc_ball_x, hc_ball_y);
                hc_ball_x = hc_ball_y = 0;
            }
        }
        return true;
    }

    if (!hc_deferred || (!r->x && !r->y)) return false;

    // 2. Find an active deferred host awaiting motion (Smart unblock takes priority over Deferred ball action).
    uint8_t smart_col = AP_HC_UNUSED, ball_col = AP_HC_UNUSED;
    for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
        uint8_t bit = 1U << c;
        if (!(hc_deferred & bit) || (hc_used & bit)) continue;
        uint8_t m = hc_mode(c);
        if (m == HC_MODE_SMART && !hc_pend && smart_col == AP_HC_UNUSED) smart_col = c;
        else if (m == HC_MODE_DEFERRED && hc_ball(c) != HC_BALL_NONE && ball_col == AP_HC_UNUSED) ball_col = c;
    }
    uint8_t target = smart_col != AP_HC_UNUSED ? smart_col : ball_col;
    if (target == AP_HC_UNUSED) return false;

    hc_ball_x = MIN(MAX(hc_ball_x + r->x, -16384), 16384);
    hc_ball_y = MIN(MAX(hc_ball_y + r->y, -16384), 16384);
    uint32_t t     = dyn.hc_move_thresh;
    uint32_t dist2 = (uint32_t)(hc_ball_x * hc_ball_x + hc_ball_y * hc_ball_y);
    if (dist2 < t * t) {
        r->x = r->y = 0; // deadzone prevents cursor creep / click jitter before threshold
        return false;
    }

    if (smart_col != AP_HC_UNUSED) {
        int16_t sx = hc_sat16(hc_ball_x), sy = hc_sat16(hc_ball_y);
        hc_unblock_host(target); // sends LMB DOWN at pre-drag pixel; host stays armed in hc_held!
        r->x = sx;
        r->y = sy;
        return false;
    }

    uint8_t ba = hc_ball(target);
    if (ba == HC_BALL_DRAG) {
        hc_ball_drag_col = target;
        hc_mark_used(target);
        ap_hc_drag_set(true);
        r->x      = hc_sat16(hc_ball_x);
        r->y      = hc_sat16(hc_ball_y);
        hc_ball_x = hc_ball_y = 0;
        return true;
    }
    if (ba == HC_BALL_FLICK) {
        hc_ball_flick_col = target;
        ap_hc_flick_led(true);
        r->x        = r->y = 0;
        uint32_t ft = ap_flick_threshold();
        if (dist2 >= ft * ft) {
            hc_mark_used(target);
            ap_hc_flick_fire_vec(hc_ball_x, hc_ball_y);
            hc_ball_x = hc_ball_y = 0;
        }
        return true;
    }
    return false;
}

uint16_t ap_hc_knob_lookup(uint8_t kcol, uint8_t *host_out) {
    if (!hc_held || kcol >= 4) return KC_NO;
    uint16_t kbit  = AP_HC_KNOB_BIT(kcol);
    uint8_t  layer = cur_layer_get();
    int8_t   hit   = -1;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->hold_btn >= AP_HOST_COUNT || !(hc_held & (1U << h->hold_btn))) continue;
        if (h->trigger_mask != kbit || h->out <= KC_TRNS) continue;
        if (h->layer == layer) {
            hit = (int8_t)i;
            break;
        }
        if (h->layer == AP_COMBO_GLOBAL && hit < 0) hit = (int8_t)i;
    }
    if (hit < 0) return KC_NO;
    if (host_out) *host_out = dyn.hc[hit].hold_btn;
    return dyn.hc[hit].out;
}

void ap_hc_knob_commit(uint8_t host_col, bool flash) {
    hc_mark_used(host_col);
    if (flash) ap_led_combo_flash();
}

void ap_hc_knob_fire(uint16_t kc) {
    if (kc <= KC_TRNS) return;
    cb_dispatch(kc, true);
    cb_dispatch(kc, false);
}

bool ap_combo_pre_process(keyrecord_t *record) {
    if (cb_replaying) return true;
    if (record->event.type != KEY_EVENT || record->event.key.row != 0 || record->event.key.col >= 8) {
        if (cb_n) cb_flush();
        return true;
    }
    uint8_t col       = cb_col(record);
    uint8_t bit       = 1U << col;
    uint8_t cur_layer = cur_layer_get();
    if (!hc_pre_process(record, col, bit, cur_layer)) return false;

    if (record->event.pressed) {
        cb_swallow_up &= ~bit;
        if (cb_n == 0) {
            if (!cb_has_superset(bit, cur_layer, false)) return true; // not in any active combo: zero latency
        } else if (!cb_has_superset(cb_mask | bit, cur_layer, false)) {
            int8_t ex = cb_find_exact(cb_mask, cur_layer);
            if (ex >= 0) cb_fire(ex, false);
            else cb_flush();
            if (!cb_has_superset(bit, cur_layer, false)) return true;
        }
        if (cb_n == 0) cb_timer = timer_read();
        if (cb_n < 8) cb_buf[cb_n++] = *record;
        cb_mask |= bit;
        int8_t ex = cb_find_exact(cb_mask, cur_layer);
        if (ex >= 0 && !cb_has_superset(cb_mask, cur_layer, true)) cb_fire(ex, false);
        return false;
    }

    // Release
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++) {
        if (cb_active_out[i] && (cb_active_mask[i] & bit)) {
            uint16_t out      = cb_active_out[i];
            cb_active_out[i]  = 0;
            cb_active_mask[i] = 0;
            cb_dispatch(out, false);
        }
    }
    if (cb_swallow_up & bit) {
        cb_swallow_up &= ~bit;
        return false;
    }
    if (cb_mask & bit) {
        int8_t ex = cb_find_exact(cb_mask, cur_layer);
        if (ex >= 0) {
            cb_fire(ex, true);
            cb_swallow_up &= ~bit;
            return false;
        }
        cb_flush();
        return true;
    }
    return true;
}

void ap_combo_task(void) {
    // 1. Flush queued non-blocking tap-on-release UP events.
    if (hc_pend_up_mask) {
        for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
            if ((hc_pend_up_mask & (1U << c)) && timer_elapsed(hc_pend_up_time[c]) >= HC_TAP_HOLD_MS) {
                hc_flush_pend_up(c);
            }
        }
    }
    // 2. Smart auto-unblock timer (optional, 0 = move only; pauses while multi-trigger chord is pending).
    if (!hc_pend && hc_deferred && dyn.hc_unblock_ms) {
        for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
            uint8_t bit = 1U << c;
            if ((hc_deferred & bit) && hc_mode(c) == HC_MODE_SMART && !(hc_used & bit) &&
                timer_elapsed(hc_down_rec[c].event.time) >= dyn.hc_unblock_ms) {
                hc_unblock_host(c);
            }
        }
    }
    // 3. Stuck-state guard when all physical row-0 buttons are up.
    if (!cb_replaying && !matrix_get_row(0)) {
        if (hc_ball_drag_col != AP_HC_UNUSED) {
            hc_ball_drag_col = AP_HC_UNUSED;
            ap_hc_drag_set(false);
        }
        if (hc_ball_flick_col != AP_HC_UNUSED) {
            hc_ball_flick_col = AP_HC_UNUSED;
            hc_ball_x = hc_ball_y = 0;
            ap_hc_flick_led(false);
        }
        if (hc_out) hc_release_out();
        hc_held          = 0;
        hc_deferred      = 0;
        hc_used          = 0;
        hc_live_released = 0;
        hc_swallow       = 0;
        hc_pend          = 0;
        hc_n             = 0;
    }
    // 4. Multi-trigger Hold-Chord resolution timeout.
    if (hc_pend && timer_elapsed(hc_timer) >= dyn.combo_term) hc_resolve(true);
    // 5. Simultaneous Combo resolution timeout.
    if (!cb_n || timer_elapsed(cb_timer) < dyn.combo_term) return;
    uint8_t cur_layer = cur_layer_get();
    int8_t  ex        = cb_find_exact(cb_mask, cur_layer);
    if (ex >= 0) cb_fire(ex, false);
    else cb_flush();
}

/* ---- Storage and Via ---- */

static void dyn_save(void) {
    eeconfig_update_user_datablock(&dyn, APLUS_DYN_OFFSET, sizeof(dyn));
}

static void dyn_sanitize(void) {
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = MIN(MAX(dyn.td[i].term, 50), 2000);
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++)
        if (dyn.combo[i].layer >= DYNAMIC_KEYMAP_LAYER_COUNT) dyn.combo[i].layer = AP_COMBO_GLOBAL;
    dyn.combo_term     = MIN(MAX(dyn.combo_term, 10), 500);
    dyn.hc_move_thresh = MIN(MAX(dyn.hc_move_thresh, 1), 60);
    if (dyn.hc_unblock_ms) dyn.hc_unblock_ms = MIN(MAX(dyn.hc_unblock_ms, 50), 2000);
    for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
        uint8_t v = dyn.hc_host[c] & 0x1F;
        if ((v & 0x03) == 3) v = (v & ~0x03) | HC_MODE_LIVE;
        if (((v >> 3) & 0x03) == 3) v &= ~(0x03 << 3);
        dyn.hc_host[c] = v;
    }
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->layer >= DYNAMIC_KEYMAP_LAYER_COUNT) h->layer = AP_COMBO_GLOBAL;
        if (h->hold_btn >= AP_HOST_COUNT) h->hold_btn = AP_HC_UNUSED;
        h->trigger_mask &= (AP_HC_BTN_MASK | AP_HC_KNOB_MASK);
        uint16_t km = h->trigger_mask & AP_HC_KNOB_MASK;
        if (km) {
            h->trigger_mask = km & (uint16_t)(0U - km); // keep lowest knob bit only; clear button bits
        } else if (h->hold_btn < AP_HOST_COUNT) {
            h->trigger_mask &= ~(1U << h->hold_btn);
        }
    }
}

void dyn_defaults(void) {
    memset(&dyn, 0, sizeof(dyn));
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = TAPPING_TERM;
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++) dyn.combo[i].layer = AP_COMBO_GLOBAL;
    dyn.combo_term     = COMBO_TERM;
    dyn.hc_move_thresh = 6;
    dyn.hc_unblock_ms  = 0;
    dyn.hc_host[0]     = HC_MODE_SMART; // BL defaults to Smart (Move-Unblock)
    for (uint8_t c = 1; c < AP_HOST_COUNT; c++) dyn.hc_host[c] = HC_MODE_DEFERRED;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) dyn.hc[i].hold_btn = dyn.hc[i].layer = AP_HC_UNUSED;
    // hue, sat. First 10 match the stock HSV_NAVBLUE ... HSV_OPTIONCHANGED colours.
    static const uint8_t stock[AP_COLOUR_COUNT][2] = {
        {180, 220}, {66, 240}, {0, 255}, {128, 255}, {128, 255}, {128, 255}, {128, 255}, {128, 255}, // layers
        {10, 250},  // flick active
        {240, 250}, // confirm blink
        {135, 240}, // right hand
        {220, 240}, // left hand
        {85, 240},  // drag scroll
        {30, 250},  // sniper
        {195, 240}, // combo / hold-chord
        {0, 255},   // sensor recovery alert
    };
    for (uint8_t i = 0; i < AP_COLOUR_COUNT; i++) {
        dyn.colour[i][0] = stock[i][0];
        dyn.colour[i][1] = stock[i][1];
    }
    dyn_save();
}

void dyn_init(void) {
    eeconfig_read_user_datablock(&dyn, APLUS_DYN_OFFSET, sizeof(dyn));
    dyn_sanitize();
    for (uint8_t i = 0; i < AP_TD_COUNT; i++)
        td_actions[i] = (tap_dance_action_t){.fn = {NULL, td_finished, td_reset, NULL}, .user_data = (void *)(uintptr_t)i};
}

// Byte offset and size of a hold-chord field, -1 if the index or field is out of range.
static int8_t hc_field(uint8_t index, uint8_t field, size_t *n) {
    static const uint8_t off[] = {offsetof(ap_hc_t, hold_btn), offsetof(ap_hc_t, trigger_mask),
                                  offsetof(ap_hc_t, layer), offsetof(ap_hc_t, out)};
    if (index >= AP_HC_COUNT || field >= 4) return -1;
    *n = (field == 1 || field == 3) ? 2 : 1;
    return off[field];
}

// d = [index, field, val...] for td (fields 0..4, 2B each), combo (field 0=mask 1B, 1=layer 1B, 2=out 2B),
// hc (0=hold_btn 1B, 1=trigger_mask 2B, 2=layer 1B, 3=out 2B);
// [col, val] for hc_host; [val] for hc_move_thresh; [val_hi, val_lo] for combo_term / hc_unblock_ms;
// [index, hue, sat] for colour. 2-byte values are big-endian.
bool dyn_via_set(uint8_t id, uint8_t *d) {
    void  *f;
    size_t n = 2;
    if (id == id_ap_colour) {
        if (d[0] >= AP_COLOUR_COUNT) return false;
        f                   = dyn.colour[d[0]];
        dyn.colour[d[0]][0] = d[1];
        dyn.colour[d[0]][1] = d[2];
        leds_refresh();
    } else if (id == id_ap_combo_term) {
        f              = &dyn.combo_term;
        dyn.combo_term = (uint16_t)d[0] << 8 | d[1];
    } else if (id == id_ap_hc_unblock_ms) {
        f                 = &dyn.hc_unblock_ms;
        dyn.hc_unblock_ms = (uint16_t)d[0] << 8 | d[1];
    } else if (id == id_ap_hc_move_thresh) {
        f                  = &dyn.hc_move_thresh;
        n                  = 1;
        dyn.hc_move_thresh = d[0];
    } else if (id == id_ap_hc_host) {
        if (d[0] >= AP_HOST_COUNT) return false;
        f                  = &dyn.hc_host[d[0]];
        n                  = 1;
        dyn.hc_host[d[0]]  = d[1];
    } else if (id == id_ap_td) {
        if (d[0] >= AP_TD_COUNT || d[1] >= 5) return false;
        uint16_t *k = &((uint16_t *)&dyn.td[d[0]])[d[1]];
        f           = k;
        *k          = (uint16_t)d[2] << 8 | d[3];
    } else if (id == id_ap_combo) {
        if (d[0] >= AP_COMBO_COUNT || d[1] >= 3) return false;
        ap_combo_t *c = &dyn.combo[d[0]];
        if (d[1] == 0) {
            c->mask = d[2];
            f       = &c->mask;
            n       = 1;
        } else if (d[1] == 1) {
            c->layer = d[2];
            f        = &c->layer;
            n        = 1;
        } else {
            c->out = (uint16_t)d[2] << 8 | d[3];
            f      = &c->out;
        }
    } else if (id == id_ap_hc) {
        int8_t off = hc_field(d[0], d[1], &n);
        if (off < 0) return false;
        uint8_t *slot = (uint8_t *)&dyn.hc[d[0]];
        f             = slot + off;
        if (n == 2) *(uint16_t *)f = (uint16_t)d[2] << 8 | d[3];
        else *(uint8_t *)f = d[2];
        // The sanitizer may also clear bits in trigger_mask: save the whole slot.
        f = slot;
        n = sizeof(ap_hc_t);
    } else {
        return false;
    }
    dyn_sanitize();
    // Write only the changed bytes: a full-block write costs many wear-levelling log entries.
    eeconfig_update_user_datablock(f, APLUS_DYN_OFFSET + ((uint8_t *)f - (uint8_t *)&dyn), n);
    return true;
}

bool dyn_via_get(uint8_t id, uint8_t *d) {
    if (id == id_ap_hc) {
        size_t n;
        int8_t off = hc_field(d[0], d[1], &n);
        if (off < 0) return false;
        uint8_t *f = (uint8_t *)&dyn.hc[d[0]] + off;
        if (n == 2) {
            uint16_t v = *(uint16_t *)f;
            d[2]       = v >> 8;
            d[3]       = v & 0xFF;
        } else {
            d[2] = *f;
        }
        return true;
    }
    if (id == id_ap_hc_host) {
        if (d[0] >= AP_HOST_COUNT) return false;
        d[1] = dyn.hc_host[d[0]];
        return true;
    }
    if (id == id_ap_hc_move_thresh) {
        d[0] = dyn.hc_move_thresh;
        return true;
    }
    if (id == id_ap_hc_unblock_ms) {
        d[0] = dyn.hc_unblock_ms >> 8;
        d[1] = dyn.hc_unblock_ms & 0xFF;
        return true;
    }
    if (id == id_ap_colour) {
        if (d[0] >= AP_COLOUR_COUNT) return false;
        d[1] = dyn.colour[d[0]][0];
        d[2] = dyn.colour[d[0]][1];
        return true;
    }
    if (id == id_ap_combo_term) {
        d[0] = dyn.combo_term >> 8;
        d[1] = dyn.combo_term & 0xFF;
        return true;
    }
    if (id == id_ap_td) {
        if (d[0] >= AP_TD_COUNT || d[1] >= 5) return false;
        uint16_t v = ((uint16_t *)&dyn.td[d[0]])[d[1]];
        d[2]       = v >> 8;
        d[3]       = v & 0xFF;
        return true;
    }
    if (id == id_ap_combo) {
        if (d[0] >= AP_COMBO_COUNT || d[1] >= 3) return false;
        ap_combo_t *c = &dyn.combo[d[0]];
        if (d[1] == 0) d[2] = c->mask;
        else if (d[1] == 1) d[2] = c->layer;
        else {
            d[2] = c->out >> 8;
            d[3] = c->out & 0xFF;
        }
        return true;
    }
    return false;
}
