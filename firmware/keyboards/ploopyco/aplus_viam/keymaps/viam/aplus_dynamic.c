/* A+ v20: 16 tap dances, 8 LED colours, and 128 nested Hold-Chords (button chords,
 * 2+/3-level nested sub-hosts, knob chords incl. push-and-turn, 4-way ball gestures with movement-rate repeat curve, Deferred ball drag)
 * edited over Via (values 140, 143, 151-155; ball threshold & repeat curve 156-161 in keymap.c), stored in EEPROM.
 * Simultaneous Combos were removed in v14; COMBO_ENABLE stays on in keymap.json solely
 * so QMK's action_tapping.c preserves keyrecord_t.keycode for TD(1..16) inside Hold-Chords.
 * Tap dance n is TD(n), n = 1..16 (TD(0) is plodah's drag scroll dance).
 * Hold-Chords match row-0 button columns. QMK swap_hands has already mirrored the column;
 * with "mirror" off it is mapped back so chords stay on the same physical buttons in left-hand mode.
 * Own compilation unit: QMK compiles keymap.c inside keymap_introspection.c, whose weak
 * tap_dance_get we override here. GPL-2.0-or-later. */
#include QMK_KEYBOARD_H
#include "keymap_introspection.h"
#include "dynamic_keymap.h"
#include "process_quantum.h"
#ifndef NO_ACTION_TAPPING
#    include "action_tapping.h"
#endif
#include "aplus_dynamic.h"
#include "aplus_motion.h"
#include <string.h>

#ifndef HSV_NAVBLUE
#    error "keyboard config.h colours missing"
#endif

ap_dyn_t dyn;
enum {
    id_ap_td             = 140,
    id_ap_colour         = 143,
    id_ap_hc             = 151,
    id_ap_hc_host        = 152,
    id_ap_hc_move_thresh = 153,
    id_ap_hc_unblock_ms  = 154,
    id_ap_hc_hold_term   = 155,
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
    } else if (IS_QK_ONE_SHOT_MOD(kc) || IS_QK_SWAP_HANDS(kc)) {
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
            else if (kc_wheel(kc) || ap_os_repeat_ok(kc) || IS_QK_MACRO(kc)) {
                td_event(kc, true, 1);
                td_event(kc, false, 1);
            }
        }
    }
    td_active[i] = kc;
    td_taps[i]   = held ? 0 : 1;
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
    return TAPPING_TERM;
}

/* ---- Nested Hold-Chords: per-host modes (Live / Smart / Deferred), sub-host stack, knob triggers, Deferred drag ---- */

// Disable QMK's hardcoded combo loop; COMBO_ENABLE stays on solely for keyrecord_t.keycode.
uint16_t combo_count(void) { return 0; }

#define HC_TAP_HOLD_MS       10
#define HC_BALL_IDLE_RESET_MS 250

static bool        hc_replaying;
static uint8_t     hc_unmirrored; // post-swap cols whose press was mapped back, so the release maps the same way

static uint8_t     hc_held;                    // primary host buttons currently down
static uint8_t     hc_armed;                   // hosts in hc_held that have crossed hc_hold_term (latched)
static uint8_t     hc_order[AP_HOST_COUNT];    // primary hosts in press order (newest at end)
static uint8_t     hc_order_n;
static uint8_t     hc_deferred;                // hosts whose press is held back awaiting chord/motion/release
static uint8_t     hc_used;                    // hosts that triggered a chord or Deferred drag
static uint8_t     hc_live_released;           // unblocked/Live hosts whose synthetic UP was sent early
static keyrecord_t hc_down_rec[AP_HOST_COUNT];

// Nested sub-host stack (owned by hc_sub_root while hc_sub_mask != 0).
static uint8_t     hc_sub_root = AP_HC_UNUSED;
static uint8_t     hc_sub_mask;
static uint8_t     hc_sub_stack[AP_HOST_COUNT];
static uint8_t     hc_sub_depth;
static uint8_t     hc_sub_used;                // sub-host buttons under which a deeper button/knob chord fired

// Non-blocking release queue for tap-on-release hosts (guarantees >= 10 ms between press and release).
static uint8_t     hc_pend_up_mask;
static uint16_t    hc_pend_up_time[AP_HOST_COUNT];

// Non-blocking 10 ms tap output queue for dual-role nested sub-host fallback chords.
static uint16_t    hc_tap_kc;
static uint16_t    hc_tap_time;

// Button trigger chord buffering (for multi-button child triggers).
static uint16_t    hc_pend;                    // bits 0..7: child button triggers pending resolution
static uint8_t     hc_pend_root = AP_HC_UNUSED;
static uint8_t     hc_pend_sub;
static keyrecord_t hc_buf[8];
static uint8_t     hc_n;
static uint16_t    hc_timer;
static uint16_t    hc_out;                     // active chord output held down, 0 = none
static uint8_t     hc_out_mask;                // child trigger buttons holding hc_out down
static uint8_t     hc_swallow;                 // button releases to eat

// Motion state for Smart move-unblock, Deferred ball Drag, and 4-way ball gestures.
static int32_t     hc_ball_x, hc_ball_y;
static int32_t     hc_ball_phi_x, hc_ball_phi_y; // Q16 signed repeat phase (65536 = 1.0 repeat)
static uint32_t    hc_ball_speed_q8;             // leaky-integrated Q8 counts (tau ~ 32 ms)
static uint32_t    hc_ball_last_fire;            // timestamp of last ball gesture fire
static bool        hc_ball_repeating;            // true after Tap #1 in Repeat mode until idle/reset
static uint8_t     hc_ball_drag_col = AP_HC_UNUSED;
static bool        hc_ball_fired;
static uint8_t     hc_ball_ctx_root = AP_HC_UNUSED;
static uint8_t     hc_ball_ctx_sub;
static uint32_t    hc_ball_t;

// Latch the actual post-swap binding at press time, independent of chord mirroring.
static uint8_t drag_hosts;
static uint8_t drag_td[AP_HOST_COUNT];

