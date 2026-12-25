// The parts of QMK that the storage code touches, for test_gestures_store.c. addresses.h comes from config.h.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "addresses.h"
#define STATIC_ASSERT _Static_assert
#define PACKED __attribute__((packed))
#define TOTAL_EEPROM_BYTE_COUNT 4096
#define VIA_ENABLE
#define VIA_EEPROM_CONFIG_END 1097
#define DYNAMIC_KEYMAP_LAYER_COUNT 1
#define MATRIX_ROWS 2
#define MATRIX_COLS 8
#define KC_NO 0
#define KC_TRNS 1
#define TAPPING_TERM 200
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
extern uint32_t ms;
#define timer_read32() ms
#define timer_elapsed32(t) (ms - (t))
typedef struct { int16_t x, y, h, v; uint8_t buttons; } report_mouse_t;
void     eeconfig_read_user_datablock(void *d, int at, size_t n);
void     eeconfig_update_user_datablock(const void *s, int at, size_t n);
void     eeprom_read_block(void *d, const void *at, size_t n);
void     eeprom_update_block(const void *s, void *at, size_t n);
uint8_t  eeprom_read_byte(const void *at);
void     eeprom_update_byte(void *at, uint8_t v);
uint32_t nvm_dynamic_keymap_macro_size(void);
void     nvm_dynamic_keymap_macro_read_buffer(uint32_t at, uint32_t n, uint8_t *d);
void     nvm_dynamic_keymap_macro_update_buffer(uint32_t at, uint32_t n, uint8_t *d);
void     nvm_dynamic_keymap_macro_reset(void);
#define dynamic_keymap_macro_get_buffer_size nvm_dynamic_keymap_macro_size
#define dynamic_keymap_macro_get_buffer nvm_dynamic_keymap_macro_read_buffer
#define dynamic_keymap_macro_set_buffer nvm_dynamic_keymap_macro_update_buffer
#define dynamic_keymap_macro_get_count() 16
// Tap dances are loaded with the rest but not run here
typedef struct { int count; } tap_dance_state_t;
typedef struct { int event; } keyrecord_t;
typedef struct { struct { void *a, *b, *c, *d; } fn; void *user_data; } tap_dance_action_t;
