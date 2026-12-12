#pragma once
#include <stdint.h>
#include <stdbool.h>

#define AP_TD_COUNT 16
#define AP_COMBO_COUNT 16
#define AP_COMBO_GLOBAL 0xFF

typedef struct {
    uint16_t tap, hold, double_tap, tap_hold, term;
} ap_td_t;
typedef struct {
    uint8_t  mask;  // bit c = physical button col c (row 0, 0..7); needs >= 2 bits
    uint8_t  layer; // 0..7 = layer-specific, 0xFF = global (all layers)
    uint16_t out;   // output QMK keycode
} ap_combo_t;
typedef struct {
    ap_td_t    td[AP_TD_COUNT];
    ap_combo_t combo[AP_COMBO_COUNT];
    uint16_t   combo_term;
    uint8_t    colour[10][2]; // hue, sat: layers 0-7, flick, confirm blink
} ap_dyn_t;
_Static_assert(sizeof(ap_dyn_t) == 246, "EEPROM layout changed: bump EECONFIG_USER_DATA_VERSION");
_Static_assert(APLUS_DYN_OFFSET + sizeof(ap_dyn_t) <= EECONFIG_USER_DATA_SIZE, "tap dance/combo block too big");

extern ap_dyn_t dyn;
void dyn_defaults(void);
void dyn_init(void);
bool dyn_via_set(uint8_t id, uint8_t *d);
bool dyn_via_get(uint8_t id, uint8_t *d);
bool ap_combo_pre_process(keyrecord_t *record);
void ap_combo_task(void);
void leds_refresh(void);           // keymap.c
void ap_wheel_notch(uint16_t kc); // keymap.c