static void remember_drag_host(uint8_t col, uint16_t kc) {
    uint8_t dance = 0;
    if (kc >= TD(1) && kc <= TD(AP_TD_COUNT)) {
        dance = QK_TAP_DANCE_GET_INDEX(kc);
        ap_td_t *t = &dyn.td[dance - 1];
        kc = t->hold ? t->hold : t->tap;
    }
    if (kc >= MS_BTN2 && kc <= MS_BTN5) {
        drag_hosts |= 1U << col;
        drag_td[col] = dance;
    }
}

static uint8_t hc_mode(uint8_t c) { return dyn.hc_host[c] & 0x03; }
static bool    hc_live_rel(uint8_t c) { return !(drag_hosts & (1U << c)) && !!(dyn.hc_host[c] & 0x04); }
static uint8_t hc_ball(uint8_t c) { return (dyn.hc_host[c] >> 3) & 0x03; }
static bool    hc_ball_oneshot(uint8_t c) { return !!(dyn.hc_host[c] & 0x20); }

static void hc_ball_ctx_reset(void) {
    hc_ball_ctx_root  = AP_HC_UNUSED;
    hc_ball_ctx_sub   = 0;
    hc_ball_fired     = false;
    hc_ball_repeating = false;
    hc_ball_x = hc_ball_y = 0;
    hc_ball_phi_x = hc_ball_phi_y = 0;
    hc_ball_speed_q8  = 0;
    hc_ball_last_fire = 0;
}

static uint32_t hc_isqrt(uint32_t x) {
    uint32_t res = 0;
    uint32_t bit = 1UL << 30;
    while (bit > x) bit >>= 2;
    while (bit != 0) {
        if (x >= res + bit) {
            x -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

// Q16 interpolation across half-integer powers [u^0.5, u^1, u^1.5, u^2, u^2.5, u^3].
static uint32_t hc_curve_q16(uint32_t u_q16, uint8_t curve_tenths) {
    if (u_q16 == 0) return 0;
    if (u_q16 >= 65536U) return 65536U;
    uint32_t p[6];
    p[0] = hc_isqrt(u_q16 << 16);
    p[1] = u_q16;
    p[2] = (u_q16 * p[0] + 32768U) >> 16;
    p[3] = (u_q16 * u_q16 + 32768U) >> 16;
    p[4] = (p[3] * p[0] + 32768U) >> 16;
    p[5] = (p[3] * u_q16 + 32768U) >> 16;
    uint8_t c    = MIN(MAX(curve_tenths, 5), 30);
    uint8_t idx  = (uint8_t)((c - 5) / 5);
    uint8_t frac = (uint8_t)((c - 5) % 5);
    return frac ? (p[idx] * (5U - frac) + p[idx + 1] * frac + 2U) / 5U : p[idx];
}

// Q16 repeats-per-count gain = R(v) / v * 65536. Caller ensures cfg->rate_min > 0.
static uint32_t hc_ball_gain_q16(uint32_t v, const ap_ball_rate_t *cfg) {
    uint32_t r_min = cfg->rate_min;
    uint32_t r_max = cfg->rate_max < r_min ? r_min : cfg->rate_max;
    uint32_t v_lo  = cfg->speed_low;
    uint32_t v_hi  = cfg->speed_high <= v_lo ? v_lo + 1U : cfg->speed_high;
    if (v <= v_lo) return ((r_min << 16) + (v_lo >> 1)) / v_lo;
    uint32_t rate_q8;
    if (v >= v_hi || r_max == r_min) {
        rate_q8 = r_max << 8;
    } else {
        uint32_t u_q16 = ((v - v_lo) << 16) / (v_hi - v_lo);
        uint32_t f_q16 = hc_curve_q16(u_q16, cfg->curve);
        rate_q8        = (r_min << 8) + (((r_max - r_min) * f_q16 + 128U) >> 8);
    }
    uint32_t gain = ((rate_q8 << 8) + (v >> 1)) / v;
    return gain ? gain : 1U;
}

// Row-0 column a Hold-Chord sees. QMK swap_hands already mirrored it; un-mirror when mirror is off.
// hand_swap_config is an involution, so applying it again gives the physical button.
static uint8_t hc_col(keyrecord_t *r) {
    uint8_t col = r->event.key.col, bit = 1U << col;
    if (r->event.pressed) {
        if (is_swap_hands_on() && !ap_hc_mirror()) hc_unmirrored |= bit;
        else hc_unmirrored &= ~bit;
    }
    return (hc_unmirrored & bit) ? pgm_read_byte(&hand_swap_config[0][col].col) : col;
}

static void hc_send_record(keyrecord_t r) {
    hc_replaying = true;
#ifndef NO_ACTION_TAPPING
    action_tapping_process(r);
#else
    process_record(&r);
#endif
    hc_replaying = false;
}

static void hc_dispatch(uint16_t kc, bool pressed) {
    keyrecord_t r = {.event = MAKE_COMBOEVENT(pressed), .keycode = kc};
    hc_send_record(r);
}

static void hc_order_remove(uint8_t col) {
    uint8_t w = 0;
    for (uint8_t i = 0; i < hc_order_n; i++) {
        if (hc_order[i] != col) hc_order[w++] = hc_order[i];
    }
    hc_order_n = w;
}

static void hc_order_push(uint8_t col) {
    hc_order_remove(col);
    if (hc_order_n < AP_HOST_COUNT) hc_order[hc_order_n++] = col;
}

static void hc_refresh_armed(void) {
    uint8_t pending = hc_held & ~hc_armed;
    if (!pending) return;
    for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
        uint8_t b = 1U << c;
        if ((pending & b) && timer_elapsed(hc_down_rec[c].event.time) >= dyn.hc_hold_term) {
            hc_armed |= b;
        }
    }
}

static bool hc_slot_btn_valid(uint8_t i, uint8_t root, uint8_t sub) {
    ap_hc_t *h = &dyn.hc[i];
    return root < AP_HOST_COUNT && h->hold_btn == root && h->sub_mask == sub &&
           (h->trigger_mask & AP_HC_BTN_MASK) && !(h->trigger_mask & (AP_HC_KNOB_MASK | AP_HC_BALL_MASK)) &&
           h->out > KC_TRNS;
}

static bool hc_has_ball(uint8_t root, uint8_t sub) {
    if (root >= AP_HOST_COUNT) return false;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->hold_btn == root && h->sub_mask == sub &&
            (h->trigger_mask & AP_HC_BALL_MASK) && h->out > KC_TRNS) {
            return true;
        }
    }
    return false;
}

