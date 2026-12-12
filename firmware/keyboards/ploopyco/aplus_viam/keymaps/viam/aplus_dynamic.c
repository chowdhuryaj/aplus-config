/* A+: 16 tap dances, 16 physical-button combos (global or per-layer) and LED colours edited over Via
 * (values 140-143), stored in EEPROM.
 * Tap dance n is TD(n), n = 1..16 (TD(0) is plodah's drag scroll dance).
 * Physical combos match row-0 button bitmasks (already left-hand mirrored by QMK swap_hands), so they
 * automatically follow whatever keycodes are on those buttons.
 * Own compilation unit: QMK compiles keymap.c inside keymap_introspection.c, whose weak
 * tap_dance_get we override here. GPL-2.0-or-later. */
#include QMK_KEYBOARD_H
#include "keymap_introspection.h"
#ifndef NO_ACTION_TAPPING
#    include "action_tapping.h"
#endif
#include "aplus_dynamic.h"
#include <string.h>

#ifndef HSV_NAVBLUE
#    error "keyboard config.h colours missing"
#endif

ap_dyn_t dyn;
enum { id_ap_td = 140, id_ap_combo, id_ap_combo_term, id_ap_colour };

/* ---- Tap dance ---- */

static uint16_t td_active[AP_TD_COUNT]; // what finished() pressed, so reset() can release it

// Tap dance fields take basic keys (with mods), mouse/media keys, MO(), TG() and TO(). Anything else is ignored:
// register_code16 would send junk for custom or mod-tap codes.
static bool kc_plain(uint16_t kc) {
    return IS_QK_BASIC(kc) || IS_QK_MODS(kc);
}
// Wheel keys send one real notch (keymap.c); mousekeys would send 1/120 of one on Windows and Linux.
static bool kc_wheel(uint16_t kc) {
    return kc >= MS_WHLU && kc <= MS_WHLR;
}
static void kc_down(uint16_t kc) {
    if (IS_QK_MOMENTARY(kc)) layer_on(QK_MOMENTARY_GET_LAYER(kc));
    else if (IS_QK_TOGGLE_LAYER(kc)) layer_invert(QK_TOGGLE_LAYER_GET_LAYER(kc));
    else if (IS_QK_TO(kc)) layer_move(QK_TO_GET_LAYER(kc));
    else if (kc_wheel(kc)) ap_wheel_notch(kc);
    else if (kc_plain(kc)) register_code16(kc);
}
static void kc_up(uint16_t kc) {
    if (IS_QK_MOMENTARY(kc)) layer_off(QK_MOMENTARY_GET_LAYER(kc));
    else if (kc_plain(kc) && !kc_wheel(kc)) unregister_code16(kc);
}

static void td_finished(tap_dance_state_t *s, void *ud) {
    uint8_t  i = (uintptr_t)ud;
    ap_td_t *t = &dyn.td[i];
    bool     held = s->pressed; // hold wins even if another button interrupts
    uint16_t kc = KC_NO;
    if (s->count == 1) {
        kc = held && t->hold ? t->hold : t->tap;
    } else if (s->count == 2 && held && t->tap_hold) {
        kc = t->tap_hold;
    } else if (s->count == 2 && t->double_tap) {
        kc = t->double_tap;
    } else { // no action for this count: repeat the tap
        for (uint8_t n = 1; n < s->count && kc_plain(t->tap); n++) kc_wheel(t->tap) ? ap_wheel_notch(t->tap) : tap_code16(t->tap);
        kc = t->tap;
    }
    td_active[i] = kc;
    if (kc) kc_down(kc);
}

static void td_reset(tap_dance_state_t *s, void *ud) {
    uint8_t i = (uintptr_t)ud;
    if (td_active[i]) kc_up(td_active[i]);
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

/* ---- Physical-button combos (global or per-layer) ---- */

static bool        cb_replaying;
static keyrecord_t cb_buf[8];
static uint8_t     cb_n;
static uint8_t     cb_mask;
static uint16_t    cb_timer;
static uint16_t    cb_active_out[AP_COMBO_COUNT];
static uint8_t     cb_active_mask[AP_COMBO_COUNT];
static uint8_t     cb_swallow_up;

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
}

bool ap_combo_pre_process(keyrecord_t *record) {
    if (cb_replaying) return true;
    if (record->event.type != KEY_EVENT || record->event.key.row != 0 || record->event.key.col >= 8) {
        if (cb_n) cb_flush();
        return true;
    }
    uint8_t bit       = 1 << record->event.key.col;
    uint8_t cur_layer = get_highest_layer(layer_state | default_layer_state);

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
    if (!cb_n || timer_elapsed(cb_timer) < dyn.combo_term) return;
    uint8_t cur_layer = get_highest_layer(layer_state | default_layer_state);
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
    dyn.combo_term = MIN(MAX(dyn.combo_term, 10), 500);
}

void dyn_defaults(void) {
    memset(&dyn, 0, sizeof(dyn));
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = TAPPING_TERM;
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++) dyn.combo[i].layer = AP_COMBO_GLOBAL;
    dyn.combo_term = COMBO_TERM;
    static const uint8_t stock[10][3] = {{HSV_NAVBLUE}, {HSV_NAVGREEN}, {HSV_RED}, {HSV_CYAN}, {HSV_CYAN},
                                         {HSV_CYAN}, {HSV_CYAN}, {HSV_CYAN}, {HSV_GESTUREYELLOW}, {HSV_OPTIONCHANGED}};
    for (uint8_t i = 0; i < 10; i++) {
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

// d = [index, field, val...] for td (fields 0..4, 2B each) and combo (field 0=mask 1B, 1=layer 1B, 2=out 2B);
// [val_hi, val_lo] for combo term; [index, hue, sat] for colour.
bool dyn_via_set(uint8_t id, uint8_t *d) {
    void  *f;
    size_t n = 2;
    if (id == id_ap_colour) {
        if (d[0] >= 10) return false;
        f                   = dyn.colour[d[0]];
        dyn.colour[d[0]][0] = d[1];
        dyn.colour[d[0]][1] = d[2];
        leds_refresh();
    } else if (id == id_ap_combo_term) {
        f              = &dyn.combo_term;
        dyn.combo_term = (uint16_t)d[0] << 8 | d[1];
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
    } else {
        return false;
    }
    dyn_sanitize();
    // Write only the changed bytes: a full-block write costs many wear-levelling log entries.
    eeconfig_update_user_datablock(f, APLUS_DYN_OFFSET + ((uint8_t *)f - (uint8_t *)&dyn), n);
    return true;
}

bool dyn_via_get(uint8_t id, uint8_t *d) {
    if (id == id_ap_colour) {
        if (d[0] >= 10) return false;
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
