/* A+: 16 tap dances, 16 physical-button combos (global or per-layer), LED colours, 8 key overrides and
 * 8 mouse-button overrides edited over Via (values 140-143, 149-150), stored in EEPROM.
 * Tap dance n is TD(n), n = 1..16 (TD(0) is plodah's drag scroll dance).
 * Physical combos match row-0 button bitmasks. QMK swap_hands has already mirrored the column; with
 * "combo mirror" off it is mapped back so combos stay on the same physical buttons in left-hand mode.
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
#include <stddef.h>

#ifndef HSV_NAVBLUE
#    error "keyboard config.h colours missing"
#endif

ap_dyn_t dyn;
enum { id_ap_td = 140, id_ap_combo, id_ap_combo_term, id_ap_colour, id_ap_ko = 149, id_ap_mbo };

/* ---- Tap dance ---- */

static uint16_t td_active[AP_TD_COUNT]; // what finished() pressed, so reset() can release it
static uint8_t td_taps[AP_TD_COUNT]; // same resolved tap/hold state on press and release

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
        kc = t->tap;
        for (uint8_t n = 1; n < s->count; n++) {
            if (kc <= KC_TRNS) break;
            if (kc_plain(kc) && !kc_wheel(kc)) tap_code16(kc);
            else if (kc_wheel(kc) || ap_os_ko_ok(kc) || IS_QK_MACRO(kc) || IS_QK_MOD_TAP(kc) || IS_QK_LAYER_TAP(kc)) {
                td_event(kc, true, 1);
                td_event(kc, false, 1);
            }
        }
    }
    td_active[i] = kc;
    td_taps[i] = held ? 0 : 1;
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