static uint16_t hc_find_ball(uint8_t root, uint8_t sub, uint8_t dir) {
    if (root >= AP_HOST_COUNT || dir >= 4) return KC_NO;
    uint16_t bbit = AP_HC_BALL_BIT(dir);
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->hold_btn == root && h->sub_mask == sub &&
            h->trigger_mask == bbit && h->out > KC_TRNS) {
            return h->out;
        }
    }
    return KC_NO;
}

static bool hc_active_ball_ctx(uint8_t *root_out, uint8_t *sub_out) {
    if (!hc_held) return false;
    if (hc_sub_mask != 0 && hc_sub_root < AP_HOST_COUNT) {
        if (!hc_has_ball(hc_sub_root, hc_sub_mask)) return false;
        *root_out = hc_sub_root;
        *sub_out  = hc_sub_mask;
        return true;
    }
    for (int8_t k = (int8_t)hc_order_n - 1; k >= 0; k--) {
        uint8_t c = hc_order[k];
        uint8_t b = 1U << c;
        if (!(hc_held & b)) continue;
        if (hc_mode(c) != HC_MODE_DEFERRED && !(hc_armed & b)) continue;
        if (hc_has_ball(c, 0)) {
            *root_out = c;
            *sub_out  = 0;
            return true;
        }
    }
    return false;
}

static bool hc_has_nested_with(uint8_t root, uint8_t sub_want) {
    if (root >= AP_HOST_COUNT || !sub_want) return false;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->hold_btn == root && h->trigger_mask != 0 && h->out > KC_TRNS &&
            (h->sub_mask & sub_want) == sub_want) {
            return true;
        }
    }
    return false;
}

static bool hc_is_active_host(uint8_t col) {
    if (hc_mode(col) == HC_MODE_DEFERRED && hc_ball(col) == HC_BALL_DRAG) return true;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->hold_btn == col && h->trigger_mask != 0 && h->out > KC_TRNS) return true;
    }
    return false;
}

// exact: trigger_mask == mask; else any slot whose trigger contains mask.
static int8_t hc_find_btn(uint8_t root, uint8_t sub, uint16_t mask, bool exact, bool strict) {
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        if (!hc_slot_btn_valid(i, root, sub)) continue;
        uint16_t t = dyn.hc[i].trigger_mask;
        if (exact ? t != mask : ((t & mask) != mask || (strict && t == mask))) continue;
        return (int8_t)i;
    }
    return -1;
}

static void hc_flush_pend_up(uint8_t col) {
    uint8_t bit = 1U << col;
    if (!(hc_pend_up_mask & bit)) return;
    hc_pend_up_mask &= ~bit;
    keyrecord_t r   = hc_down_rec[col];
    r.event.pressed = false;
    r.event.time    = timer_read();
    hc_send_record(r);
}

static void hc_flush_tap_out(void) {
    if (!hc_tap_kc) return;
    uint16_t kc = hc_tap_kc;
    hc_tap_kc   = 0;
    hc_dispatch(kc, false);
}

static void hc_start_tap_out(uint16_t kc) {
    hc_flush_tap_out();
    if (kc <= KC_TRNS) return;
    hc_dispatch(kc, true);
    hc_tap_kc   = kc;
    hc_tap_time = timer_read();
}

static void hc_mark_used(uint8_t host_col) {
    if (host_col >= AP_HOST_COUNT) return;
    uint8_t bit = 1U << host_col;
    hc_used |= bit;
    if (!(hc_deferred & bit) && hc_live_rel(host_col) && !(hc_live_released & bit)) {
        keyrecord_t rel   = hc_down_rec[host_col];
        rel.event.pressed = false;
        rel.event.time    = timer_read();
        hc_live_released |= bit;
        hc_send_record(rel);
    }
}

static void hc_unblock_host(uint8_t col) {
    uint8_t bit = 1U << col;
    if (!(hc_deferred & bit)) return;
    hc_deferred &= ~bit;
    hc_ball_x = hc_ball_y = 0;
    hc_send_record(hc_down_rec[col]);
}

static void hc_release_out(void) {
    if (!hc_out) return;
    uint16_t out = hc_out;
    hc_out       = 0;
    hc_out_mask  = 0;
    hc_dispatch(out, false);
}

static void hc_resolve(bool keep) {
    uint8_t root = hc_pend_root;
    uint8_t sub  = hc_pend_sub;
    uint8_t pend = (uint8_t)hc_pend;
    int8_t  ex   = hc_find_btn(root, sub, pend, true, false);
    hc_pend      = 0;
    hc_pend_root = AP_HC_UNUSED;
    if (ex < 0) { // no exact match: replay buffered child presses normally
        keyrecord_t local[8];
        uint8_t     n = hc_n;
        memcpy(local, hc_buf, n * sizeof(keyrecord_t));
        hc_n = 0;
        for (uint8_t i = 0; i < n; i++) hc_send_record(local[i]);
        return;
    }
    hc_n = 0;
    hc_release_out();
    hc_mark_used(root);
    hc_ball_x = hc_ball_y = 0;
    if (sub) hc_sub_used |= sub;
    hc_swallow |= pend;
    uint16_t out = dyn.hc[ex].out;
    hc_dispatch(out, true);
    if (keep) {
        hc_out      = out;
        hc_out_mask = pend;
    } else {
        hc_dispatch(out, false);
    }
    ap_led_hc_flash();
}

static void hc_queue_btn_trigger(keyrecord_t *record, uint8_t root, uint8_t sub, uint8_t bit) {
    hc_pend_root = root;
    hc_pend_sub  = sub;
    hc_timer     = record->event.time;
    hc_buf[0]    = *record;
    hc_n         = 1;
    hc_pend      = bit;
    if (hc_find_btn(root, sub, bit, false, true) < 0) hc_resolve(true); // nothing bigger to wait for
}

