#pragma once
#include QMK_KEYBOARD_H
#if defined(BETTER_DRAGSCROLL)
    #include "better_dragscroll.h"
#endif

#ifndef PLOOPY_DPI_OPTIONS
    #define PLOOPY_DPI_OPTIONS { 600, 900, 1200, 1600, 2400 }
#endif

#ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
    #include "pmw_rotation.h"
#endif
#if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
    #include "dragscroll_straighten.h"
    #if !defined(DRAGSCROLL_STRAIGHTEN_SENSITIVITY)
        #define DRAGSCROLL_STRAIGHTEN_SENSITIVITY 0
    #endif
#endif

void keyboard_post_init_user_viamenus(void);
void ploopyvia_config_set_value(uint8_t *data);
void ploopyvia_config_get_value(uint8_t *data);
void ploopyvia_config_save(void);
void values_load(void);
void values_save(void);

// A+ (aplus_viam keymap): hooks the plodah code calls into.
void eeconfig_init_aplus(void);
void aplus_via_set(uint8_t id, uint8_t *data);
void aplus_via_get(uint8_t id, uint8_t *data);

enum via_ploopystuff_value {
    id_ploopystuff_dpi_activepreset = 1,
    id_ploopystuff_pointer_invert_h = 4,
    id_ploopystuff_pointer_invert_v = 5,
    id_ploopystuff_pointer_rotation_value = 6,
    id_ploopystuff_pointer_rotation_is_ccw = 7,
    id_ploopystuff_dragscroll_invert_h = 21,
    id_ploopystuff_dragscroll_invert_v = 22,
    id_ploopystuff_dragscroll_divisor_h = 23,
    id_ploopystuff_dragscroll_divisor_v = 24,
    id_ploopystuff_dragscroll_enable_end_on_keypress = 28,
    id_ploopystuff_dpi_presets = 31,
    id_ploopystuff_sniper_a_dpi = 41,
    id_ploopystuff_dragscroll_straighten_sensitivity = 51,
    id_ploopystuff_task_switch_delay = 88,
    id_ploopystuff_config_size = 232, // kept for detectCustom() / is_custom()
};

typedef struct PACKED {
    uint16_t dpi_presets[5]; // 10 bytes
    bool     pointer_invert_h;
    bool     pointer_invert_v;
    uint16_t sniper_a_dpi;   // 2 bytes
    bool     dragscroll_invert_h;
    bool     dragscroll_invert_v;
    uint8_t  dragscroll_divisor_h; // Value stored *4 to allow fraction in uint8
    uint8_t  dragscroll_divisor_v; // Value stored *4 to allow fraction in uint8
    bool     dragscroll_enable_end_on_keypress;
    #if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
        uint8_t dragscroll_straighten_sensitivity;
    #endif
    #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
        int8_t pointer_rotation_value;
        bool   pointer_rotation_is_ccw;
    #endif
    uint16_t task_switch_delay; // OS-aware Next/Prev app release delay (ms)
} via_ploopystuff_config;
via_ploopystuff_config ploopyvia_config;

static const via_ploopystuff_config ploopyvia_config_default = {
    .dpi_presets = PLOOPY_DPI_OPTIONS,
    .pointer_invert_h = false,
    .pointer_invert_v = false,
    .sniper_a_dpi = 100,
    #if defined(BETTER_DRAGSCROLL_INVERT_H)
        .dragscroll_invert_h = true,
    #else
        .dragscroll_invert_h = false,
    #endif
    #if defined(BETTER_DRAGSCROLL_INVERT_V)
        .dragscroll_invert_v = true,
    #else
        .dragscroll_invert_v = false,
    #endif
    #if 4 * BETTER_DRAGSCROLL_DIVISOR_H > 255
        .dragscroll_divisor_h = 255,
    #else
        .dragscroll_divisor_h = 4 * BETTER_DRAGSCROLL_DIVISOR_H,
    #endif
    #if 4 * BETTER_DRAGSCROLL_DIVISOR_V > 255
        .dragscroll_divisor_v = 255,
    #else
        .dragscroll_divisor_v = 4 * BETTER_DRAGSCROLL_DIVISOR_V,
    #endif
    #if defined(BETTER_DRAGSCROLL_END_ON_KEYPRESS)
        .dragscroll_enable_end_on_keypress = true,
    #else
        .dragscroll_enable_end_on_keypress = false,
    #endif
    #if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
        .dragscroll_straighten_sensitivity = DRAGSCROLL_STRAIGHTEN_SENSITIVITY,
    #endif
    #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
        .pointer_rotation_value = 0,
        .pointer_rotation_is_ccw = false,
    #endif
    .task_switch_delay = 900,
};

#if defined(PLOOPYVIA_DEBUG) && defined(CONSOLE_ENABLE)
#pragma message "PLOOPYVIA_DEBUG"
#    include <debug.h>
#    include <print.h>
#    define pv_dprintf(...)            \
        do {                           \
            dprintf("%s: ", __func__); \
            dprintf(__VA_ARGS__);      \
        } while (0)
#else
#    define pv_dprintf(...) \
        do {                \
        } while (0)
#endif

#if defined(PLOOPYVIA_DEBUG_VERBOSE) && defined(CONSOLE_ENABLE)
#pragma message "PLOOPYVIA_DEBUG_VERBOSE"
#    include <debug.h>
#    include <print.h>
#    define pvv_dprintf(...)            \
        do {                           \
            dprintf("%s: ", __func__); \
            dprintf(__VA_ARGS__);      \
        } while (0)
#else
#    define pvv_dprintf(...) \
        do {                \
        } while (0)
#endif