// Row-0 column a combo / MBO sees. QMK swap_hands already mirrored it; un-mirror when combo mirror is off.
// hand_swap_config is an involution, so applying it again gives the physical button.
static uint8_t cb_col(keyrecord_t *r) {
    uint8_t col = r->event.key.col, bit = 1 << col;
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

/* ---- Mouse-button overrides: hold one button, press others -> send `out` instead ---- */
// The hold button always passes through at once, so clicks and click-drags are untouched.
// Trigger presses made while it is held are swallowed until they resolve: an exact slot with no bigger
// slot fires at once, otherwise it waits up to combo_term. No match replays them as normal presses.

static uint8_t     mbo_held;  // row-0 buttons down
static uint8_t     mbo_pend;  // trigger buttons swallowed, not resolved yet
static keyrecord_t mbo_buf[8];
static uint8_t     mbo_n;
static uint16_t    mbo_timer;
static uint16_t    mbo_out;      // output held down, 0 = none
static uint8_t     mbo_out_mask; // its trigger buttons: releasing one releases the output
static uint8_t     mbo_swallow;  // trigger releases to eat

static bool mbo_valid(uint8_t i, uint8_t layer) {
    ap_mbo_t *m = &dyn.mbo[i];
    return m->hold_btn < 8 && m->trigger_mask && m->out != KC_NO && (mbo_held & (1 << m->hold_btn)) &&
           (m->layer == AP_COMBO_GLOBAL || m->layer == layer);
}

// exact: trigger == mask (layer-specific beats global); else any slot whose trigger contains mask
// (strict: and is bigger).
static int8_t mbo_find(uint8_t mask, uint8_t layer, bool exact, bool strict) {
    int8_t hit = -1;
    for (uint8_t i = 0; i < AP_MBO_COUNT; i++) {
        if (!mbo_valid(i, layer)) continue;
        uint8_t t = dyn.mbo[i].trigger_mask;
        if (exact ? t != mask : ((t & mask) != mask || (strict && t == mask))) continue;
        if (!exact || dyn.mbo[i].layer == layer) return (int8_t)i;
        if (hit < 0) hit = (int8_t)i;
    }
    return hit;
}

static void mbo_release_out(void) {
    if (!mbo_out) return;
    uint16_t out = mbo_out;
    mbo_out      = 0;
    mbo_out_mask = 0;
    cb_dispatch(out, false);
}

// keep: buttons are still down, so hold the output until a trigger button is released.
static void mbo_resolve(bool keep) {
    uint8_t pend = mbo_pend;
    int8_t  ex   = mbo_find(pend, cur_layer_get(), true, false);
    mbo_pend     = 0;
    if (ex < 0) { // no slot: the swallowed presses happen after all
        keyrecord_t local[8];
        uint8_t     n = mbo_n;
        memcpy(local, mbo_buf, n * sizeof(keyrecord_t));
        mbo_n = 0;
        for (uint8_t i = 0; i < n; i++) cb_send_record(local[i]);
        return;
    }
    mbo_n = 0;
    mbo_release_out();
    mbo_swallow |= pend;
    uint16_t out = dyn.mbo[ex].out;
    cb_dispatch(out, true);
    if (keep) {
        mbo_out      = out;
        mbo_out_mask = pend;
    } else {
        cb_dispatch(out, false);
    }
    ap_led_combo_flash();
}

// false = the event was swallowed.
static bool mbo_pre_process(keyrecord_t *record, uint8_t bit) {
    if (record->event.pressed) {
        mbo_held |= bit;
        uint8_t want  = mbo_pend | bit;
        uint8_t layer = cur_layer_get();
        if (mbo_find(want, layer, false, false) >= 0) { // MBO beats a regular combo while its hold button is down
            if (cb_n) cb_flush();
            if (!mbo_pend) mbo_timer = timer_read();
            if (mbo_n < 8) mbo_buf[mbo_n++] = *record;
            mbo_pend = want;
            if (mbo_find(want, layer, false, true) < 0) mbo_resolve(true); // nothing bigger to wait for
            return false;
        }
        if (mbo_pend) mbo_resolve(true); // another button ends the chord
        return true;
    }
    if (mbo_pend) mbo_resolve(false); // released before combo_term: a tap
    mbo_held &= ~bit;
    if (mbo_out_mask & bit) mbo_release_out();
    if (mbo_swallow & bit) {
        mbo_swallow &= ~bit;
        return false;
    }
    return true;
}

bool ap_combo_pre_process(keyrecord_t *record) {
    if (cb_replaying) return true;
    if (record->event.type != KEY_EVENT || record->event.key.row != 0 || record->event.key.col >= 8) {
        if (cb_n) cb_flush();
        return true;
    }
    uint8_t bit       = 1 << cb_col(record);
    uint8_t cur_layer = cur_layer_get();
    if (!mbo_pre_process(record, bit)) return false;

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
    if (mbo_pend && timer_elapsed(mbo_timer) >= dyn.combo_term) mbo_resolve(true);
    if (!cb_n || timer_elapsed(cb_timer) < dyn.combo_term) return;
    uint8_t cur_layer = cur_layer_get();
    int8_t  ex        = cb_find_exact(cb_mask, cur_layer);
    if (ex >= 0) cb_fire(ex, false);
    else cb_flush();
}

/* ---- Key overrides: trigger keycode (+ held mods) -> replacement ---- */

static uint16_t ko_trig[AP_KO_COUNT]; // trigger keycode whose replacement is down, by slot
static uint16_t ko_sent[AP_KO_COUNT]; // the replacement sent, so an edit while held still releases it

bool ap_ko_process(uint16_t keycode, keyrecord_t *record) {
    if (!record->event.pressed) {
        bool hit = false;
        for (uint8_t i = 0; i < AP_KO_COUNT; i++) {
            if (!ko_trig[i] || ko_trig[i] != keycode) continue;
            if (!kc_wheel(ko_sent[i])) {
                if (kc_plain(ko_sent[i])) unregister_code16(ko_sent[i]);
                else ap_os_exec(ko_sent[i], false);
            }
            ko_trig[i] = 0;
            hit        = true;
        }
        return !hit;
    }
    uint8_t m     = get_mods() | get_oneshot_mods();
    uint8_t held  = (m | m >> 4) & 0x0F; // 8-bit HID mods (left 0-3, right 4-7) to Ctrl/Shift/Alt/GUI
    uint8_t layer = cur_layer_get();
    int8_t  hit   = -1;
    for (uint8_t i = 0; i < AP_KO_COUNT; i++) {
        ap_ko_t *o = &dyn.ko[i];
        if (!o->trigger || o->trigger != keycode || !o->replacement || !(kc_plain(o->replacement) || ap_os_ko_ok(o->replacement))) continue;
        if ((held & o->trigger_mods) != o->trigger_mods) continue;
        if (o->layer == layer) {
            hit = (int8_t)i; // layer-specific beats global
            break;
        }
        if (o->layer == AP_COMBO_GLOBAL && hit < 0) hit = (int8_t)i;
    }
    if (hit < 0) return true;
    ap_ko_t *o     = &dyn.ko[hit];
    uint8_t  strip = o->trigger_mods | o->trigger_mods << 4;
    uint8_t  saved = get_mods();
    del_mods(strip);
    del_oneshot_mods(strip);         // a one-shot mod that matched is used up
    if (kc_wheel(o->replacement)) ap_wheel_notch(o->replacement);
    else if (kc_plain(o->replacement)) register_code16(o->replacement); // this report goes out without the trigger mods
    else ap_os_exec(o->replacement, true);
    set_mods(saved);                 // back for later keys; no report sent here
    ko_trig[hit] = keycode;
    ko_sent[hit] = o->replacement;
    ap_led_combo_flash();
    return false;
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
    for (uint8_t i = 0; i < AP_KO_COUNT; i++) {
        if (dyn.ko[i].layer >= DYNAMIC_KEYMAP_LAYER_COUNT) dyn.ko[i].layer = AP_COMBO_GLOBAL;
        dyn.ko[i].trigger_mods &= 0x0F;
    }
    for (uint8_t i = 0; i < AP_MBO_COUNT; i++) {
        ap_mbo_t *m = &dyn.mbo[i];
        if (m->layer >= DYNAMIC_KEYMAP_LAYER_COUNT) m->layer = AP_COMBO_GLOBAL;
        if (m->hold_btn >= 8) m->hold_btn = 0xFF;
        else m->trigger_mask &= ~(1 << m->hold_btn);
    }
}

void dyn_defaults(void) {
    memset(&dyn, 0, sizeof(dyn));
    for (uint8_t i = 0; i < AP_TD_COUNT; i++) dyn.td[i].term = TAPPING_TERM;
    for (uint8_t i = 0; i < AP_COMBO_COUNT; i++) dyn.combo[i].layer = AP_COMBO_GLOBAL;
    for (uint8_t i = 0; i < AP_KO_COUNT; i++) dyn.ko[i].layer = AP_COMBO_GLOBAL;
    for (uint8_t i = 0; i < AP_MBO_COUNT; i++) dyn.mbo[i].hold_btn = dyn.mbo[i].layer = 0xFF;
    dyn.combo_term = COMBO_TERM;
    // hue, sat. First 10 match the stock HSV_NAVBLUE ... HSV_OPTIONCHANGED colours.
    static const uint8_t stock[AP_COLOUR_COUNT][2] = {
        {180, 220}, {66, 240}, {0, 255}, {128, 255}, {128, 255}, {128, 255}, {128, 255}, {128, 255}, // layers
        {10, 250},  // flick active
        {240, 250}, // confirm blink
        {135, 240}, // right hand
        {220, 240}, // left hand
        {85, 240},  // drag scroll
        {30, 250},  // sniper
        {195, 240}, // combo / override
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

// Byte offset and size of a ko / mbo field, -1 if the index or field is out of range.
static int8_t slot_field(uint8_t id, uint8_t index, uint8_t field, size_t *n) {
    static const uint8_t ko_off[]  = {offsetof(ap_ko_t, trigger), offsetof(ap_ko_t, replacement),
                                      offsetof(ap_ko_t, trigger_mods), offsetof(ap_ko_t, layer)};
    static const uint8_t mbo_off[] = {offsetof(ap_mbo_t, hold_btn), offsetof(ap_mbo_t, trigger_mask),
                                      offsetof(ap_mbo_t, layer), offsetof(ap_mbo_t, flags), offsetof(ap_mbo_t, out)};
    if (id == id_ap_ko) {
        if (index >= AP_KO_COUNT || field >= 4) return -1;
        *n = field < 2 ? 2 : 1;
        return ko_off[field];
    }
    if (index >= AP_MBO_COUNT || field >= 5) return -1;
    *n = field == 4 ? 2 : 1;
    return mbo_off[field];
}

// d = [index, field, val...] for td (fields 0..4, 2B each), combo (field 0=mask 1B, 1=layer 1B, 2=out 2B),
// ko (0=trigger 2B, 1=replacement 2B, 2=trigger_mods 1B, 3=layer 1B) and
// mbo (0=hold_btn 1B, 1=trigger_mask 1B, 2=layer 1B, 3=flags 1B, 4=out 2B);
// [val_hi, val_lo] for combo term; [index, hue, sat] for colour. 2-byte values are big-endian.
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
    } else if (id == id_ap_ko || id == id_ap_mbo) {
        int8_t off = slot_field(id, d[0], d[1], &n);
        if (off < 0) return false;
        uint8_t *slot = id == id_ap_ko ? (uint8_t *)&dyn.ko[d[0]] : (uint8_t *)&dyn.mbo[d[0]];
        f             = slot + off;
        if (n == 2) *(uint16_t *)f = (uint16_t)d[2] << 8 | d[3];
        else *(uint8_t *)f = d[2];
        if (id == id_ap_mbo) { // the sanitizer may also change trigger_mask: save the whole slot
            f = slot;
            n = sizeof(ap_mbo_t);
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
    if (id == id_ap_ko || id == id_ap_mbo) {
        size_t n;
        int8_t off = slot_field(id, d[0], d[1], &n);
        if (off < 0) return false;
        uint8_t *f = (id == id_ap_ko ? (uint8_t *)&dyn.ko[d[0]] : (uint8_t *)&dyn.mbo[d[0]]) + off;
        if (n == 2) {
            uint16_t v = *(uint16_t *)f;
            d[2]       = v >> 8;
            d[3]       = v & 0xFF;
        } else {
            d[2] = *f;
        }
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