bool ap_hc_motion_task(report_mouse_t *r) {
    hc_refresh_armed();

    if (drag_hosts) {
        // Only direct RMB is both a drag host and deferred. A chord that
        // wins before movement consumes the click for the rest of this hold.
        if (r->x || r->y) {
            for (uint8_t c = 0; c < AP_HOST_COUNT; ++c) {
                uint8_t bit = 1U << c;
                if (!(drag_hosts & bit)) continue;
                if ((hc_deferred & bit) && !(hc_used & bit) && hc_pend_root != c && hc_sub_root != c) {
                    hc_unblock_host(c); // send DOWN before forwarding the first pixel
                }
                // A pending first dance press can still become a stationary double tap.
                if (!drag_td[c]) continue;
                tap_dance_state_t *state = tap_dance_get_state(drag_td[c]);
                if (state && state->pressed && !state->finished && state->count == 1) {
                    keyrecord_t motion = {.event = MAKE_COMBOEVENT(true)};
                    preprocess_tap_dance(KC_NO, &motion);
                }
            }
        }
        return false;
    }

    // 1. 4-way Hold-Chord ball gestures (top-level or nested sub-host) take priority over Drag and Smart unblock.
    uint8_t g_root = AP_HC_UNUSED, g_sub = 0;
    if (hc_active_ball_ctx(&g_root, &g_sub)) {
        if (hc_ball_drag_col != AP_HC_UNUSED) {
            hc_ball_drag_col = AP_HC_UNUSED;
            ap_hc_drag_set(false);
        }
        if (g_root != hc_ball_ctx_root || g_sub != hc_ball_ctx_sub) {
            hc_ball_ctx_reset();
            hc_ball_ctx_root = g_root;
            hc_ball_ctx_sub  = g_sub;
            hc_ball_t        = timer_read32();
        }
        int16_t dx = r->x, dy = r->y;
        r->x = r->y = 0;
        if (hc_pend || hc_ball_fired || (!dx && !dy)) return true;
        uint32_t now = timer_read32();
        uint32_t dt  = timer_elapsed32(hc_ball_t);
        if (dt >= HC_BALL_IDLE_RESET_MS) {
            hc_ball_x = hc_ball_y = 0;
            hc_ball_phi_x = hc_ball_phi_y = 0;
            hc_ball_speed_q8  = 0;
            hc_ball_repeating = false;
        }
        hc_ball_t = now;

        // Leaky-integrator speed estimate (tau ~ 32 ms, Q8 counts; updated from Tap #1's first count).
        if (hc_ball_speed_q8) {
            if (dt >= 160U) {
                hc_ball_speed_q8 = 0;
            } else {
                for (uint32_t i = 0; i < dt; i++) hc_ball_speed_q8 -= (hc_ball_speed_q8 + 16U) >> 5;
            }
        }
        int32_t  cdx    = MIN(MAX((int32_t)dx, -1024), 1024);
        int32_t  cdy    = MIN(MAX((int32_t)dy, -1024), 1024);
        uint32_t ds_q8  = hc_isqrt((uint32_t)(cdx * cdx + cdy * cdy) << 10) << 3;
        hc_ball_speed_q8 = MIN(hc_ball_speed_q8 + ds_q8, 256000UL);
        uint32_t speed_cps = (hc_ball_speed_q8 * 125U + 512U) >> 10;

        ap_ball_rate_t cfg;
        ap_hc_ball_rate_cfg(&cfg);
        uint32_t min_ms = 0;
        if (cfg.rate_min > 0) {
            uint8_t r_cap = cfg.rate_max < cfg.rate_min ? cfg.rate_min : cfg.rate_max;
            min_ms        = 1000U / r_cap;
        } else if (cfg.rate_max > 0) {
            min_ms = 1000U / cfg.rate_max;
        }

        if (hc_ball_repeating && cfg.rate_min > 0) {
            // Speed-curve phase accumulation (after Tap #1).
            uint32_t gain = hc_ball_gain_q16(speed_cps, &cfg);
            hc_ball_phi_x = MIN(MAX(hc_ball_phi_x + (int32_t)((int64_t)cdx * (int64_t)gain), -131072), 131072);
            hc_ball_phi_y = MIN(MAX(hc_ball_phi_y + (int32_t)((int64_t)cdy * (int64_t)gain), -131072), 131072);
            int32_t  px8     = hc_ball_phi_x >> 8;
            int32_t  py8     = hc_ball_phi_y >> 8;
            uint32_t mag8_sq = (uint32_t)(px8 * px8 + py8 * py8);
            if (mag8_sq >= 65536U) {
                uint32_t mag8 = hc_isqrt(mag8_sq);
                if (min_ms && timer_elapsed32(hc_ball_last_fire) < min_ms) {
                    hc_ball_phi_x = (hc_ball_phi_x * 256) / (int32_t)mag8;
                    hc_ball_phi_y = (hc_ball_phi_y * 256) / (int32_t)mag8;
                    return true;
                }
                int32_t  ax  = hc_ball_phi_x < 0 ? -hc_ball_phi_x : hc_ball_phi_x;
                int32_t  ay  = hc_ball_phi_y < 0 ? -hc_ball_phi_y : hc_ball_phi_y;
                uint8_t  dir = ax >= ay ? (hc_ball_phi_x > 0 ? 3 : 2) : (hc_ball_phi_y > 0 ? 1 : 0);
                uint16_t out = hc_find_ball(g_root, g_sub, dir);
                if (out > KC_TRNS) {
                    uint32_t rem8 = mag8 > 256U ? MIN(mag8 - 256U, 128U) : 0U;
                    hc_ball_phi_x = (hc_ball_phi_x * (int32_t)rem8) / (int32_t)mag8;
                    hc_ball_phi_y = (hc_ball_phi_y * (int32_t)rem8) / (int32_t)mag8;
                    if (g_sub) hc_sub_used |= g_sub;
                    hc_mark_used(g_root);
                    hc_ball_last_fire = now;
                    ap_led_hc_flash();
                    hc_dispatch(out, true);
                    hc_dispatch(out, false);
                } else {
                    hc_ball_phi_x = hc_ball_phi_y = 0;
                }
            }
        } else {
            // Distance accumulation: Tap #1 breakout from rest, or Fixed-distance Repeat mode.
            hc_ball_x = MIN(MAX(hc_ball_x + dx, -16384), 16384);
            hc_ball_y = MIN(MAX(hc_ball_y + dy, -16384), 16384);
            uint32_t ft      = cfg.thresh;
            uint32_t dist_sq = (uint32_t)(hc_ball_x * hc_ball_x + hc_ball_y * hc_ball_y);
            if (dist_sq >= ft * ft) {
                if (hc_ball_repeating && min_ms && timer_elapsed32(hc_ball_last_fire) < min_ms) {
                    uint32_t mag = hc_isqrt(dist_sq);
                    hc_ball_x    = (hc_ball_x * (int32_t)ft) / (int32_t)mag;
                    hc_ball_y    = (hc_ball_y * (int32_t)ft) / (int32_t)mag;
                    return true;
                }
                int32_t ax  = hc_ball_x < 0 ? -hc_ball_x : hc_ball_x;
                int32_t ay  = hc_ball_y < 0 ? -hc_ball_y : hc_ball_y;
                uint8_t dir = ax >= ay ? (hc_ball_x > 0 ? 3 : 2) : (hc_ball_y > 0 ? 1 : 0); // 0=Up, 1=Down, 2=Left, 3=Right
                hc_ball_x = hc_ball_y = 0;
                hc_ball_phi_x = hc_ball_phi_y = 0;
                uint16_t out = hc_find_ball(g_root, g_sub, dir);
                if (out > KC_TRNS) {
                    if (g_sub) hc_sub_used |= g_sub;
                    hc_mark_used(g_root);
                    hc_ball_last_fire = now;
                    if (hc_ball_oneshot(g_root)) hc_ball_fired = true;
                    else hc_ball_repeating = true;
                    ap_led_hc_flash();
                    hc_dispatch(out, true);
                    hc_dispatch(out, false);
                }
            }
        }
        return true;
    }
    if (hc_ball_ctx_root != AP_HC_UNUSED) hc_ball_ctx_reset();

    // 2. Continue an active Deferred drag.
    if (hc_ball_drag_col != AP_HC_UNUSED) return true; // let r->x / r->y flow to better_dragscroll

    // 3. Process deferred hosts (Smart unblock pauses while a chord or nested sub-host is active).
    if (!hc_deferred || (!r->x && !r->y && !hc_ball_x && !hc_ball_y)) return false;

    uint8_t smart_col = AP_HC_UNUSED, ball_col = AP_HC_UNUSED;
    for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
        uint8_t bit = 1U << c;
        if (!(hc_deferred & bit) || (hc_used & bit)) continue;
        uint8_t m = hc_mode(c);
        if (m == HC_MODE_SMART && !hc_pend && !hc_sub_mask && smart_col == AP_HC_UNUSED) smart_col = c;
        else if (m == HC_MODE_DEFERRED && hc_ball(c) == HC_BALL_DRAG && ball_col == AP_HC_UNUSED) ball_col = c;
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
        hc_unblock_host(target); // sends host DOWN at pre-drag pixel; host stays armed in hc_held
        r->x = sx;
        r->y = sy;
        return false;
    }

    if (hc_ball(target) == HC_BALL_DRAG) {
        hc_ball_drag_col = target;
        hc_mark_used(target);
        ap_hc_drag_set(true);
        r->x      = hc_sat16(hc_ball_x);
        r->y      = hc_sat16(hc_ball_y);
        hc_ball_x = hc_ball_y = 0;
        return true;
    }
    return false;
}

