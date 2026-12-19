#pragma once
#include "kc_aliases.h"

#define VIA_FIRMWARE_VERSION 3
#define VIA_INSECURE
#define PLOOPY_VIAMENUS
#define BETTER_DRAGSCROLL

// Default to 1 flat layer unless overridden
#if !defined(DYNAMIC_KEYMAP_LAYER_COUNT)
    #define DYNAMIC_KEYMAP_LAYER_COUNT 1
#endif // DYNAMIC_KEYMAP_LAYER_COUNT

#if defined(RGBLIGHT_ENABLE)
    #define RGBLIGHT_SLEEP
    #define RGBLIGHT_DEFAULT_MODE RGBLIGHT_MODE_STATIC_LIGHT
    #define RGBLIGHT_DEFAULT_HUE 123
    #define RGBLIGHT_DEFAULT_SAT 240
    #define RGBLIGHT_DEFAULT_VAL 127
    #define RGBLIGHT_DEFAULT_SPD 127
    #define RGBLIGHT_DEFAULT_ON true
    #define RGBLIGHT_TIMEOUT ( 10 * 60 * 1000 )
#endif // defined(RGBLIGHT_ENABLE)
