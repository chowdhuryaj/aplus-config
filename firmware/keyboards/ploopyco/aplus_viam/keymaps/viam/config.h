/* A+ viam keymap config. GPL-2.0-or-later, see users/viam/LICENSE-plodah. */
#pragma once
#include "common.h"

// plodah's settings block lives at offset 0; the A+ block at APLUS_EE_OFFSET.
#define EECONFIG_USER_DATA_SIZE 384
#define APLUS_EE_OFFSET 96
#define APLUS_DYN_OFFSET 128 // 16 tap dances + 16 physical combos + colours
// Bump on any EEPROM layout change: QMK then reads zeros, the A+ magic fails and defaults load.
#define EECONFIG_USER_DATA_VERSION 0xA7000005

#define TAPPING_TERM_PER_KEY
#define COMBO_TERM_PER_COMBO

#define PLOOPY_MSGESTURE_ENABLE
#define BETTER_DRAGSCROLL_TAPDANCE
#define BETTER_DRAGSCROLL_END_ON_KEYPRESS
#define COMBO_SHOULD_TRIGGER
#define BETTER_DRAGSCROLL_INVERT_V 1
#define BETTER_DRAGSCROLL_DIVISOR_H 1
#define BETTER_DRAGSCROLL_DIVISOR_V 1

#define POINTING_DEVICE_GESTURES_THRESHOLD 40
#define PMW_ROTATION_LIMIT 30 // fine tilt only: PMW3360 Angle_Tune is specced to ±30°
#define DYNAMIC_KEYMAP_LAYER_COUNT 8