uint16_t ap_hc_knob_lookup(uint8_t kcol, uint8_t *host_out) {
    if (!hc_held || kcol >= 4) return KC_NO;
    uint16_t kbit = AP_HC_KNOB_BIT(kcol);
    // 1. Nested knob chords take priority while inside a sub-host stack.
    if (hc_sub_mask != 0 && hc_sub_root < AP_HOST_COUNT) {
        for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
            ap_hc_t *h = &dyn.hc[i];
            if (h->hold_btn == hc_sub_root && h->sub_mask == hc_sub_mask &&
                h->trigger_mask == kbit && h->out > KC_TRNS) {
                if (host_out) *host_out = (uint8_t)(hc_sub_root | 0x80U);
                return h->out;
            }
        }
    }
    // 2. Fallback to top-level knob chords on held primary hosts (newest-pressed first).
    for (int8_t k = (int8_t)hc_order_n - 1; k >= 0; k--) {
        uint8_t c = hc_order[k];
        if (!(hc_held & (1U << c))) continue;
        for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
            ap_hc_t *h = &dyn.hc[i];
            if (h->hold_btn == c && h->sub_mask == 0 &&
                h->trigger_mask == kbit && h->out > KC_TRNS) {
                if (host_out) *host_out = c;
                return h->out;
            }
        }
    }
    return KC_NO;
}

void ap_hc_knob_commit(uint8_t host_col, bool flash) {
    if (host_col & 0x80U) hc_sub_used |= hc_sub_mask;
    hc_mark_used(host_col & 0x07U);
    hc_ball_x = hc_ball_y = 0;
    if (flash) ap_led_hc_flash();
}

void ap_hc_knob_fire(uint16_t kc) {
    if (kc <= KC_TRNS) return;
    hc_dispatch(kc, true);
    hc_dispatch(kc, false);
}

