#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define AP_TD_COUNT     16
#define AP_COMBO_COUNT  16
#define AP_HC_COUNT     24
#define AP_HOST_COUNT   8
#define AP_COLOUR_COUNT 16
#define AP_COMBO_GLOBAL 0xFF // layer value for "all layers" (combos and hold-chords)
#define AP_HC_UNUSED    0xFF

#define AP_HC_BTN_MASK      0x00FFU
#define AP_HC_KNOB_MASK     0x0F00U
#define AP_HC_KNOB_BIT(col) (1U << (8 + (col))) // col 0..3: L↑, L↓, R↑, R↓

enum { HC_MODE_LIVE = 0, HC_MODE_SMART = 1, HC_MODE_DEFERRED = 2 };
enum { HC_BALL_NONE = 0, HC_BALL_DRAG = 1, HC_BALL_FLICK = 2 };

typedef struct {
    uint16_t tap, hold, double_tap, tap_hold, term;
} ap_td_t;
typedef struct {
    uint8_t  mask;  // bit c = physical button col c (row 0, 0..7); needs >= 2 bits
    uint8_t  layer; // 0..7 = layer-specific, 0xFF = global (all layers)
    uint16_t out;   // output QMK keycode
} ap_combo_t;
typedef struct {
    uint16_t trigger_mask; // bits 0..7 = physical buttons (never includes hold_btn), OR single bit 8..11 = Knob L↑/L↓/R↑/R↓
    uint16_t out;          // output QMK keycode
    uint8_t  hold_btn;     // row-0 col 0..7, or 0xFF = slot off
    uint8_t  layer;        // 0..7 or 0xFF = global
} ap_hc_t;
typedef struct {
    ap_td_t    td[AP_TD_COUNT];            // 160 B (off 0)
    ap_combo_t combo[AP_COMBO_COUNT];      //  64 B (off 160)
    uint16_t   combo_term;                 //   2 B (off 224)
    uint16_t   hc_unblock_ms;              //   2 B (off 226): Smart auto-unblock ms (0 = move only, 50..2000)
    uint8_t    colour[AP_COLOUR_COUNT][2]; //  32 B (off 228)
    uint8_t    hc_host[AP_HOST_COUNT];     //   8 B (off 260): bits 0..1 mode, bit 2 live_release, bits 3..4 ball_action
    uint8_t    hc_move_thresh;             //   1 B (off 268): ball counts deadzone for Smart unblock / Deferred ball action
    uint8_t    hc_reserved;                //   1 B (off 269): explicit 2-byte alignment pad
    ap_hc_t    hc[AP_HC_COUNT];            // 144 B (off 270)
} ap_dyn_t;                                // 414 B total
_Static_assert(sizeof(ap_hc_t) == 6, "hc slot layout");
_Static_assert(sizeof(ap_dyn_t) == 414, "EEPROM layout changed: bump EECONFIG_USER_DATA_VERSION");
_Static_assert(offsetof(ap_dyn_t, hc_unblock_ms) % 2 == 0 && offsetof(ap_dyn_t, hc) % 2 == 0, "uint16 alignment");
_Static_assert(APLUS_DYN_OFFSET + sizeof(ap_dyn_t) <= EECONFIG_USER_DATA_SIZE, "dynamic block too big");

extern ap_dyn_t dyn;
void     dyn_defaults(void);
void     dyn_init(void);
bool     dyn_via_set(uint8_t id, uint8_t *d);
bool     dyn_via_get(uint8_t id, uint8_t *d);
bool     ap_combo_pre_process(keyrecord_t *record);
void     ap_combo_task(void);
bool     ap_hc_motion_task(report_mouse_t *r);
uint16_t ap_hc_knob_lookup(uint8_t kcol, uint8_t *host_out);
void     ap_hc_knob_commit(uint8_t host_col, bool flash);
void     ap_hc_knob_fire(uint16_t kc);
void     leds_refresh(void);                           // keymap.c
void     ap_wheel_notch(uint16_t kc);                  // keymap.c
bool     ap_td_custom(uint16_t kc, bool down, bool held); // keymap.c
bool     ap_os_exec(uint16_t kc, bool down);           // keymap.c: OS-aware keycodes
bool     ap_os_repeat_ok(uint16_t kc);                 // keymap.c: OS-aware keys valid for TD repeat
uint16_t ap_tapping_term(void);                        // keymap.c
bool     ap_combo_mirror(void);                        // keymap.c: combos/hold-chords follow left-hand mirroring
void     ap_led_combo_flash(void);                     // keymap.c: combo / hold-chord fired
void     ap_hc_drag_set(bool on);                      // keymap.c: Deferred ball drag scroll
void     ap_hc_flick_led(bool on);                     // keymap.c: Deferred ball flick LED
void     ap_hc_flick_fire_vec(int32_t x, int32_t y);   // keymap.c: Deferred ball flick fire
uint16_t ap_flick_threshold(void);                     // keymap.c: flick distance threshold
