// Storage through v22 -> v24 -> v22. Built twice, from the v22 and the current sources, on one 4 KB EEPROM image file.
// store.inc and QMK's nvm_dynamic_keymap.c are the real code (test_gestures.sh cuts them out).
// Usage: <program> <image> <command>...
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store_shim.h"
uint8_t  ee[4096];
uint32_t ms = 5000;
#define USER 37      // user block, 1056 bytes, then 4 bytes of VIA
#define KEYMAP 1097  // 32 bytes
#define MACROS 1129
void eeconfig_read_user_datablock(void *d, int at, size_t n) { assert(at + n <= 1056); memcpy(d, ee + USER + at, n); }
void eeconfig_update_user_datablock(const void *s, int at, size_t n) { assert(at + n <= 1056); memcpy(ee + USER + at, s, n); }
void eeprom_read_block(void *d, const void *at, size_t n) { memcpy(d, ee + (uintptr_t)at, n); }
void eeprom_update_block(const void *s, void *at, size_t n) { assert((uintptr_t)at + n < sizeof ee); memcpy(ee + (uintptr_t)at, s, n); }
uint8_t eeprom_read_byte(const void *at) { return ee[(uintptr_t)at]; }
void eeprom_update_byte(void *at, uint8_t v) { ee[(uintptr_t)at] = v; }
void ap_motion_changed(void) {}
#include "store.inc"

static uint32_t rs = 7;
static int rnd(int n) {
    rs = rs * 1664525u + 1013904223u;
    return (rs >> 8) % n;
}
static int size(void) { return nvm_dynamic_keymap_macro_size(); }
// A VIA write: up to two index bytes (-1 = none), then the value in one or two bytes
static void write_via(uint8_t id, int a, int b, int v, int bytes) {
    uint8_t d[8] = {0};
    int     i = 0;
    if (a >= 0) d[i++] = a;
    if (b >= 0) d[i++] = b;
    if (bytes == 2) d[i++] = v >> 8;
    d[i] = v;
    assert(dyn_via_set(id, d));
}

static void fill(int macro_bytes) {
    for (int i = 0; i < 4096; i++) ee[i] = rnd(256); // whatever was there before
    ap = (aplus_config_t){.magic = APLUS_MAGIC, .cfg_rev = APLUS_CFG_REV, .div_v = 3, .div_h = 2, .lowres_tick = 120, .key_tick = 200,
                          .mac_scroll_pace = 20, .led_brightness = 3, .drag_lines = true, .ball_thresh = 44, .ball_rate_min = 4, .ball_rate_max = 30,
                          .ball_speed_low = 200, .ball_speed_high = 2000, .ball_rate_curve = 12, .host_os = 1, .cruise_limit = 2};
    ap_save();
    dyn_defaults();
    motion_init(true);
    hc_count = (ap_count_t){.magic = COUNT_MAGIC, .since = 1798000000};
    for (int i = 0; i < 16; i++) for (int f = 0; f < 4; f++) write_via(140, i, f, 4 + rnd(200), 2);
    for (int i = 0; i < 56; i++) { // Hold-Chords
        write_via(151, i, 0, rnd(8), 1);
        write_via(151, i, 4, i % 9 ? 0 : 1 << rnd(8), 1);
        write_via(151, i, 1, i % 3 ? 1 << rnd(8) : 1 << (8 + rnd(8)), 2);
        write_via(151, i, 3, 4 + rnd(0x7E00), 2);
    }
    for (int i = 0; i < 8; i++) write_via(152, i, -1, rnd(64), 1);
    for (int i = 0; i < 12; i++) { // combos
        write_via(169, i, 0, 3 << (i % 7), 1);
        write_via(169, i, 1, 4 + rnd(200), 2);
    }
    for (int i = 0; i < AP_HC_COUNT; i++) hc_count.n[i] = rnd(65536);
    hc_count_dirty = true;
    ap_count_save();
    for (int s = 0; s < 2; s++) {
        uint8_t p[29] = {2, s, 10 + s, 20, 33, 16, 30, 65, 2, 16, 65, 2, 35, 20, 90, 100};
        motion_via(164, p, true);
    }
    // 16 made-up macros, macro_bytes long with their end marks. The rest of the space keeps its junk, except for the
    // last byte: with anything but 0 there, v22 would have ignored the macros all along.
    for (int i = 0; i < macro_bytes; i++) ee[MACROS + i] = 'a' + rnd(26);
    for (int i = 1; i <= 16; i++) ee[MACROS + macro_bytes * i / 16 - 1] = 0;
    ee[MACROS + size() - 1] = 0;
}

