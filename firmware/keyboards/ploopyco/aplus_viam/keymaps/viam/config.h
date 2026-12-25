/* A+ viam keymap config. GPL-2.0-or-later, see users/viam/LICENSE-plodah. */
#pragma once
#include "common.h"

// plodah's settings block lives at offset 0 (24 B); A+ block at APLUS_EE_OFFSET (29 B, v21 adds Host OS); dynamic block at APLUS_DYN_OFFSET (958 B).
// v20 grew the hold-chords from 32 to 128 slots and moved the 32 B motion profiles from 446 to 1022 (dyn_grow). Other v14+ offsets are unchanged.
// 1056 B datablock + QMK core (~40 B) ends near 0x448; Via's keymap/macros follow it in the 4 KB RP2040 EEPROM.
#define EECONFIG_USER_DATA_SIZE 1056
#define APLUS_EE_OFFSET 32
#define APLUS_DYN_OFFSET 64 // tap dances, colours, 128 nested hold-chords incl. 4-way ball gestures (v15)
// Bump on any EEPROM layout change that ap_upgrade() does not migrate: QMK then reads zeros, the A+ magic fails and defaults load.
#define EECONFIG_USER_DATA_VERSION 0xA7000009

// v22: the last 376 bytes hold the combos (88 B) and the chord counter (288 B), so macros end earlier
// (2,967 -> 2,591 B). Nothing else moves.
// The counter leaves the very last byte at 0: v21 and older ignore every macro if it is not.
// v24: free-ball gesture settings take the last 22 bytes of v22's macro space (2,591 -> 2,569 B). Their own last
// byte stays 0 for the same reason: it is where v22 and v23 look.
#define AP_GESTURE_ADDR 3698
#define AP_COMBO_ADDR 3720
#define AP_COUNT_ADDR 3808
#define DYNAMIC_KEYMAP_EEPROM_MAX_ADDR (AP_GESTURE_ADDR - 1)

#define TAPPING_TERM_PER_KEY // per-slot timing for TD(1..16)

#define BETTER_DRAGSCROLL_TAPDANCE
#define BETTER_DRAGSCROLL_END_ON_KEYPRESS
#define BETTER_DRAGSCROLL_INVERT_V 1
#define BETTER_DRAGSCROLL_DIVISOR_H 1
#define BETTER_DRAGSCROLL_DIVISOR_V 1

#define PMW_ROTATION_LIMIT 30 // fine tilt only: PMW3360 Angle_Tune is specced to ±30°
#define DYNAMIC_KEYMAP_LAYER_COUNT 1
#undef RGBLIGHT_SLEEP // don't kill LEDs on macOS USB idle suspend
