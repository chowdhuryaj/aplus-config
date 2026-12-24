#!/bin/sh
# Run v17 on host with simulated timing, EEPROM and the pinned Straighten module.
set -eu
cd "$(dirname "$0")"
qmk=${1:-../../aplus-qmk}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp users/viam/better_dragscroll.[ch] users/viam/aplus_motion.h keyboards/ploopyco/aplus_viam/keymaps/viam/aplus_motion.c "$tmp/"
cp "$qmk"/modules/plodah/dragscroll_straighten/*.[ch] "$tmp/"
cat > "$tmp/shim.h" <<'SHIM'
#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define QMK_KEYBOARD_H "shim.h"
#define QMK_MCU_RP2040
#define VIA_ENABLE
#define PLOOPY_VIAMENUS
#define BETTER_DRAGSCROLL
#define COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE
#define dprintf(...)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define EECONFIG_USER_DATA_SIZE 1056
typedef struct { int16_t x,y,h,v; } report_mouse_t;
static uint32_t now=500, writes;
static uint16_t timer_read(void){return now;}
static uint16_t timer_elapsed(uint16_t p){return now-p;}
static uint32_t timer_read32(void){return now;}
static uint32_t timer_elapsed32(uint32_t p){return now-p;}
static uint8_t ee[1056];
static void eeconfig_read_user_datablock(void *dst,int pos,size_t n){memcpy(dst,ee+pos,n);}
static void eeconfig_update_user_datablock(void *src,int pos,size_t n){memcpy(ee+pos,src,n);writes++;}
static int16_t notch=1;
int16_t ap_scroll_notch(void){return notch;}
SHIM
cat > "$tmp/ploopy_via.h" <<'SHIM'
struct {int pointer_invert_h,pointer_invert_v,dragscroll_enable_end_on_keypress,dragscroll_straighten_sensitivity,dragscroll_divisor_h,dragscroll_divisor_v,dragscroll_invert_h,dragscroll_invert_v;} ploopyvia_config={0,0,0,60,32,32,0,0};
SHIM
"${CC:-cc}" -I"$tmp" -std=c11 -Wall -Wextra -Werror -Wno-unused-function -fsanitize=undefined -fno-sanitize-recover=undefined test_motion.c -o "$tmp/check"
"$tmp/check"
