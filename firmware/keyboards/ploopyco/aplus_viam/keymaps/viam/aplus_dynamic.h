#pragma once
#include <stdint.h>
#include <stdbool.h>

#define AP_TD_COUNT 8
#define AP_COMBO_COUNT 8
#define AP_COMBO_KEYS 4

typedef struct {
    uint16_t tap, hold, double_tap, tap_hold, term;
} ap_td_t;
typedef struct {
    uint16_t keys[AP_COMBO_KEYS];
    uint16_t out;
} ap_combo_t;
typedef struct {
    ap_td_t    td[AP_TD_COUNT];
    ap_combo_t combo[AP_COMBO_COUNT];
    uint16_t   combo_term;
    uint8_t    colour[10][2]; // hue, sat: layers 0-7, flick, confirm blink
} ap_dyn_t;
_Static_assert(sizeof(ap_dyn_t) == 182, "EEPROM layout changed: bump EECONFIG_USER_DATA_VERSION");
_Static_assert(APLUS_DYN_OFFSET + sizeof(ap_dyn_t) <= EECONFIG_USER_DATA_SIZE, "tap dance/combo block too big");

extern ap_dyn_t dyn;
void dyn_defaults(void);
void dyn_init(void);
bool dyn_via_set(uint8_t id, uint8_t *d);
bool dyn_via_get(uint8_t id, uint8_t *d);
void leds_refresh(void);           // keymap.c
void ap_wheel_notch(uint16_t kc); // keymap.c