bool ap_hc_pre_process(uint16_t keycode, keyrecord_t *record) {
    if (hc_replaying) return true;
    if (record->event.type != KEY_EVENT || record->event.key.row != 0 || record->event.key.col >= AP_HOST_COUNT) {
        return true;
    }
    uint8_t col = hc_col(record);
    uint8_t bit = 1U << col;

    if (record->event.pressed) {
        hc_flush_pend_up(col);
        hc_flush_tap_out();
        hc_swallow &= ~bit;
        record->event.time = timer_read(); // stamp physical press time once
        hc_refresh_armed();

        // 4. Multi-button trigger chord already pending.
        if (hc_pend) {
            uint16_t want = hc_pend | bit;
            if (hc_find_btn(hc_pend_root, hc_pend_sub, want, false, false) >= 0) {
                if (hc_n < 8) hc_buf[hc_n++] = *record;
                hc_pend = want;
                if (hc_find_btn(hc_pend_root, hc_pend_sub, want, false, true) < 0) hc_resolve(true);
                return false;
            }
            hc_resolve(true);
        }

        // 5. Already inside a nested sub-host state.
        if (hc_sub_mask != 0 && hc_sub_root < AP_HOST_COUNT) {
            if (!(hc_sub_mask & bit) && col != hc_sub_root) {
                if (hc_has_nested_with(hc_sub_root, (uint8_t)(hc_sub_mask | bit))) {
                    if (hc_sub_depth < AP_HOST_COUNT) hc_sub_stack[hc_sub_depth++] = col;
                    hc_sub_mask |= bit;
                    hc_sub_used &= ~bit;
                    hc_ball_ctx_reset();
                    return false;
                }
                if (hc_find_btn(hc_sub_root, hc_sub_mask, bit, false, false) >= 0) {
                    hc_queue_btn_trigger(record, hc_sub_root, hc_sub_mask, bit);
                    return false;
                }
            }
            return true; // unmapped button while inside nested state passes through without unblocking root
        }

        // 6. Top-level: search armed primary hosts newest-pressed first.
        if (hc_armed) {
            for (int8_t k = (int8_t)hc_order_n - 1; k >= 0; k--) {
                uint8_t root = hc_order[k];
                if (root == col || !(hc_armed & (1U << root))) continue;
                if (hc_has_nested_with(root, bit)) {
                    hc_sub_root     = root;
                    hc_sub_mask     = bit;
                    hc_sub_stack[0] = col;
                    hc_sub_depth    = 1;
                    hc_sub_used     = 0;
                    hc_ball_ctx_reset();
                    return false;
                }
            }
            for (int8_t k = (int8_t)hc_order_n - 1; k >= 0; k--) {
                uint8_t root = hc_order[k];
                if (root == col || !(hc_armed & (1U << root))) continue;
                if (hc_find_btn(root, 0, bit, false, false) >= 0) {
                    hc_queue_btn_trigger(record, root, 0, bit);
                    return false;
                }
            }
        }

        // 7. No chord matched: resolve unused deferred hosts, then register this button as a potential host.
        for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
            uint8_t b = 1U << c;
            if (!(hc_deferred & b) || ((hc_used | drag_hosts) & b)) continue;
            if (!(hc_armed & b)) {
                hc_held  &= ~b;
                hc_armed &= ~b;
                hc_order_remove(c);
                hc_unblock_host(c);
            } else if (hc_mode(c) == HC_MODE_SMART) {
                hc_unblock_host(c);
            }
        }
        remember_drag_host(col, keycode);
        if (drag_hosts & bit) {
            hc_ball_ctx_reset();
            if (hc_ball_drag_col != AP_HC_UNUSED) {
                hc_ball_drag_col = AP_HC_UNUSED;
                ap_hc_drag_set(false);
            }
        }
        hc_held |= bit;
        hc_order_push(col);
        if (col == hc_ball_ctx_root) hc_ball_ctx_reset();
        hc_down_rec[col] = *record;
        hc_used          &= ~bit;
        hc_live_released &= ~bit;
        if (timer_elapsed(record->event.time) >= dyn.hc_hold_term) hc_armed |= bit;
        else hc_armed &= ~bit;
        // Direct RMB waits for movement or release regardless of saved host mode.
        if (keycode == MS_BTN2 || (!(drag_hosts & bit) && hc_is_active_host(col) && hc_mode(col) != HC_MODE_LIVE)) {
            hc_deferred |= bit;
            hc_ball_x = hc_ball_y = 0;
            return false;
        }
        return true;
    }

    // Release
    if (hc_pend) hc_resolve(false); // must run before modifying hc_held / hc_sub_mask

    // 2. Releasing a button inside the active sub-host stack.
    if (hc_sub_mask & bit) {
        uint8_t pos = hc_sub_depth;
        for (uint8_t i = 0; i < hc_sub_depth; i++) {
            if (hc_sub_stack[i] == col) {
                pos = i;
                break;
            }
        }
        if (pos + 1 == hc_sub_depth) {
            // Normal LIFO pop of deepest sub-host.
            hc_sub_depth--;
            hc_sub_mask &= ~bit;
            uint8_t parent_sub = hc_sub_mask;
            if (!(hc_sub_used & bit)) {
                int8_t ex = hc_find_btn(hc_sub_root, parent_sub, bit, true, false);
                if (ex >= 0) {
                    hc_mark_used(hc_sub_root);
                    if (parent_sub) hc_sub_used |= parent_sub;
                    hc_start_tap_out(dyn.hc[ex].out);
                    ap_led_hc_flash();
                } else if (hc_sub_root < AP_HOST_COUNT && (hc_deferred & (1U << hc_sub_root))) {
                    hc_used |= (1U << hc_sub_root); // suppress accidental deferred click without live_release
                }
            }
            hc_sub_used &= ~bit;
            if (!hc_sub_depth) {
                hc_sub_root = AP_HC_UNUSED;
                hc_sub_mask = 0;
                hc_sub_used = 0;
            }
            hc_ball_ctx_reset();
            return false;
        }
        // Out-of-order release of a middle sub-host: swallow deeper sub-hosts and unwind.
        if (pos < hc_sub_depth) {
            for (uint8_t i = pos + 1; i < hc_sub_depth; i++) {
                uint8_t db = 1U << hc_sub_stack[i];
                hc_swallow  |= db;
                hc_sub_mask &= ~db;
                hc_sub_used &= ~db;
            }
            hc_sub_mask  &= ~bit;
            hc_sub_used  &= ~bit;
            hc_sub_depth  = pos;
            if (!hc_sub_depth) {
                hc_sub_root = AP_HC_UNUSED;
                hc_sub_mask = 0;
                hc_sub_used = 0;
            }
        }
        hc_ball_ctx_reset();
        return false;
    }

    // 3. Releasing hc_sub_root while sub-hosts are still held (early root release).
    if (hc_sub_mask != 0 && col == hc_sub_root) {
        if (hc_sub_depth == 1 && !hc_sub_used) {
            int8_t ex = hc_find_btn(hc_sub_root, 0, hc_sub_mask, true, false);
            if (ex >= 0) {
                hc_mark_used(hc_sub_root);
                hc_start_tap_out(dyn.hc[ex].out);
                ap_led_hc_flash();
            } else if (hc_deferred & bit) {
                hc_used |= bit;
            }
        }
        hc_swallow   |= hc_sub_mask;
        hc_sub_root   = AP_HC_UNUSED;
        hc_sub_mask   = 0;
        hc_sub_depth  = 0;
        hc_sub_used   = 0;
        hc_ball_ctx_reset();
    }

    // 4. Standard release cleanup.
    drag_hosts &= ~bit;
    hc_held  &= ~bit;
    hc_armed &= ~bit;
    hc_order_remove(col);
    if (col == hc_ball_ctx_root) hc_ball_ctx_reset();
    if (hc_ball_drag_col == col) {
        hc_ball_drag_col = AP_HC_UNUSED;
        ap_hc_drag_set(false);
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
        hc_ball_x = hc_ball_y = 0;
        if (used) return false; // skip parent release
        // Unused tap-on-release: send press now and queue release 10 ms later (non-blocking).
        keyrecord_t down = hc_down_rec[col];
        down.event.time  = timer_read();
        hc_send_record(down);
        hc_pend_up_time[col] = timer_read();
        hc_pend_up_mask |= bit;
        return false;
    }
    hc_used &= ~bit;
    return true;
}

