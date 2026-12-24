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

# v21: compile the Host OS, notch and OS-shortcut code straight out of keymap.c.
k=keyboards/ploopyco/aplus_viam/keymaps/viam/keymap.c
{
    sed -n '/^enum keymap_keycodes/,/^};/p; /^enum user_keycodes/,/^};/p; /^enum { AP_OS_AUTO/p' "$k"
    sed -n '/^static os_variant_t host_os/,/^static int16_t notch/p' "$k"
    sed -n '/^static bool host_mac/,/^bool process_record_aplus/p' "$k" | sed '$d'
    sed -n '/^static int32_t acc_v, acc_h;/p; /^static void drag_to_lines/,/^}/p' "$k"
} > "$tmp/host.inc"
cat > "$tmp/host.c" <<'C'
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef enum { OS_UNSURE, OS_LINUX, OS_WINDOWS, OS_MACOS, OS_IOS } os_variant_t;
typedef struct { int16_t h, v; } report_mouse_t;
static os_variant_t detected;
static os_variant_t detected_host_os(void) { return detected; }
static struct { uint8_t hires, host_os; bool drag_lines; } ap;
static struct { uint16_t task_switch_delay; } ploopyvia_config = {900};
#define POINTING_DEVICE_HIRES_SCROLL_MULTIPLIER 120
enum { QK_KB_0 = 0x7E00, QK_KB_7 = 0x7E07, QK_KB_28 = 0x7E1C, QK_KB_31 = 0x7E1F, QK_USER_0 = 0x7E40 };
enum { KC_A = 4, KC_C = 6, KC_Q = 20, KC_T = 23, KC_V = 25, KC_W = 26, KC_X = 27, KC_Y = 28, KC_Z = 29, KC_0 = 39,
       KC_BSPC = 42, KC_TAB, KC_MINS = 45, KC_EQL, KC_F4 = 61, KC_HOME = 74, KC_DEL = 76, KC_END, KC_RGHT = 79,
       KC_RIGHT = 79, KC_LEFT, KC_LALT = 226, KC_LGUI };
#define C(k) (0x0100 | (k))
#define S(k) (0x0200 | (k))
#define A(k) (0x0400 | (k))
#define G(k) (0x0800 | (k))
#define LCTL(k) C(k)
#define LCS(k) C(S(k))
#define LSA(k) S(A(k))
#define LSG(k) S(G(k))
#define LCA(k) C(A(k))
#define LCG(k) C(G(k))
#define MOD_BIT(k) ((k) == KC_LGUI ? 8 : 4)
static uint16_t sent;
static uint8_t mods;
static void tap_code16(uint16_t k) { sent = k; }
static void tap_code16_delay(uint16_t k, int ms) { (void)ms; sent = k; }
static void wait_ms(int ms) { (void)ms; }
static void register_code16(uint16_t k) { sent = k; }
static void unregister_code16(uint16_t k) { (void)k; }
static void register_mods(uint8_t m) { mods |= m; }
static void unregister_mods(uint8_t m) { mods &= ~m; }
static uint32_t timer_read32(void) { return 0; }
static uint32_t timer_elapsed32(uint32_t t) { (void)t; return 0; }
#include "host.inc"

static int drag(int units) {
    report_mouse_t r = {.v = units};
    drag_to_lines(&r);
    return r.v;
}
static uint16_t tap(uint16_t kc) {
    sent = 0;
    assert(ap_os_exec(kc, true));
    ap_os_exec(kc, false);
    return sent;
}
static void expect(os_variant_t os, int override, int hires, bool mac, int n) {
    detected = os; ap.host_os = override; ap.hires = hires; ap.drag_lines = true;
    assert(host_mac() == mac && notch() == n && host_hires() == (n == 120));
    acc_v = acc_h = 0;
    assert(drag(7) == (n == 120 ? 0 : 7)); // line-by-line batching only where a notch is 120 units
    app_release(); mods = 0;
    tap(OS_APP_NEXT);
    assert(mods == (mac ? MOD_BIT(KC_LGUI) : MOD_BIT(KC_LALT)));
    assert(tap(OS_COPY) == (mac ? G(KC_C) : C(KC_C)));
}
int main(void) {
    // Auto, wired: unchanged from v20.
    expect(OS_MACOS, AP_OS_AUTO, 0, true, 1);
    expect(OS_WINDOWS, AP_OS_AUTO, 0, false, 120);
    expect(OS_LINUX, AP_OS_AUTO, 0, false, 120);
    expect(OS_WINDOWS, AP_OS_AUTO, 1, false, 120);
    for (int os = OS_UNSURE; os <= OS_IOS; os++) {
        // Behind the adapter: Host OS = macOS wins whatever was detected, in every scroll mode.
        for (int hires = 0; hires <= 2; hires++) expect(os, AP_OS_MAC, hires, true, 1);
        assert(tap(OS_DESK_NEXT) == LCTL(KC_RIGHT) && tap(OS_DESK_PREV) == LCTL(KC_LEFT));
        // Never alone: 1-unit notches, shortcuts still follow detection.
        expect(os, AP_OS_AUTO, 2, os == OS_MACOS || os == OS_IOS, 1);
        // Windows / Linux keeps 120-unit notches, Never included.
        for (int hires = 0; hires <= 2; hires++) expect(os, AP_OS_PC, hires, false, 120);
        assert(tap(OS_DESK_NEXT) == (os == OS_LINUX ? LCA(KC_RIGHT) : LCG(KC_RIGHT)));
    }
    puts("v21 host OS and notch checks passed");
}
C
"${CC:-cc}" -I"$tmp" -std=c11 -Wall -Wextra -Werror -Wno-unused-function -Wno-sign-compare -fsanitize=undefined -fno-sanitize-recover=undefined "$tmp/host.c" -o "$tmp/host"
"$tmp/host"