static void boot(void) { // the loads in keyboard_post_init_aplus, in order
    eeconfig_read_user_datablock(&ap, APLUS_EE_OFFSET, sizeof(ap));
    assert(ap.magic == APLUS_MAGIC);
    if (ap.cfg_rev != APLUS_CFG_REV) {
        ap_upgrade();
        ap_save();
    }
    dyn_init();
#ifdef AP_GESTURE_ADDR
    gesture_load();
#endif
    motion_init(false);
}

// Another build date: QMK clears the keymap and the macros at the first start, and flash.py writes them back.
static void new_date(void) {
    static uint8_t keep[4096];
    memcpy(keep, ee, sizeof ee);
    nvm_dynamic_keymap_macro_reset();
    int n = 0;
    for (int m = 0; m < 16; n++) m += !keep[MACROS + n];
    assert(n <= size()); // flash.py refuses otherwise, and says how many bytes they need
    nvm_dynamic_keymap_macro_update_buffer(0, n, keep + MACROS);
}

static void hex(const char *what, const void *p, size_t n) {
    printf("%s ", what);
    for (size_t i = 0; i < n; i++) printf("%02x", ((const uint8_t *)p)[i]);
    puts("");
}
static void dump(void) {
    hex("shared", ee + USER, 24);
    hex("settings", &ap, sizeof ap);
    hex("dances, colours, chords", &dyn, sizeof dyn);
    hex("combos", &combo, sizeof combo);
    hex("counts", &hc_count, sizeof hc_count);
    for (int s = 0; s < 2; s++) for (int f = 0; f < 14; f++) {
        uint8_t d[3] = {s, f};
        motion_via(163, d, false);
        printf("motion %d %d %d\n", s, f, d[2]);
    }
    hex("keymap", ee + KEYMAP, 32);
    // Macros as QMK plays them: none at all unless the last byte of the space is 0
    uint8_t b;
    nvm_dynamic_keymap_macro_read_buffer(size() - 1, 1, &b);
    if (b) puts("macros ignored");
    for (int i = 0, m = 0; !b && m < 16 && i < size(); i++) {
        uint8_t c;
        nvm_dynamic_keymap_macro_read_buffer(i, 1, &c);
        if (c) putchar(c);
        else printf(" <- macro %d\n", m++);
    }
}

#ifdef AP_GESTURE_ADDR
static void gestures_on(void) {
    uint8_t one[1] = {1};
    for (int g = 0; g < BG_COUNT; g++) {
        uint8_t key[4] = {g, 1, 0x7E, 0x40 + g}, on[3] = {g, 0, 1};
        assert(gesture_via(171, key, true) && gesture_via(171, on, true));
    }
    gesture_via(172, one, true);
    gesture_via(173, one, true);
}
static void gestures_are(int on) {
    assert(gest.on == (on ? 0xFF : 0) && gest.scroll == on && gest.practice == on && gest.key[7] == (on ? 0x7E47 : 0));
}
#endif

int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb");
    if (f) {
        size_t n = fread(ee, 1, sizeof ee, f); // 0 = a new image, about to be filled
        assert(!n || n == sizeof ee);
        fclose(f);
    }
    for (int i = 2; i < argc; i++) {
        const char *c = argv[i];
        if (!strcmp(c, "fill")) fill(atoi(argv[++i]));
        else if (!strcmp(c, "boot")) boot();
        else if (!strcmp(c, "dump")) dump();
        else if (!strcmp(c, "size")) printf("%d\n", size());
        else if (!strcmp(c, "new-date")) new_date();
#ifdef AP_GESTURE_ADDR
        else if (!strcmp(c, "gestures-on")) gestures_on();
        else if (!strcmp(c, "gestures-are")) gestures_are(atoi(argv[++i]));
#endif
        else abort();
    }
    f = fopen(argv[1], "wb");
    assert(f && fwrite(ee, 1, sizeof ee, f) == sizeof ee && !fclose(f));
}
