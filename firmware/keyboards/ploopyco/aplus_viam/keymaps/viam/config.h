/* A+ viam keymap config. GPL-2.0-or-later, see users/viam/LICENSE-plodah. */
#pragma once
#include "common.h"

// plodah's settings block lives at offset 0 (24 B); A+ block at APLUS_EE_OFFSET (19 B); dynamic block at APLUS_DYN_OFFSET (398 B).
// 480 B datablock + QMK core (~40 B) ends near 0x208; Via's keymap/macros follow it in the 4 KB RP2040 EEPROM.
#define EECONFIG_USER_DATA_SIZE 480
#define APLUS_EE_OFFSET 32
#define APLUS_DYN_OFFSET 64 // tap dances, combos, colours, hold-chords
// Bump on any EEPROM layout change: QMK then reads zeros, the A+ magic fails and defaults load.
#define EECONFIG_USER_DATA_VERSION 0xA7000008

#define TAPPING_TERM_PER_KEY // per-slot timing for TD(1..16)

#define BETTER_DRAGSCROLL_TAPDANCE
#define BETTER_DRAGSCROLL_END_ON_KEYPRESS
#define BETTER_DRAGSCROLL_INVERT_V 1
#define BETTER_DRAGSCROLL_DIVISOR_H 1
#define BETTER_DRAGSCROLL_DIVISOR_V 1

#define PMW_ROTATION_LIMIT 30 // fine tilt only: PMW3360 Angle_Tune is specced to ±30°
#define DYNAMIC_KEYMAP_LAYER_COUNT 1
#undef RGBLIGHT_SLEEP // don't kill LEDs on macOS USB idle suspend