void ap_hc_task(void) {
    // 1. Flush queued non-blocking tap-on-release UP events and dual-role sub-host fallback taps.
    if (hc_pend_up_mask) {
        for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
            if ((hc_pend_up_mask & (1U << c)) && timer_elapsed(hc_pend_up_time[c]) >= HC_TAP_HOLD_MS) {
                hc_flush_pend_up(c);
            }
        }
    }
    if (hc_tap_kc && timer_elapsed(hc_tap_time) >= HC_TAP_HOLD_MS) hc_flush_tap_out();

    // 2. Latch Hold-Chord arming once a held host crosses hc_hold_term.
    hc_refresh_armed();

    // 3. Smart auto-unblock timer (optional, 0 = move only; pauses while trigger chord or sub-host is active).
    if (!hc_pend && !hc_sub_mask && hc_deferred && dyn.hc_unblock_ms) {
        for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
            uint8_t bit = 1U << c;
            if ((hc_deferred & bit) && hc_mode(c) == HC_MODE_SMART && !((hc_used | drag_hosts) & bit) && !hc_has_ball(c, 0) &&
                timer_elapsed(hc_down_rec[c].event.time) >= dyn.hc_unblock_ms) {
                hc_unblock_host(c);
            }
        }
    }

    // 4. Stuck-state guard when all physical row-0 buttons are up (never drops pending 10 ms tap UP events).
    if (!hc_replaying && !matrix_get_row(0)) {
        if (hc_ball_drag_col != AP_HC_UNUSED) {
            hc_ball_drag_col = AP_HC_UNUSED;
            ap_hc_drag_set(false);
        }
        if (hc_out) hc_release_out();
        drag_hosts       = 0;
        hc_held          = 0;
        hc_armed         = 0;
        hc_order_n       = 0;
        hc_deferred      = 0;
        hc_used          = 0;
        hc_live_released = 0;
        hc_swallow       = 0;
        hc_pend          = 0;
        hc_pend_root     = AP_HC_UNUSED;
        hc_pend_sub      = 0;
        hc_n             = 0;
        hc_sub_root      = AP_HC_UNUSED;
        hc_sub_mask      = 0;
        hc_sub_depth     = 0;
        hc_sub_used      = 0;
        hc_ball_ctx_reset();
    }

    // 5. Multi-button Hold-Chord trigger resolution timeout.
    if (hc_pend && timer_elapsed(hc_timer) >= AP_HC_CHORD_TERM_MS) hc_resolve(true);
}

/* ---- Storage and Via ---- */

static void dyn_save(void) {
    eeconfig_update_user_datablock(&dyn, APLUS_DYN_OFFSET, sizeof(dyn));
}

static void dyn_sanitize(void) {
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = MIN(MAX(dyn.td[i].term, 50), 2000);
    dyn.hc_move_thresh = MIN(MAX(dyn.hc_move_thresh, 1), 60);
    if (dyn.hc_unblock_ms) dyn.hc_unblock_ms = MIN(MAX(dyn.hc_unblock_ms, 50), 2000);
    dyn.hc_hold_term   = MIN(dyn.hc_hold_term, 500);
    for (uint8_t c = 0; c < AP_HOST_COUNT; c++) {
        uint8_t v = dyn.hc_host[c] & 0x3F;
        if ((v & 0x03) == 3) v = (v & ~0x03) | HC_MODE_LIVE;
        if (((v >> 3) & 0x03) > HC_BALL_DRAG) v &= ~(0x03 << 3);
        dyn.hc_host[c] = v;
    }
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        ap_hc_t *h = &dyn.hc[i];
        if (h->hold_btn >= AP_HOST_COUNT) {
            h->hold_btn = AP_HC_UNUSED;
            h->sub_mask = 0;
        } else {
            h->sub_mask &= (uint8_t)(~(1U << h->hold_btn));
        }
        h->trigger_mask &= (AP_HC_BTN_MASK | AP_HC_KNOB_MASK | AP_HC_BALL_MASK);
        uint16_t bm = h->trigger_mask & AP_HC_BALL_MASK;
        uint16_t km = h->trigger_mask & AP_HC_KNOB_MASK;
        if (bm) {
            h->trigger_mask = bm & (uint16_t)(0U - bm); // keep lowest ball direction bit only
        } else if (km) {
            h->trigger_mask = km & (uint16_t)(0U - km); // keep lowest knob bit only; clear button bits
        } else if (h->hold_btn < AP_HOST_COUNT) {
            h->trigger_mask &= (uint16_t)(~((1U << h->hold_btn) | (uint16_t)h->sub_mask));
        }
    }
}

