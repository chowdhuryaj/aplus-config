#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define AP_TD_COUNT             16
#define AP_HC_COUNT             128 // 8 holds x 15 single triggers = 120. Max 128: hc_find_btn returns int8_t
#define AP_HOST_COUNT           8
#define AP_COLOUR_COUNT         8
#define AP_HC_HOLD_TERM_DEFAULT 0
#define AP_HC_CHORD_TERM_MS     50
#define AP_HC_UNUSED            0xFF
#define AP_CLICK_LOCK           0x7E5F // QK_USER keycode, the next one after AP_SCROLL_MODE in keymap.c
#define AP_CRUISE               0x7E60
#define AP_DBLCLK               0x7E61 // double left click
#define AP_TPLCLK               0x7E62 // triple left click
#define AP_COMBO_COUNT          28     // every pair of the 8 buttons

#define AP_HC_BTN_MASK        0x00FFU
#define AP_HC_KNOB_MASK       0x0F00U
#define AP_HC_KNOB_BIT(col)   (1U << (8 + (col))) // col 0..3: L↑, L↓, R↑, R↓
#define AP_HC_BALL_MASK       0xF000U
#define AP_HC_BALL_BIT(dir)   (1U << (12 + (dir))) // dir 0..3: Up, Down, Left, Right

enum { HC_MODE_LIVE = 0, HC_MODE_SMART = 1, HC_MODE_DEFERRED = 2 };
enum { HC_BALL_NONE = 0, HC_BALL_DRAG = 1 };

typedef struct {
    uint16_t tap, hold, double_tap, tap_hold, term;
} ap_td_t;
typedef struct {
    uint16_t trigger_mask; // bits 0..7 = physical buttons (never includes hold_btn or sub_mask), OR bit 8..11 = Knob L↑/L↓/R↑/R↓, OR bit 12..15 = Ball ↑/↓/←/→
    uint16_t out;          // output QMK keycode
    uint8_t  hold_btn;     // primary host col 0..7, or 0xFF = slot off
    uint8_t  sub_mask;     // bitmask of nested secondary host button(s) held after hold_btn (0 = top-level chord)
} ap_hc_t;
typedef struct {
    ap_td_t  td[AP_TD_COUNT];            // 160 B (off 0)
    uint16_t hc_hold_term;               //   2 B (off 160): Hold-Chord activation delay ms (0..500, default 0)
    uint16_t hc_unblock_ms;              //   2 B (off 162): Smart auto-unblock ms (0 = move only, 50..2000)
    uint8_t  colour[AP_COLOUR_COUNT][2]; //  16 B (off 164)
    uint8_t  hc_host[AP_HOST_COUNT];     //   8 B (off 180): bits 0..1 mode, bit 2 live_release, bits 3..4 ball_action, bit 5 ball_oneshot
    uint8_t  hc_move_thresh;             //   1 B (off 188): ball counts deadzone for Smart unblock / Deferred drag
    uint8_t  hc_reserved;                //   1 B (off 189): explicit 2-byte alignment pad
    ap_hc_t  hc[AP_HC_COUNT];            // 768 B (off 190, 128 * 6 B). Keep last: v20 grew it in place
} ap_dyn_t;                              // 958 B total
_Static_assert(sizeof(ap_hc_t) == 6, "hc slot layout");
_Static_assert(AP_HC_COUNT <= 128, "hc slot index is int8_t");
_Static_assert(sizeof(ap_dyn_t) == 958, "EEPROM layout changed: bump EECONFIG_USER_DATA_VERSION");
_Static_assert(offsetof(ap_dyn_t, hc_hold_term) % 2 == 0 && offsetof(ap_dyn_t, hc_unblock_ms) % 2 == 0 &&
               offsetof(ap_dyn_t, hc) % 2 == 0, "uint16 alignment");
_Static_assert(APLUS_DYN_OFFSET + sizeof(ap_dyn_t) <= EECONFIG_USER_DATA_SIZE, "dynamic block too big");

extern ap_dyn_t dyn;
void     dyn_defaults(void);
void     dyn_init(void);
void     dyn_grow(void);                                  // one-time v19 -> v20 storage move
bool     dyn_via_set(uint8_t id, uint8_t *d);
bool     dyn_via_get(uint8_t id, uint8_t *d);
bool     ap_hc_pre_process(uint16_t keycode, keyrecord_t *record);
void     ap_hc_task(void);
bool     ap_hc_motion_task(report_mouse_t *r);
uint16_t ap_hc_knob_lookup(uint8_t kcol, uint8_t *host_out);
void     ap_hc_knob_commit(uint8_t host_col, bool flash);
void     ap_hc_knob_fire(uint16_t kc);
void     ap_click_lock(void);                             // lock the held mouse buttons, or release every lock
bool     ap_click_unlock(uint8_t buttons);                // bit 0 = MB1; false if none of them was locked
bool     ap_click_locked(void);
bool     ap_hc_busy(void);                                // a chord, combo, tap dance, click lock or multi-click is active or undecided
bool     ap_cruise_stop(void);                            // keymap.c: true if cruise scroll was on
void     ap_count_save(void);                             // write unsaved chord counts to storage
void     ap_count_task(bool quiet);                       // saves them now and then

void     ap_multi_click(uint8_t n);                       // n left clicks, timed in the background
bool     ap_multi_click_cancel(void);                     // true if one was running

// Combos: two buttons pressed together. Stored right before the chord counter (config.h).
typedef struct {
    uint8_t  magic;
    uint8_t  term;                 // ms the two presses may be apart
    uint8_t  reserved[2];
    uint16_t out[AP_COMBO_COUNT];  // output keycode
    uint8_t  pair[AP_COMBO_COUNT]; // two button bits, 0 = slot off
} ap_combo_t;
_Static_assert(sizeof(ap_combo_t) == 88, "combo layout");

// Chord counter, in the last bytes of the 4 KB EEPROM (taken from the end of the macro space, see config.h).
typedef struct {
    uint8_t  magic, reserved[3];
    uint32_t since;                    // Unix time counting started, written by the configurator (0 = not set yet)
    uint8_t  changed[AP_HC_COUNT / 8]; // bit per slot: chord added or edited after that time
    uint16_t n[AP_HC_COUNT];           // times used, stops at 65535
} ap_count_t;
_Static_assert(sizeof(ap_count_t) == 280, "chord counter layout");
void     leds_refresh(void);                             // keymap.c
void     ap_wheel_notch(uint16_t kc);                     // keymap.c
bool     ap_td_custom(uint16_t kc, bool down, bool held); // keymap.c
bool     ap_os_exec(uint16_t kc, bool down);              // keymap.c: OS-aware keycodes
bool     ap_os_repeat_ok(uint16_t kc);                    // keymap.c: OS-aware keys valid for TD repeat
void     ap_hand_changed(void);                           // keymap.c: stops cruise scroll and restarts both knobs
void     ap_led_hc_flash(void);                           // keymap.c: hold-chord fired
typedef struct {
    uint16_t thresh;
    uint16_t speed_low;
    uint16_t speed_high;
    uint8_t  rate_min;
    uint8_t  rate_max;
    uint8_t  curve;
} ap_ball_rate_t;

void     ap_hc_drag_set(bool on);                         // keymap.c: Deferred ball drag scroll
void     ap_hc_ball_rate_cfg(ap_ball_rate_t *out);        // keymap.c: Hold-Chord ball repeat rate config
