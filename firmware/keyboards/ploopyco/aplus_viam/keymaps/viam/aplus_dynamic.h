#pragma once
#include <stdint.h>
#include <stdbool.h>

#define AP_TD_COUNT 16
#define AP_COMBO_COUNT 16
#define AP_KO_COUNT 8
#define AP_MBO_COUNT 8
#define AP_COLOUR_COUNT 16
#define AP_COMBO_GLOBAL 0xFF // layer value for "all layers" (combos, key overrides, mouse-button overrides)

typedef struct {
    uint16_t tap, hold, double_tap, tap_hold, term;
} ap_td_t;
typedef struct {
    uint8_t  mask;  // bit c = physical button col c (row 0, 0..7); needs >= 2 bits
    uint8_t  layer; // 0..7 = layer-specific, 0xFF = global (all layers)
    uint16_t out;   // output QMK keycode
} ap_combo_t;
typedef struct {
    uint16_t trigger;      // keycode that gets replaced, 0 = slot off
    uint16_t replacement;  // basic keycode (with mods) sent instead
    uint8_t  trigger_mods; // bit 0 Ctrl, 1 Shift, 2 Alt, 3 GUI (either side); all set bits must be held
    uint8_t  layer;        // 0..7 or 0xFF = global
} ap_ko_t;
typedef struct {
    uint8_t  hold_btn;     // row-0 col 0..7 held down (passes through), 0xFF = slot off
    uint8_t  trigger_mask; // row-0 cols pressed while hold_btn is down (never includes hold_btn)
    uint8_t  layer;        // 0..7 or 0xFF = global
    uint8_t  flags;        // reserved, 0
    uint16_t out;          // keycode sent instead of the trigger buttons
} ap_mbo_t;
typedef struct {
    ap_td_t    td[AP_TD_COUNT];
    ap_combo_t combo[AP_COMBO_COUNT];
    uint16_t   combo_term;
    // hue, sat: 0-7 layers, 8 flick active, 9 confirm blink, 10 right hand, 11 left hand,
    // 12 drag scroll, 13 sniper, 14 combo/override flash, 15 sensor recovery alert
    uint8_t    colour[AP_COLOUR_COUNT][2];
    ap_ko_t    ko[AP_KO_COUNT];
    ap_mbo_t   mbo[AP_MBO_COUNT];
} ap_dyn_t;
_Static_assert(sizeof(ap_ko_t) == 6 && sizeof(ap_mbo_t) == 6, "ko/mbo slot layout");
_Static_assert(sizeof(ap_dyn_t) == 354, "EEPROM layout changed: bump EECONFIG_USER_DATA_VERSION");
_Static_assert(APLUS_DYN_OFFSET + sizeof(ap_dyn_t) <= EECONFIG_USER_DATA_SIZE, "dynamic block too big");

extern ap_dyn_t dyn;
void dyn_defaults(void);
void dyn_init(void);
bool dyn_via_set(uint8_t id, uint8_t *d);
bool dyn_via_get(uint8_t id, uint8_t *d);
bool ap_combo_pre_process(keyrecord_t *record);
void ap_combo_task(void);
bool ap_ko_process(uint16_t keycode, keyrecord_t *record); // false = handled (trigger replaced)
void leds_refresh(void);                           // keymap.c
void ap_wheel_notch(uint16_t kc);                  // keymap.c
bool ap_td_custom(uint16_t kc, bool down, bool held); // keymap.c
bool ap_os_exec(uint16_t kc, bool down); // keymap.c: OS-aware keycodes
bool ap_os_ko_ok(uint16_t kc);           // keymap.c: OS-aware keys valid as KO replacement / TD repeat
uint16_t ap_tapping_term(void);                    // keymap.c
bool ap_combo_mirror(void);                        // keymap.c: combos/MBOs follow left-hand mirroring
void ap_led_combo_flash(void);                     // keymap.c: combo / override fired
