/* A+: 8 tap dances, 8 combos and LED colours edited over Via (values 140-143), stored in EEPROM.
 * Tap dance n is TD(n), n = 1..8 (TD(0) is plodah's drag scroll dance).
 * Own compilation unit: QMK compiles keymap.c inside keymap_introspection.c, whose weak
 * tap_dance_get/combo_get we override here. GPL-2.0-or-later. */
#include QMK_KEYBOARD_H
#include "keymap_introspection.h"
#include "aplus_dynamic.h"
#include <string.h>

#ifndef HSV_NAVBLUE
#    error "keyboard config.h colours missing"
#endif

ap_dyn_t dyn;
enum { id_ap_td = 140, id_ap_combo, id_ap_combo_term, id_ap_colour };

/* ---- Tap dance ---- */

static uint16_t td_active[AP_TD_COUNT]; // what finished() pressed, so reset() can release it

// Tap dance fields take basic keys (with mods), mouse/media keys, MO() and TG(). Anything else is ignored:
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
    return tap_dance_count_raw() + AP_TD_COUNT; // plodah's TD(0), then TD(1..8)
}
tap_dance_action_t *tap_dance_get(uint16_t i) {
    if (i < tap_dance_count_raw()) return tap_dance_get_raw(i);
    i -= tap_dance_count_raw();
    return i < AP_TD_COUNT ? &td_actions[i] : NULL;
}

uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    if (IS_QK_TAP_DANCE(keycode)) {
        uint8_t i = QK_TAP_DANCE_GET_INDEX(keycode);
        uint16_t raw = tap_dance_count_raw();
        if (i >= raw && i < raw + AP_TD_COUNT) return dyn.td[i - raw].term;
    }
    return TAPPING_TERM;
}

/* ---- Combos ---- */

static uint16_t combo_keys[AP_COMBO_COUNT][AP_COMBO_KEYS + 1];
static combo_t  combos[AP_COMBO_COUNT];

// Fixed slots: slot i is always combos[i], so QMK's buffered indexes never move.
// An incomplete slot (under 2 keys or no output) gets an empty key list and never matches.
static void combos_rebuild(void) {
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++) {
        uint8_t k = 0;
        for (uint8_t j = 0; j < AP_COMBO_KEYS; j++)
            if (dyn.combo[i].keys[j]) combo_keys[i][k++] = dyn.combo[i].keys[j];
        if (k < 2 || !dyn.combo[i].out) k = 0;
        combo_keys[i][k] = COMBO_END;
        combos[i]        = (combo_t){.keys = combo_keys[i], .keycode = k ? dyn.combo[i].out : KC_NO};
    }
}

static deferred_token rebuild_token = INVALID_DEFERRED_TOKEN;
static uint32_t combos_rebuild_when_idle(uint32_t t, void *arg) {
    for (uint8_t r = 0; r < MATRIX_ROWS; r++)
        if (matrix_get_row(r)) return 200; // a button is down: try again shortly
    combos_rebuild();
    rebuild_token = INVALID_DEFERRED_TOKEN;
    return 0;
}
// One executor for a burst of combo writes, so a restore cannot use up QMK's 8 slots.
static void combos_rebuild_later(void) {
    if (rebuild_token == INVALID_DEFERRED_TOKEN || !extend_deferred_exec(rebuild_token, 50))
        rebuild_token = defer_exec(50, combos_rebuild_when_idle, NULL);
}

uint16_t combo_count(void) {
    return combo_count_raw() + AP_COMBO_COUNT;
}
combo_t *combo_get(uint16_t i) {
    uint16_t raw = combo_count_raw();
    if (i < raw) return combo_get_raw(i);
    return &combos[MIN(i - raw, AP_COMBO_COUNT - 1)]; // never NULL
}
uint16_t get_combo_term(uint16_t index, combo_t *combo) {
    return index >= combo_count_raw() ? dyn.combo_term : COMBO_TERM;
}

/* ---- Storage and Via ---- */

static void dyn_save(void) {
    eeconfig_update_user_datablock(&dyn, APLUS_DYN_OFFSET, sizeof(dyn));
}

static void dyn_sanitize(void) {
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = MIN(MAX(dyn.td[i].term, 50), 2000);
    dyn.combo_term = MIN(MAX(dyn.combo_term, 10), 500);
}

void dyn_defaults(void) {
    memset(&dyn, 0, sizeof(dyn));
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = TAPPING_TERM;
    dyn.combo_term = COMBO_TERM;
    combos_rebuild_later(); // a reset at runtime takes effect without a replug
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
    combos_rebuild();
}

// d = [index, field, value_hi, value_lo] for td/combo; [value_hi, value_lo] for combo term.
static uint16_t *dyn_field(uint8_t id, uint8_t *d) {
    if (id == id_ap_td && d[0] < AP_TD_COUNT && d[1] < 5) return &((uint16_t *)&dyn.td[d[0]])[d[1]];
    if (id == id_ap_combo && d[0] < AP_COMBO_COUNT && d[1] < 5) return &((uint16_t *)&dyn.combo[d[0]])[d[1]];
    return NULL;
}

bool dyn_via_set(uint8_t id, uint8_t *d) {
    void *f;
    if (id == id_ap_colour) { // d = [index, hue, sat]
        if (d[0] >= 10) return false;
        f = dyn.colour[d[0]];
        dyn.colour[d[0]][0] = d[1];
        dyn.colour[d[0]][1] = d[2];
        leds_refresh();
    } else if (id == id_ap_combo_term) {
        f = &dyn.combo_term;
        dyn.combo_term = d[0] << 8 | d[1];
    } else {
        uint16_t *k = dyn_field(id, d);
        if (!k) return false;
        f = k;
        *k = d[2] << 8 | d[3];
    }
    dyn_sanitize();
    if (id == id_ap_combo) combos_rebuild_later();
    // Write only the 2 changed bytes: a full-block write costs ~37 wear-levelling log entries.
    eeconfig_update_user_datablock(f, APLUS_DYN_OFFSET + ((uint8_t *)f - (uint8_t *)&dyn), 2);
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
    uint16_t *f = dyn_field(id, d);
    if (!f) return false;
    d[2] = *f >> 8;
    d[3] = *f & 0xFF;
    return true;
}