void dyn_defaults(void) {
    memset(&dyn, 0, sizeof(dyn));
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = TAPPING_TERM;
    dyn.hc_move_thresh = 6;
    dyn.hc_unblock_ms  = 0;
    dyn.hc_hold_term   = AP_HC_HOLD_TERM_DEFAULT;
    dyn.hc_host[0]     = HC_MODE_SMART; // BL defaults to Smart (Move-Unblock)
    for (uint8_t c = 1; c < AP_HOST_COUNT; c++) dyn.hc_host[c] = HC_MODE_DEFERRED;
    for (uint8_t i = 0; i < AP_HC_COUNT; i++) {
        dyn.hc[i].hold_btn = AP_HC_UNUSED;
        dyn.hc[i].sub_mask = 0;
    }
    // hue, sat: Base, confirm blink, right hand, left hand, drag scroll, sniper, hold-chord, alert
    static const uint8_t stock[AP_COLOUR_COUNT][2] = {
        {180, 220}, // base
        {240, 250}, // confirm blink
        {135, 240}, // right hand
        {220, 240}, // left hand
        {85, 240},  // drag scroll
        {30, 250},  // sniper
        {195, 240}, // hold-chord flash
        {0, 255},   // sensor recovery alert
    };
    for (uint8_t i = 0; i < AP_COLOUR_COUNT; i++) {
        dyn.colour[i][0] = stock[i][0];
        dyn.colour[i][1] = stock[i][1];
    }
    dyn_save();
}

// v17-v19 kept 32 hold-chords with the motion profiles right behind them at 446. Move the profiles first,
// then switch off the new slots: their bytes still hold the old profiles, keymap and macros.
void dyn_grow(void) {
    uint8_t motion[32];
    eeconfig_read_user_datablock(motion, 446, sizeof(motion));
    eeconfig_update_user_datablock(motion, AP_MOTION_OFFSET, sizeof(motion));
    for (uint8_t i = 32; i < AP_HC_COUNT; i++) dyn.hc[i] = (ap_hc_t){.hold_btn = AP_HC_UNUSED};
    eeconfig_update_user_datablock(&dyn.hc[32], APLUS_DYN_OFFSET + offsetof(ap_dyn_t, hc[32]), sizeof(ap_hc_t) * (AP_HC_COUNT - 32));
}

void dyn_init(void) {
    eeconfig_read_user_datablock(&dyn, APLUS_DYN_OFFSET, sizeof(dyn));
    dyn_sanitize();
    for (uint8_t i = 0; i < AP_TD_COUNT; i++)
        td_actions[i] = (tap_dance_action_t){.fn = {NULL, td_finished, td_reset, NULL}, .user_data = (void *)(uintptr_t)i};
}

// Byte offset and size of a hold-chord field, -1 if index or field is out of range / retired (field 2 = layer).
static int8_t hc_field(uint8_t index, uint8_t field, size_t *n) {
    if (index >= AP_HC_COUNT) return -1;
    switch (field) {
        case 0: *n = 1; return offsetof(ap_hc_t, hold_btn);
        case 1: *n = 2; return offsetof(ap_hc_t, trigger_mask);
        case 3: *n = 2; return offsetof(ap_hc_t, out);
        case 4: *n = 1; return offsetof(ap_hc_t, sub_mask);
        default: return -1;
    }
}

// d = [index, field, val...] for td (fields 0..4, 2B each),
// hc (0=hold_btn 1B, 1=trigger_mask 2B, 3=out 2B, 4=sub_mask 1B; 2 retired);
// [col, val] for hc_host; [val] for hc_move_thresh; [val_hi, val_lo] for hc_unblock_ms / hc_hold_term;
// [index, hue, sat] for colour (0..7). 2-byte values are big-endian.
bool dyn_via_set(uint8_t id, uint8_t *d) {
    void  *f;
    size_t n = 2;
    if (id == id_ap_colour) {
        if (d[0] >= AP_COLOUR_COUNT) return false;
        f                   = dyn.colour[d[0]];
        dyn.colour[d[0]][0] = d[1];
        dyn.colour[d[0]][1] = d[2];
        leds_refresh();
    } else if (id == id_ap_hc_unblock_ms) {
        f                 = &dyn.hc_unblock_ms;
        dyn.hc_unblock_ms = (uint16_t)d[0] << 8 | d[1];
    } else if (id == id_ap_hc_hold_term) {
        f                = &dyn.hc_hold_term;
        dyn.hc_hold_term = (uint16_t)d[0] << 8 | d[1];
    } else if (id == id_ap_hc_move_thresh) {
        f                  = &dyn.hc_move_thresh;
        n                  = 1;
        dyn.hc_move_thresh = d[0];
    } else if (id == id_ap_hc_host) {
        if (d[0] >= AP_HOST_COUNT) return false;
        f                 = &dyn.hc_host[d[0]];
        n                 = 1;
        dyn.hc_host[d[0]] = d[1];
    } else if (id == id_ap_td) {
        if (d[0] >= AP_TD_COUNT || d[1] >= 5) return false;
        uint16_t *k = &((uint16_t *)&dyn.td[d[0]])[d[1]];
        f           = k;
        *k          = (uint16_t)d[2] << 8 | d[3];
    } else if (id == id_ap_hc) {
        int8_t off = hc_field(d[0], d[1], &n);
        if (off < 0) return false;
        uint8_t *slot = (uint8_t *)&dyn.hc[d[0]];
        f             = slot + off;
        if (n == 2) *(uint16_t *)f = (uint16_t)d[2] << 8 | d[3];
        else *(uint8_t *)f = d[2];
        // The sanitizer may also clear bits in sub_mask / trigger_mask: save the whole slot.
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
    if (id == id_ap_hc_hold_term) {
        d[0] = dyn.hc_hold_term >> 8;
        d[1] = dyn.hc_hold_term & 0xFF;
        return true;
    }
    if (id == id_ap_colour) {
        if (d[0] >= AP_COLOUR_COUNT) return false;
        d[1] = dyn.colour[d[0]][0];
        d[2] = dyn.colour[d[0]][1];
        return true;
    }
    if (id == id_ap_td) {
        if (d[0] >= AP_TD_COUNT || d[1] >= 5) return false;
        uint16_t v = ((uint16_t *)&dyn.td[d[0]])[d[1]];
        d[2]       = v >> 8;
        d[3]       = v & 0xFF;
        return true;
    }
    return false;
}
