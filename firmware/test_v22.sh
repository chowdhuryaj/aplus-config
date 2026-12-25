#!/bin/sh
# v22 and v23: click lock, cruise scroll, chord counter, combos, multi-clicks, hand switches, sleep and reboot. Runs the real Hold-Chord, tap dance, drag scroll, knob and storage
# code against a small model of QMK's key and mouse-report path.
set -eu
cd "$(dirname "$0")"
src=keyboards/ploopyco/aplus_viam/keymaps/viam
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static int16_t hc_sat16/,/^}/p; /^static uint16_t td_active/,/^static tap_dance_action_t td_actions/p; /^uint16_t combo_count/,/^\/\* ---- Storage/p' "$src/aplus_dynamic.c" |
    sed '/^static tap_dance_action_t td_actions/d' > "$tmp/hosts.inc"
{
    sed -n '/^enum {$/,/^};/p' "$src/aplus_dynamic.c" | sed '/^};/q'
    sed -n '/^\/\* Chord counter storage/,/^static void dyn_save/p; /^static void dyn_sanitize/,/^}/p; /^static int8_t hc_field/,/^}/p; /^bool dyn_via_set/,/^}/p' "$src/aplus_dynamic.c" |
        sed '/^static void dyn_save/d'
} > "$tmp/store.inc"
k=$src/keymap.c
{
    sed -n '/^enum { AP_OS_AUTO/p; /^#define CRUISE_LIMIT_DEFAULT/p' "$k"
    sed -n '/^static os_variant_t host_os/,/^static int16_t notch/p' "$k"
    sed -n '/^#define WHEEL_POLL_MS/,/^static uint32_t last_read/p; /^static bool is_wheel_kc/p; /^static void add_scroll(.*{$/,/^}/p' "$k"
    sed -n '/^\/\* ---------- Cruise scroll/,/^static void wheel_task/p' "$k" | sed '$d'
    sed -n '/^static void wheel_task/,/^}/p; /^static int32_t acc_v, acc_h;/p; /^void ap_clear_drag_lines/,/^}/p; /^static void drag_to_lines/,/^}/p; /^report_mouse_t pointing_device_task_aplus/,/^}/p' "$k"
    sed -n '/^static void click_lock_usb_task/,/^}/p; /^bool shutdown_user/,/^}/p' "$k"
} > "$tmp/keymap.inc"
cp users/viam/better_dragscroll.[ch] users/viam/aplus_motion.h "$tmp/"
sed -n '/static bool dragscrolltd_was_on/,/#endif/p' users/viam/tapdance.c | sed '$d' > "$tmp/td0.inc"
: > "$tmp/shim.h"
echo 'static struct {int pointer_invert_h,pointer_invert_v,dragscroll_enable_end_on_keypress,dragscroll_divisor_h,dragscroll_divisor_v,dragscroll_invert_h,dragscroll_invert_v,task_switch_delay;} ploopyvia_config={0,0,1,32,32,0,0,900};' > "$tmp/ploopy_via.h"
cat > "$tmp/test.c" <<'C'
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {int16_t x,y,h,v; uint8_t buttons;} report_mouse_t;
typedef struct {int col,row;} pos;
typedef struct {struct {pos key; int type; uint16_t time; bool pressed;} event; uint16_t keycode; struct {uint8_t count;} tap;} keyrecord_t;
typedef struct {bool pressed,finished; int count;} tap_dance_state_t;
#define APLUS_DYN_OFFSET 64
#define EECONFIG_USER_DATA_SIZE 1056
#include "aplus_dynamic.h"
ap_dyn_t dyn;
enum {KEY_EVENT, KC_NO=0, KC_TRNS=1, KC_A=4, KC_MUTE=0xA8, KC_VOLD=0xAA, KC_VOLU=0xA9, MS_BTN1=0xD1, MS_BTN2, MS_BTN3, MS_BTN4, MS_BTN5, MS_WHLU=0xD9, MS_WHLD, MS_WHLL, MS_WHLR,
      QK_MACRO_0=0x7700, QK_MACRO_15=0x770F, QK_BOOTLOADER=0x7C00, QK_REBOOT, QK_CLEAR_EEPROM=0x7C03};
#define TD(i) (0x5700+(i))
#define QK_TAP_DANCE_GET_INDEX(k) ((k)&255)
#define IS_TD(k) ((k)>=TD(0) && (k)<=TD(AP_TD_COUNT))
#define IS_QK_BASIC(k) ((k)<0x100)
#define IS_QK_MODS(k) ((k)>=0x100 && (k)<0x2000)
#define IS_QK_KB(k) ((k)>=0x7E00 && (k)<0x7E20)
#define IS_QK_MACRO(k) ((k)>=0x7700 && (k)<0x7780)
#define IS_QK_ONE_SHOT_MOD(k) false
#define IS_QK_SWAP_HANDS(k) false
#define IS_MOUSEKEY_BUTTON(k) ((k)>=MS_BTN1 && (k)<=MS_BTN1+7)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MAKE_COMBOEVENT(down) {.pressed=(down),.type=1}
#define pgm_read_byte(p) (*(p))
static uint32_t ms=1000;
#define timer_read() ((uint16_t)ms)
#define timer_read32() ms
#define timer_elapsed(t) ((uint16_t)(ms-(t)))
#define timer_elapsed32(t) (ms-(t))
static uint8_t row0;
static bool swapped, mirror=true;
#define matrix_get_row(r) row0
#define is_swap_hands_on() swapped
const pos hand_swap_config[1][8]={{{5,0},{4,0},{3,0},{2,0},{1,0},{0,0},{7,0},{6,0}}};
bool ap_hc_mirror(void){return mirror;}
void ap_led_hc_flash(void){}
void ap_hc_drag_set(bool on){(void)on;}
void ap_hc_ball_rate_cfg(ap_ball_rate_t *c){*c=(ap_ball_rate_t){.thresh=40,.speed_low=200,.speed_high=2000,.curve=10};}
bool ap_os_repeat_ok(uint16_t k){(void)k; return false;}
void ap_wheel_notch(uint16_t k){(void)k;}
static void ap_cruise_toggle(void);
bool ap_td_custom(uint16_t kc,bool down,bool held){
    (void)held;
    if(kc==AP_CLICK_LOCK){if(down) ap_click_lock(); return true;}
    if(kc==AP_CRUISE){if(down) ap_cruise_toggle(); return true;}
    if(kc==AP_DBLCLK||kc==AP_TPLCLK){if(down) ap_multi_click(kc==AP_DBLCLK?2:3); return true;}
    return false;
}
static void process_record_kb(uint16_t k,keyrecord_t *r){(void)k;(void)r;}
static void process_quantum(uint16_t k,keyrecord_t *r){(void)k;(void)r;}
static void process_record_handler(keyrecord_t *r){(void)r;}
static void dynamic_keymap_macro_send(int i){(void)i;}

/* Mouse report path as in QMK's action.c, mousekey.c and pointing_device.c. */
enum {USB_SUSPENDED, USB_ACTIVE};
static struct {int state;} USB_DRIVER={USB_ACTIVE};
static uint8_t host, mk; // host = buttons the computer sees, mk = mousekey's own copy
static int downs[8];     // presses the computer saw, per button
static report_mouse_t report, old;
static long px, py, sh, sv;             // pointer movement and scrolling the computer saw
static uint32_t edge_t[64]; // left button changes the computer saw
static int edges;
static int notches, biggest;            // reports with vertical scroll, and the largest one
static uint32_t notch_t[4096];
static void host_mouse_send(report_mouse_t *r){
    if(USB_DRIVER.state!=USB_ACTIVE) return;
    for(int i=0;i<8;i++) if((r->buttons & ~host)>>i&1) downs[i]++;
    if((r->buttons^host)&1&&edges<64) edge_t[edges++]=ms;
    host=r->buttons;
    px+=r->x; py+=r->y; sh+=r->h;
    if(r->v){sv+=r->v; if(notches<4096) notch_t[notches]=ms; notches++; if(abs(r->v)>biggest) biggest=abs(r->v);}
}
static report_mouse_t pointing_device_get_report(void){return report;}
static void pointing_device_set_report(report_mouse_t r){report=r;}
static void pointing_device_send(void){
    if(report.buttons!=old.buttons||report.x||report.y||report.v||report.h) host_mouse_send(&report);
    report.x=report.y=report.v=report.h=0;
    old=report;
}
static uint8_t pointing_device_handle_buttons(uint8_t b,bool on,int i){return on ? b|1<<i : b&~(1<<i);}
static void mousekey_on(uint8_t k){mk|=1<<(k-MS_BTN1);}
static void mousekey_off(uint8_t k){mk&=~(1<<(k-MS_BTN1));}
void pointing_device_keycode_handler(uint16_t kc,bool pressed);
static int other; // non-mouse key presses sent
static int pressed[256]; // the same per key
static bool keydown[256];
static bool hostkey[256]; // keys the computer sees: nothing arrives while USB sleeps
static int keyboard_report;
static void host_keyboard_send(int r){(void)r; memcpy(hostkey,keydown,sizeof hostkey);}
static void key_code(uint16_t k,bool on){
    k&=0xFF;
    if(IS_MOUSEKEY_BUTTON(k)){
        if(on) mousekey_on(k); else mousekey_off(k);
        pointing_device_keycode_handler(k,on);
    } else {
        keydown[k]=on;
        if(USB_DRIVER.state==USB_ACTIVE) host_keyboard_send(0);
        if(on){other++; pressed[k]++;}
    }
}
static void register_code(uint16_t k){key_code(k,true);}
static void unregister_code(uint16_t k){key_code(k,false);}
#define register_code16 register_code
#define unregister_code16 unregister_code
#define tap_code16(k) (register_code(k),unregister_code(k))
static void wait_ms(int n){ms+=n;}
void action_tapping_process(keyrecord_t r);
tap_dance_state_t *tap_dance_get_state(int i);
bool preprocess_tap_dance(uint16_t kc,keyrecord_t *r);
static uint16_t keys[8];
#define keypos_t pos
static uint16_t keymap_key_to_keycode(int l,pos p){(void)l; return keys[p.col];}
#include "hosts.inc"

/* Storage: 4 KB EEPROM, with write counting for flash wear. */
#define AP_COMBO_ADDR 3720 // config.h
#define AP_COUNT_ADDR 3808
#define TOTAL_EEPROM_BYTE_COUNT 4096
static uint8_t ee[4096];
static int ee_bytes;
static void eeprom_read_block(void *d,const void *at,size_t n){memcpy(d,ee+(uintptr_t)at,n);}
static void eeprom_update_block(const void *s,void *at,size_t n){
    assert((uintptr_t)at>=AP_COMBO_ADDR && (uintptr_t)at+n<sizeof ee);
    if(memcmp(ee+(uintptr_t)at,s,n)){memcpy(ee+(uintptr_t)at,s,n); ee_bytes+=n;}
}
static void eeconfig_update_user_datablock(const void *s,int at,size_t n){(void)s;(void)at;(void)n;}
void leds_refresh(void){}
#include "store.inc"

/* Drag scroll, knobs and cruise scroll. */
#define QMK_KEYBOARD_H "shim.h"
#define BETTER_DRAGSCROLL
#define VIA_ENABLE
#define PLOOPY_VIAMENUS
#define dprintf(...)
#define ARRAY_SIZE(a) (sizeof(a)/sizeof((a)[0]))
#define TMAG5273_MAX_SENSOR_VALUE 5760
#define TMAG5273_D0_I2C_ADDRESS 0
#define TMAG5273_D1_I2C_ADDRESS 1
#define POINTING_DEVICE_HIRES_SCROLL_MULTIPLIER 120
#define matrix_is_on(r,c) (row0>>(c)&1)
typedef enum {OS_UNSURE,OS_LINUX,OS_WINDOWS,OS_MACOS,OS_IOS} os_variant_t;
static os_variant_t os=OS_MACOS;
static os_variant_t detected_host_os(void){return os;}
static struct {uint8_t hires,host_os,div_v,div_h,mac_scroll_pace,ds_timeout,cruise_limit; uint16_t lowres_tick,key_tick; bool invert_l,invert_r,drag_lines;} ap;
static int blinks;
static void blink(int n){(void)n; blinks++;}
static uint8_t app_mod, app_down;
static uint32_t app_t, ap_activity;
static void app_release(void){}
static report_mouse_t wheel_pending;
static uint16_t angle[2]; // knob positions, 5760 = one turn
static uint16_t tmag5273_get_angle(uint8_t a){return angle[a];}
static int16_t calculate_wheel_delta(uint16_t a,uint16_t b){int d=a-b; return d>2880?d-5760:d<-2880?d+5760:d;}
static uint32_t ap_scroll_t;
static uint16_t virtual_keycode(uint8_t row,uint8_t col){(void)row; return (uint16_t[]){MS_WHLU,MS_WHLD,KC_VOLD,KC_VOLU}[col];}
static void tap_virtual(uint8_t row,uint8_t col){(void)row;(void)col; other++;}
int32_t motion_knob(int32_t delta,uint32_t elapsed,int32_t *f){(void)elapsed;(void)f; return delta;}
void motion_reset_drag(void){}
uint8_t motion_drag(report_mouse_t *r){(void)r; return 0;}
bool motion_adaptive_axis(void){return false;}
int16_t ap_scroll_notch(void);
static int16_t sat16(int32_t v){return MIN(MAX(v,INT16_MIN),INT16_MAX);}
#include "better_dragscroll.c"
#include "td0.inc"
static int release_after=-1; // ms until bottom left is let go while the firmware waits to reboot
static void matrix_scan(void){if(release_after>=0&&!release_after--) row0&=~1;}
#include "keymap.inc"
int16_t ap_scroll_notch(void){return notch();}

/* Tap dance engine, following QMK's process_tap_dance.c. */
static tap_dance_state_t dance[AP_TD_COUNT+1];
static int active=-1; // dance waiting for its tapping term
static uint32_t tapped;
tap_dance_state_t *tap_dance_get_state(int i){return dance[i].count?&dance[i]:NULL;}
static void dance_reset(int i){
    if(i) td_reset(&dance[i],(void*)(uintptr_t)(i-1)); else dragscrolltd_rst(&dance[0],NULL);
    dance[i]=(tap_dance_state_t){0};
}
static void dance_finish(int i){
    if(!dance[i].finished){
        dance[i].finished=true;
        if(i) td_finished(&dance[i],(void*)(uintptr_t)(i-1)); else dragscrolltd_fin(&dance[0],NULL);
    }
    active=-1;
    if(!dance[i].pressed) dance_reset(i);
}
bool preprocess_tap_dance(uint16_t kc,keyrecord_t *r){
    if(!r->event.pressed||active<0||kc==TD(active)) return false;
    dance_finish(active);
    return true;
}
static void process(uint16_t kc,keyrecord_t *r){
    bool down=r->event.pressed;
    preprocess_tap_dance(kc,r);
    if(down&&!IS_TD(kc)) better_dragscroll_end_on_keypress();
    if(IS_TD(kc)){
        int i=kc-TD(0);
        if(!down&&!dance[i].count) return;
        dance[i].pressed=down;
        if(down){
            dance[i].count++;
            tapped=ms;
            if(!i) dragscrolltd_each(&dance[0],NULL); // TD(0): drag scroll, tap to toggle or hold
            active=dance[i].finished?-1:i;
        } else if(dance[i].finished){
            dance_reset(i);
            if(active==i) active=-1;
        }
    } else if(kc==AP_CLICK_LOCK){
        if(down) ap_click_lock();
    } else if(kc==AP_CRUISE){
        if(down) ap_cruise_toggle();
    } else if(kc==AP_DBLCLK||kc==AP_TPLCLK){
        if(down) ap_multi_click(kc==AP_DBLCLK?2:3);
    } else if(kc>KC_TRNS) key_code(kc,down);
}
void action_tapping_process(keyrecord_t r){process(r.keycode?r.keycode:keys[r.event.key.col],&r);}
static int ball_x, ball_y;
static void tick(int n){
    while(n--){
        ms++;
        ap_hc_task();
        click_lock_usb_task();
        if(active>=0&&ms-tapped>(active?dyn.td[active-1].term:200)) dance_finish(active);
        report_mouse_t r={.x=ball_x,.y=ball_y,.buttons=report.buttons};
        ball_x=ball_y=0;
        ap_hc_motion_task(&r);
        r=pointing_device_task_aplus(pointing_device_task_better_dragscroll(r));
        report=r;
        report.buttons|=mk;
        pointing_device_send();
    }
}
static void key(int col,bool down){
    static bool was_swapped[8]; // QMK remembers the hand mode of each press for its release
    row0=down?row0|1<<col:row0&~(1<<col);
    if(down) was_swapped[col]=swapped;
    int c=was_swapped[col]?hand_swap_config[0][col].col:col;
    keyrecord_t r={.event={.key.col=c,.pressed=down,.time=timer_read()}};
    if(ap_hc_pre_process(keys[c],&r)) process(keys[c],&r);
}
static void down(int c){key(c,true); tick(5);}
static void up(int c){key(c,false); tick(5);}
static void roll(int x){
    ball_x=x;
    tick(1);
}

enum {BL,TLL,TL,TR,TRR,BR,KL,KR};           // columns, right-hand mode
static const int btn[5]={BL,TRR,BR,TLL,TR}; // MB1..MB5
static void seen(void){px=py=sh=sv=notches=biggest=blinks=0;}
static void setup(void){
    memset(&dyn,0,sizeof dyn);
    dyn.hc_move_thresh=1;
    for(int i=0;i<AP_HC_COUNT;i++) dyn.hc[i].hold_btn=AP_HC_UNUSED;
    for(int i=0;i<AP_TD_COUNT;i++) dyn.td[i].term=200;
    uint16_t k[8]={MS_BTN1,MS_BTN4,KC_A,MS_BTN5,MS_BTN2,MS_BTN3,KC_MUTE,AP_CLICK_LOCK};
    memcpy(keys,k,sizeof k);
    // Host modes and a few chords as on AJ's A+ (2026-12-23 backup). Bit 2 = early release.
    uint8_t modes[8]={HC_MODE_SMART|4,HC_MODE_SMART,HC_MODE_SMART,HC_MODE_DEFERRED,HC_MODE_SMART,HC_MODE_SMART,HC_MODE_DEFERRED,HC_MODE_DEFERRED};
    memcpy(dyn.hc_host,modes,8);
    dyn.hc[0]=(ap_hc_t){.hold_btn=BL,.trigger_mask=1<<TLL,.out=0x2B};
    dyn.hc[1]=(ap_hc_t){.hold_btn=TRR,.trigger_mask=1<<BL,.out=0x15};
    dyn.hc[2]=(ap_hc_t){.hold_btn=BL,.sub_mask=1<<TLL,.trigger_mask=1<<TL,.out=0x1E};
    dyn.hc[3]=(ap_hc_t){.hold_btn=BR,.trigger_mask=1<<BL,.out=0x28};
    other=0;
    memset(downs,0,sizeof downs);
    ap.hires=ap.host_os=ap.cruise_limit=0; ap.div_v=2; ap.div_h=1; ap.mac_scroll_pace=45; ap.lowres_tick=ap.key_tick=240; ap.drag_lines=false;
    os=OS_MACOS;
    seen();
    combo=(ap_combo_t){.magic=CB_MAGIC,.term=CB_TERM_DEFAULT};
    memset(pressed,0,sizeof pressed);
    edges=0;
}
static void clean(void){
    tick(300);
    assert(!cruise_on && !ds_state.enabled_bypress && !host && !cl_lock && !row0 && !mk && !report.buttons && !mc_n && !cb_temp && cb_new==AP_HC_UNUSED && !hc_out);
    for(int i=0;i<256;i++) assert(!keydown[i]);
}
static void lock(int col){down(col); down(KR); up(KR); up(col);}
static void tap(int col){down(col); up(col);}
static void chords(uint16_t out){ // every mouse button + right knob press
    for(int i=0;i<5;i++) dyn.hc[10+i]=(ap_hc_t){.hold_btn=btn[i],.trigger_mask=1<<KR,.out=out};
}

// MB1-5 x every host mode, with and without early release, still or mid-drag.
// way 0: Click Lock key. 1: Click Lock as a chord. 2: Click Lock key with another chord mapped on the same two buttons.
static void each_button(void){
    for(int way=0;way<3;way++) for(int mode=0;mode<6;mode++) for(int i=0;i<5;i++) for(int move=0;move<2;move++){
        setup();
        if(way==1){keys[KR]=KC_MUTE; chords(AP_CLICK_LOCK);}
        if(way==2) chords(KC_A);
        dyn.hc_host[btn[i]]=(mode%3)|(mode>2?4:0);
        uint8_t bit=1<<i;
        down(btn[i]);
        if(move) roll(9);
        down(KR);
        assert(host==bit && downs[i]==1);           // one press: a drag in progress is not dropped
        up(KR);
        assert(host==bit);
        up(btn[i]); tick(500); roll(20);
        assert(host==bit && mk==bit && downs[i]==1 && !other); // stays down, and no chord fired
        down(btn[i]);
        assert(!host);                              // released on the press, not on the let-go
        roll(20); up(btn[i]); clean();
        assert(downs[i]==1 && !other);              // that press is not a click
        tap(btn[i]); clean();
        assert(downs[i]==2);                        // the next one is
    }
}
static void release_all(void){
    setup();
    lock(BL); lock(TRR);
    assert(host==3);
    down(KR); assert(!host); up(KR); clean();
    tap(KR); clean();                             // nothing held, nothing locked: does nothing
    assert(!other);
    down(BL); tap(KR); assert(host==1);
    down(KR); assert(!host); up(KR); up(BL); clean(); // twice while still holding: undone
}
static void other_order(void){
    setup();
    down(BL); down(KR); up(BL); assert(host==1); up(KR); tick(300); assert(host==1); // mouse button let go first
    tap(BL); clean();
    down(BL); key(BL,false); key(KR,true); tick(50); assert(!cl_lock); up(KR); clean(); // rolled off MB1 before the press
}
static void lock_beats_chords(void){
    setup();
    lock(BL); down(TRR); down(BL); assert(!(host&1) && !other); up(BL); up(TRR); clean(); // no "hold right, press left" chord
    setup();
    down(BL); down(TLL); tap(KR); up(TLL); up(BL); tick(50); assert(host==1 && !other);   // half-pressed nested chord
    tap(KR); clean();
    setup();
    lock(BL); tap(BR); tick(20); assert(host==1 && downs[2]==1);                          // other clicks still work
    tap(BL); clean();
    setup();
    down(BL); tap(TLL); assert(other==1); tap(KR); up(BL); tick(50); assert(host==1);     // a chord, then the lock
    tap(BL); clean();
}
static void tap_dances(void){
    for(int held=0;held<2;held++) for(int col=BL;col<=TLL;col++) for(int wait=0;wait<=300;wait+=300){
        setup();
        keys[col]=TD(3);
        dyn.td[2].hold=held?MS_BTN4:0;
        dyn.td[2].tap=held?KC_A:MS_BTN4;
        down(col); tick(wait); down(KR); assert(host==8); up(KR); up(col); tick(400); assert(host==8 && !other);
        down(col); assert(!host); up(col); clean(); assert(!other);
    }
    setup();
    keys[KR]=TD(1); dyn.td[0].tap=KC_MUTE; dyn.td[0].hold=AP_CLICK_LOCK; // Click Lock inside a tap dance
    down(BL); down(KR); tick(250); up(KR); up(BL); tick(50); assert(host==1);
    tap(BL); clean();
    setup();
    keys[KR]=KC_MUTE; chords(TD(1)); dyn.td[0].hold=AP_CLICK_LOCK; // and that dance as a chord output, mid-drag
    down(BL); roll(9); down(KR); tick(250); up(KR); up(BL); tick(50); assert(host==1 && downs[0]==1);
    tap(BL); clean();
}
static void lock_key_with_chords(void){ // the Click Lock button also starts a chord of its own: still acts on the press
    for(int mode=0;mode<3;mode++){
        setup();
        dyn.hc_host[KR]=mode;
        dyn.hc[5]=(ap_hc_t){.hold_btn=KR,.trigger_mask=1<<TL,.out=0x2C};
        lock(BL); down(KR); assert(!host); up(KR); clean();
        down(KR); down(BL); up(KR); up(BL); clean();                       // pressed too early: no surprise lock
        down(KR); tap(TL); up(KR); clean(); assert(other==1);              // its chord still works
    }
    setup();
    dyn.hc_host[TL]=HC_MODE_DEFERRED;
    dyn.hc[5]=(ap_hc_t){.hold_btn=TL,.trigger_mask=1<<KL,.out=0x2C};
    down(BL); down(TL); tap(KR); up(TL); up(BL); tick(50); assert(host==1 && other==1); // another held-back key still sends its tap
    tap(BL); clean();
}
static void chord_output(void){ // a chord that sends MB1 can be locked too
    setup();
    dyn.hc[5]=(ap_hc_t){.hold_btn=TL,.trigger_mask=1<<KL,.out=MS_BTN1};
    down(TL); down(KL); assert(host==1); tap(KR); up(KL); up(TL); tick(300); assert(host==1);
    down(BL); assert(!host); up(BL); clean();
}
static void hands(void){
    for(int m=0;m<2;m++){
        setup();
        mirror=m; swapped=true; tick(1);
        down(BR); tap(KL); up(BR); tick(50); assert(host==1); // left-hand mode: both buttons are on the other side
        down(BR); assert(!host); up(BR); clean();
        down(BR); tap(KL); up(BR); assert(host==1);
        swapped=false; tick(1); assert(!host); clean();       // a hand switch lets go
        down(BL); down(KR); assert(host==1);
        swapped=true; tick(1); assert(!host);                 // also with the button still held
        swapped=false; tick(1); up(KR); up(BL); clean();
    }
    mirror=true;
}
static void usb(void){
    setup();
    lock(BL); assert(host==1);
    USB_DRIVER.state=USB_SUSPENDED; tick(50); assert(!cl_lock && host==1); // the computer still thinks it is down
    USB_DRIVER.state=USB_ACTIVE; tick(1); assert(!host); clean();
    lock(BL); assert(host==1); shutdown_user(true); assert(!host); clean();
}
static void turn(int knob,int units){ // one 4 ms poll
    angle[knob]=(angle[knob]+units+5760)%5760;
    tick(4);
}
static void spin(int knob,int units){for(int i=0;i<abs(units)/20;i++) turn(knob,units>0?20:-20);}
static void ball(int x,int y,int n){while(n--){ball_x=x; ball_y=y; tick(1);}}

// Drag scroll while a click is locked, through the real drag scroll code.
static void drag_scroll_with_lock(void){
    for(int i=0;i<5;i++) for(int toggled=0;toggled<2;toggled++) for(int w=0;w<2;w++){
        setup();
        os=w?OS_WINDOWS:OS_MACOS;
        keys[TL]=TD(0);
        uint8_t bit=1<<i;
        lock(btn[i]); assert(host==bit);
        ball(3,0,10); assert(px==30 && !sv && host==bit);             // a normal locked drag moves the pointer
        seen();
        if(toggled){tap(TL); tick(300);} else {down(TL); tick(300);}
        assert(ds_state.enabled_bypress && host==bit);                // drag scroll starts, the lock stays
        ball(0,8,40); assert(sv && !px && !py && host==bit && downs[i]==1); // it scrolls with the button down, the pointer rests
        if(toggled){
            down(btn[i]); assert(!host);                              // the locked button lets go of the lock first
            assert(ds_state.toggled); up(btn[i]);                     // drag scroll itself keeps going
            tap(BR); tick(20); assert(!ds_state.enabled_bypress && downs[2]==(i==2?2:1)); // an ordinary click ends it as before
        } else {
            up(TL); assert(!ds_state.enabled_bypress && host==bit);
            seen(); ball(3,0,10); assert(px==30 && !sv && host==bit); // back to dragging, still locked
            tap(btn[i]);
        }
        clean();
        setup();
        keys[TL]=TD(0);
        tap(TL); tick(300); assert(ds_state.toggled);                 // the other order: locking while drag scroll is on
        lock(btn[i]); tick(20); assert(host==bit && !ds_state.enabled_bypress); // the click ends it, then locks
        tap(btn[i]); clean();
    }
}

static void cruise_at(int level){ // start from the Cruise key and turn the left knob to a level
    tap(TL); assert(cruise_on && !cruise_level);
    spin(0,level*240+(level>0?20:-20)); // 20 units to spare
    assert(cruise_level==level);
}
static void cruise(void){
    for(int w=0;w<3;w++) for(int hires=0;hires<3;hires++) for(int up=0;up<2;up++) for(int l=1;l<15;l++){
        setup();
        keys[TL]=AP_CRUISE;
        os=w==1?OS_WINDOWS:w==2?OS_LINUX:OS_MACOS;
        ap.hires=hires;
        int unit=notch(); assert(unit==(w&&hires!=2?120:1));
        cruise_at(up?-l:l);
        tick(4000); seen(); tick(20000);
        int every=2000/cruise_rate[l]; if(unit==1&&every<45) every=45; // macOS scroll pace is the ceiling
        assert(abs(notches-20000/every)<=1);
        assert(biggest==unit && sv==(up?1L:-1L)*unit*notches);         // one whole notch per report, right direction
        for(int i=1;i<notches;i++) assert(abs((int)(notch_t[i]-notch_t[i-1])-every)<=1); // evenly spaced
        spin(0,(up?1:-1)*(l*240+20)); assert(cruise_level==0);              // back to zero: stops scrolling, stays on
        seen(); tick(5000); assert(!sv && cruise_on);
        spin(1,(up?1:-1)*240); assert(cruise_level==(up?1:-1) && sv==(up?-unit:unit)); // through zero, on the other knob
        assert(!other);                                                // its volume key stays quiet
        tap(TL); assert(!cruise_on); clean();
    }
    setup();
    keys[TL]=AP_CRUISE;
    cruise_at(1); assert(notches==1);                                  // slowest: one image at once, then one every 2 s
    seen(); tick(1900); assert(!sv); tick(200); assert(notches==1);
    spin(0,5760); assert(cruise_level==14);                            // past the top it stays at the top, no hidden travel
    spin(0,-260); assert(cruise_level==13);
    tap(TL); clean();
    down(TL); up(TL); seen(); tick(100); tap(BL); clean();             // on at zero, then a click: never scrolled
    assert(!sv);
    spin(0,480); assert(sv<0);                                         // the knob scrolls normally again
    spin(1,480); assert(other); clean();
}
static int noise(int sigma10){int s=0; for(int i=0;i<12;i++) s+=rand()%1001; return (s-6000)*sigma10/10000;} // about normal
static void cruise_noise(void){ // a resting knob jitters: it must not change the speed or hold off the time limit
    srand(7);
    for(int sigma10=7;sigma10<=60;sigma10+=9) for(int l=-14;l<=14;l+=7) for(int inv=0;inv<2;inv++){
        setup();
        keys[TL]=AP_CRUISE;
        cruise_at(l?l:1);
        ap.invert_l=inv;
        int level=cruise_level, at=angle[0];
        for(int t=0;t<59000;t+=4){angle[0]=(at+noise(sigma10)+5760)%5760; tick(4); assert(cruise_on && cruise_level==level);}
        for(int t=0;t<2000;t+=4){angle[0]=(at+noise(sigma10)+5760)%5760; tick(4);}
        assert(!cruise_on);
        ap.invert_l=false; angle[0]=at; clean();
    }
    setup();
    keys[TL]=AP_CRUISE; ap.invert_l=true;
    tap(TL); spin(0,-740); assert(cruise_level==3); tap(TL); ap.invert_l=false; clean(); // reversed knob
}
static void cruise_stops(void){
    for(int c=0;c<8;c++){ // every button stops it, none of them does its own job
        setup();
        keys[TL]=AP_CRUISE;
        cruise_at(5);
        down(c); assert(!cruise_on); seen(); ball(2,0,5); assert(px==10); tick(500); up(c); clean();
        assert(!sv && !other); for(int i=0;i<8;i++) assert(!downs[i]);
        if(c!=TL&&c!=KR){int o=other; tap(c); tick(50); assert(other>o||downs[0]||downs[1]||downs[2]||downs[3]||downs[4]);} // the next press is normal
        clean();
    }
    setup(); // from a chord, and stopped by the same chord: Mute must not leak out
    keys[KR]=KC_MUTE;
    dyn.hc[5]=(ap_hc_t){.hold_btn=TRR,.trigger_mask=1<<KR,.out=AP_CRUISE};
    down(TRR); tap(KR); up(TRR); assert(cruise_on); tick(30); spin(1,500); assert(cruise_level==2);
    down(TRR); assert(!cruise_on); tap(KR); up(TRR); clean(); assert(!other && !downs[1]);
    down(TRR); tap(KR); assert(cruise_on); tap(KR); assert(!cruise_on); up(TRR); clean(); assert(!other && !downs[1]); // still holding
    setup(); // knob chords step aside while it is on
    keys[KR]=KC_MUTE;
    dyn.hc[5]=(ap_hc_t){.hold_btn=BL,.trigger_mask=1<<KR,.out=AP_CRUISE};
    dyn.hc[6]=(ap_hc_t){.hold_btn=BL,.trigger_mask=AP_HC_KNOB_BIT(1),.out=KC_A};
    down(BL); tap(KR); spin(0,500); assert(cruise_level==2 && !other); up(BL); assert(cruise_on); tap(BR); clean();
    setup(); // with a locked click: scrolls with the button down, and pressing that button ends both
    keys[TL]=AP_CRUISE;
    lock(BL); cruise_at(8); assert(host==1); seen(); tick(1000); assert(sv && host==1);
    down(BL); assert(!cruise_on && !host); up(BL); clean(); assert(downs[0]==1);
    lock(BL); cruise_at(8); tap(BR); assert(!cruise_on && host==1 && !downs[2]); tap(BL); clean(); // another button leaves the lock
    lock(BL); cruise_at(8); tap(KR); assert(!cruise_on && !host); clean();                          // Click Lock ends both
    down(BL); roll(5); tap(TL); assert(cruise_on && host==1); spin(0,500); tick(500); assert(sv && host==1); up(BL); assert(cruise_on && !host); tap(BR); clean(); // held click
    setup(); // toggled drag scroll ends when cruise starts, its key stops cruise
    keys[TL]=AP_CRUISE; keys[KL]=TD(0);
    tap(KL); tick(300); assert(ds_state.toggled); tap(TL); assert(cruise_on && !ds_state.enabled_bypress);
    tap(KL); tick(300); assert(!cruise_on && !ds_state.enabled_bypress); clean();
    setup(); // time limit, counted from the last knob turn
    keys[TL]=AP_CRUISE;
    cruise_at(3); tick(59000); assert(cruise_on); spin(0,240); tick(59000); assert(cruise_on); tick(1100); assert(!cruise_on && blinks==1);
    seen(); tick(5000); assert(!sv); clean();
    ap.cruise_limit=0^CRUISE_LIMIT_DEFAULT; cruise_at(3); tick(600000); assert(cruise_on); tap(BL); clean(); // off
    ap.cruise_limit=5^CRUISE_LIMIT_DEFAULT; tap(TL); tick(5100); assert(!cruise_on); clean();
    setup(); // hand switch, suspend
    keys[TL]=AP_CRUISE;
    cruise_at(3); swapped=true; tick(1); assert(!cruise_on); swapped=false; clean();
    cruise_at(3); USB_DRIVER.state=USB_SUSPENDED; tick(1); assert(!cruise_on); USB_DRIVER.state=USB_ACTIVE; seen(); tick(3000); assert(!sv); clean();
    setup(); // a stalled main loop must not be made up for in a burst
    keys[TL]=AP_CRUISE; os=OS_WINDOWS;
    cruise_at(14); seen(); ms+=5000; tick(34); assert(notches<=3); tap(TL); clean();
}

// Mirror off: a button held across a hand switch shares its column with the opposite button. Letting go of one must
// not be taken for the other: the held button would still start chords, and its click could stay down.
static void hand_switch_while_held(void){
    for(int a=0;a<8;a++) for(int first=0;first<2;first++){
        setup(); mirror=false; tick(1);
        int b=hand_swap_config[0][a].col, other_btn=(a==TL||b==TL)?BL:TL, trig=(a==TLL||b==TLL)?BR:TLL;
        for(int c=0;c<8;c++){dyn.hc[c].hold_btn=AP_HC_UNUSED; keys[c]=0x31+c;}
        dyn.hc[9]=(ap_hc_t){.hold_btn=a,.trigger_mask=1<<trig,.out=0x30};
        dyn.hc[10]=(ap_hc_t){.hold_btn=b,.trigger_mask=1<<trig,.out=0x30};
        down(a); swapped=true; tick(1); down(b); down(other_btn);
        up(first?a:b); up(first?b:a);
        down(trig); assert(!pressed[0x30]);                           // neither is held any more
        up(trig); up(other_btn); clean();
        swapped=false; mirror=true; tick(1); clean();
    }
}
// A key let go while the computer sleeps must not stay down there. Still held: it stays down.
static void keys_after_sleep(void){
    for(int let_go=0;let_go<2;let_go++){
        setup(); // hold TL + TR = push-to-talk (F19)
        dyn.hc[5]=(ap_hc_t){.hold_btn=TL,.trigger_mask=1<<TR,.out=0x6E};
        down(TL); down(TR); assert(hostkey[0x6E]);
        USB_DRIVER.state=USB_SUSPENDED; tick(50);
        if(let_go){up(TR); up(TL);}
        assert(hostkey[0x6E]);
        USB_DRIVER.state=USB_ACTIVE; tick(1); assert(hostkey[0x6E]==!let_go);
        if(!let_go){up(TR); up(TL);}
        assert(!hostkey[0x6E]); clean();
    }
}
// QMK erases every setting if bottom left is down at start-up, so a reboot waits for it. The bootloader does not.
static void reboot_waits_for_bottom_left(void){
    setup(); row0=1; release_after=300; uint32_t t=ms;
    shutdown_user(false); assert(!(row0&1) && ms-t>=300);
    row0=1<<TL; t=ms; shutdown_user(false); assert(ms==t && row0==1<<TL); // any other button is fine
    row0=1; shutdown_user(true); assert(row0==1);
    row0=0; release_after=-1; clean();
}
static void via_hc(uint8_t slot,uint8_t field,uint16_t val){
    uint8_t d[4]={slot,field,field==0||field==4?val:val>>8,val};
    assert(dyn_via_set(id_ap_hc,d));
}
static void counter(void){
    setup();
    memset(ee,0,sizeof ee); count_load();
    dyn.hc[4]=(ap_hc_t){.hold_btn=TL,.trigger_mask=AP_HC_KNOB_BIT(1),.out=MS_WHLD};
    dyn.hc[5]=(ap_hc_t){.hold_btn=TL,.trigger_mask=AP_HC_BALL_BIT(3),.out=0x2C};
    dyn.hc[6]=(ap_hc_t){.hold_btn=TRR,.trigger_mask=1<<BL,.out=KC_A};  // same buttons as slot 1, so it can never fire
    dyn.hc[7]=(ap_hc_t){.hold_btn=TL,.trigger_mask=AP_HC_KNOB_BIT(3),.out=KC_A};
    dyn.hc[127]=(ap_hc_t){.hold_btn=BR,.trigger_mask=1<<TLL,.out=0x2D};
    for(int i=0;i<3;i++){down(TRR); tap(BL); up(TRR);}
    down(BL); tap(TLL); tap(TLL); up(BL);                              // slot 0 twice in one hold
    down(BL); down(TLL); tap(TL); up(TLL); up(BL);                     // nested slot 2 only
    down(BR); tap(TLL); up(BR);
    down(TL); spin(0,2000); up(TL); down(TL); spin(0,-100); spin(0,2000); spin(1,2000); up(TL); // knob chord: once per hold
    down(TL); ball(9,0,200); up(TL);                                   // ball chord repeats, counts once
    tap(BL); tap(TLL); clean();                                        // plain clicks do not count
    uint16_t want[128]={[0]=2,[1]=3,[2]=1,[4]=2,[5]=1,[7]=1,[127]=1};
    assert(!memcmp(hc_count.n,want,sizeof want));
    // Saved rarely: not in use, not before 30 minutes, and only what changed.
    ee_bytes=0;
    hc_count_dirty=false; ap_count_task(true); hc_count_dirty=true; // the wait starts at the first unsaved use
    ms+=COUNT_SAVE_MS-1; ap_count_task(true); assert(!ee_bytes);
    ms+=1; ap_count_task(false); assert(!ee_bytes);
    ap_count_task(true); assert(ee_bytes==2+7*2);                      // header and 7 counters
    ms+=COUNT_SAVE_MS; ap_count_task(true); assert(ee_bytes==16);      // nothing new, nothing written
    assert(!ee[4095] && !ee[AP_COUNT_ADDR-1]);
    down(TRR); tap(BL); up(TRR); shutdown_user(true);                  // reboot or flash saves first
    memset(&hc_count,0,sizeof hc_count); count_load();
    assert(hc_count.n[1]==4 && hc_count.n[127]==1);
    // Editing a chord restarts its count. Writing the same chord again (a restore) does not.
    dyn.hc[1]=(ap_hc_t){.hold_btn=TRR,.trigger_mask=1<<BL,.out=0x15};
    via_hc(1,0,TRR); via_hc(1,1,1<<BL); via_hc(1,3,0x15); via_hc(1,4,0); assert(hc_count.n[1]==4 && !hc_count.changed[0]);
    via_hc(1,3,0x16); assert(!hc_count.n[1] && hc_count.changed[0]==2 && hc_count.n[0]==2);
    memset(&hc_count,0,sizeof hc_count); count_load(); assert(!hc_count.n[1] && hc_count.changed[0]==2 && hc_count.n[0]==2); // unplugged right after
    // Reading and resetting from the configurator.
    uint8_t d[29]={120};
    count_via(d,false); assert(d[15]==0 && d[16]==1);                  // slot 127
    uint8_t s0[29]={0}; count_via(s0,false); assert(s0[2]==2 && s0[25]==2);
    uint8_t set[5]={1,0x65,0,0,1}, get[29]={0xFF};
    count_via(set,true); assert(hc_count.since==0x65000001 && hc_count.n[0]==2); // the start date keeps the counts
    set[1]=0x66; count_via(set,true); assert(hc_count.since==0x65000001);        // and is not moved later
    count_via(get,false); assert(get[1]==0x65 && get[4]==1);
    set[0]=0; count_via(set,true); assert(hc_count.since==0x66000001 && !hc_count.n[0] && !hc_count.changed[0]);
    memset(&hc_count,0,sizeof hc_count); count_load(); assert(hc_count.since==0x66000001 && !hc_count.n[127]);
    hc_count.n[3]=UINT16_MAX; hc_hit(3); assert(hc_count.n[3]==UINT16_MAX);
    clean();
}
static void pair(int i,int a,int b,uint16_t out){combo.pair[i]=1<<a|1<<b; combo.out[i]=out;}
enum {CB=0x30}; // key a combo sends in these tests
static const int code[5]={0xD1,0xD2,0xD3,0xD4,0xD5};
static int button_of(int c){for(int i=0;i<8;i++) if(btn[i%5]==c) return i%5; return -1;}
static int clicks(int c){int m=button_of(c); return m>=0&&keys[c]==code[m]?downs[m]:pressed[keys[c]&255];} // times a button did its own job

// Every pair of the six top and bottom buttons, every gap around the window, every host mode of the first button,
// both release orders, both hands. Exactly the combo inside the window, exactly two plain clicks outside it.
static void combos(void){
    int cs[6]={BL,TLL,TL,TR,TRR,BR};
    for(int hand=0;hand<3;hand++) for(int x=0;x<6;x++) for(int y=0;y<6;y++) for(int mode=0;mode<8;mode++) for(int gap=0;gap<=60;gap+=gap>=36&&gap<44?1:6) for(int rel=0;rel<2;rel++){
        int a=cs[x], b=cs[y];
        if(a==b) continue;
        setup();
        keys[KR]=KC_MUTE;
        for(int i=0;i<8;i++) dyn.hc[i].hold_btn=AP_HC_UNUSED;
        dyn.hc_host[a]=(mode%3)|(mode&4);
        if(mode>=3) dyn.hc[9]=(ap_hc_t){.hold_btn=a,.trigger_mask=1<<KL,.out=0x31}; // a hosts an unrelated chord
        pair(3,a,b,CB);
        swapped=hand>0; mirror=hand<2; tick(1);
        // Physical buttons that reach the firmware as columns a and b.
        #define P(c) (swapped&&mirror?hand_swap_config[0][c].col:(c))
        seen();
        key(P(a),true);
        if(gap){tick(gap-1); ball_x=2; tick(1);} // with a nudge
        key(P(b),true);
        bool hit=gap<40;
        assert(pressed[CB]==hit && keydown[CB]==hit);
        tick(100); assert(keydown[CB]==hit);
        key(P(rel?a:b),false); assert(!keydown[CB]);
        tick(30); key(P(rel?b:a),false); tick(50);
        assert(pressed[CB]==hit);
        int own=0; for(int i=0;i<5;i++) own+=downs[i];
        own+=other-pressed[CB];
        assert(own==(hit?0:2));
        swapped=false; mirror=true; tick(1); clean();
    }
}
// How long a press waits. Not in a combo: not at all. In a combo: until the window closes, or nothing extra if it waits anyway.
static void combo_timing(void){
    for(int m=0;m<5;m++){
        setup();
        for(int i=0;i<8;i++) dyn.hc[i].hold_btn=AP_HC_UNUSED;
        int c=btn[m]; uint8_t bit=1<<m;
        pair(0,(c+1)%6,(c+2)%6,CB);
        key(c,true); assert(m==1?!host:host==bit); up(c); clean();          // MB2 always waits for release (v19)
        pair(0,c,KL,CB); seen(); memset(downs,0,sizeof downs);
        key(c,true); assert(!host);
        if(m!=1){tick(39); assert(!host); tick(1); assert(host==bit); up(c);} else {tick(500); assert(!host); up(c); assert(downs[1]==1);}
        clean();
        for(int held=1;held<40;held+=6){                                     // a click shorter than the window: sent on release
            memset(downs,0,sizeof downs);
            key(c,true); tick(held); assert(!host); key(c,false); assert(host==bit); tick(20); assert(!host && downs[m]==1);
        }
        clean();
    }
    for(int with=0;with<2;with++){ // AJ's left button hosts chords, so its click is sent on release with or without a combo
        setup(); if(with) pair(0,BL,TR,CB);
        for(int held=1;held<200;held+=9){key(BL,true); tick(held); assert(!host); key(BL,false); assert(host==1); tick(20); assert(!host);}
        key(BL,true); key(TLL,true); assert(pressed[0x2B]==0); key(TLL,false); assert(pressed[0x2B]==1); up(BL); // chords are as fast as before
        clean(); assert(!pressed[CB]);
        setup(); if(with) pair(0,BL,TR,CB);
        dyn.hc[2].hold_btn=AP_HC_UNUSED;
        key(BL,true); key(TLL,true); assert(pressed[0x2B]==1); key(TLL,false); up(BL); clean(); // not nested: on the press
    }
}
static void combo_drag(void){
    for(int m=0;m<5;m++) for(int hosts=0;hosts<2;hosts++) for(int with=0;with<2;with++){
        setup();
        for(int i=0;i<8;i++) dyn.hc[i].hold_btn=AP_HC_UNUSED;
        int c=btn[m]; uint8_t bit=1<<m;
        dyn.hc_host[c]=HC_MODE_SMART;
        if(hosts) dyn.hc[9]=(ap_hc_t){.hold_btn=c,.trigger_mask=1<<KR,.out=0x31};
        if(with) pair(0,c,KL,CB);
        // Fast drag: starts as soon as the ball has really moved, and the pointer loses nothing.
        key(c,true); ball(3,0,3); assert(!with||(!host&&!px)); ball(3,0,1); assert(host==bit && px==12);
        ball(3,1,20); assert(px==72 && py==20 && host==bit && downs[m]==1); up(c); clean();
        // Slow drag: starts when the window closes.
        seen(); memset(downs,0,sizeof downs);
        key(c,true); ball(1,0,1); assert(!with||(!host&&!px)); tick(38); assert(!with||!host); tick(2); assert(host==bit && px==1);
        up(c); clean(); assert(downs[m]==1 && !pressed[CB]);
        // Real movement during the window is a drag: the partner no longer makes a combo.
        if(with){memset(downs,0,sizeof downs); key(c,true); ball(5,0,3); assert(host==bit); down(KL); assert(!pressed[CB] && host==bit); up(KL); up(c); clean();}
    }
    setup(); pair(0,TL,TR,MS_BTN1); // a combo that sends left click drags while both are held
    down(TL); down(TR); assert(host==1); ball(2,0,10); assert(px==20 && host==1); up(TL); assert(!host); up(TR); clean(); assert(downs[0]==1 && !downs[4] && !pressed[KC_A]);
}
static void combo_rules(void){
    // The same two buttons are a Hold-Chord: the combo never fires, at any gap, in either order.
    for(int kind=0;kind<3;kind++) for(int gap=0;gap<60;gap+=3) for(int order=0;order<2;order++){
        setup();
        for(int i=0;i<8;i++) dyn.hc[i].hold_btn=AP_HC_UNUSED;
        dyn.hc[0]=kind==0?(ap_hc_t){.hold_btn=BL,.trigger_mask=1<<TL,.out=0x2B}:kind==1?(ap_hc_t){.hold_btn=BL,.sub_mask=1<<TL,.trigger_mask=1<<TR,.out=0x2B}
            :(ap_hc_t){.hold_btn=BL,.trigger_mask=1<<TL|1<<TR,.out=0x2B};
        pair(0,TL,BL,CB);
        key(order?TL:BL,true); tick(gap); key(order?BL:TL,true); tick(200);
        assert(pressed[0x2B]==(kind==0&&!order)); up(BL); up(TL); clean(); assert(!pressed[CB]);
    }
    // Another held button's chord wins too, whichever of the two comes first.
    for(int order=0;order<2;order++){
        setup(); pair(0,BL,TR,CB); // holding TRR, BL is a chord (0x15)
        down(TRR); key(order?TR:BL,true); tick(10); key(order?BL:TR,true); tick(100);
        up(BL); up(TR); up(TRR); clean(); assert(!pressed[CB] && pressed[0x15]==1 && downs[4]==1 && !downs[0] && !downs[1]);
    }
    // Inside a nested chord the buttons keep their nested jobs.
    setup(); pair(0,TL,TR,CB);
    down(BL); down(TLL); down(TL); down(TR); assert(pressed[0x1E]==1 && !pressed[CB]); up(TR); up(TL); up(TLL); up(BL); clean(); assert(!pressed[CB]);
    // With another button simply held, a combo still works and that button keeps its hold.
    setup(); pair(0,TL,TR,CB);
    down(BR); tick(50); ball(5,0,3); assert(host==4); down(TL); down(TR); assert(pressed[CB]==1 && host==4); up(TL); up(TR); assert(host==4); up(BR); clean();
    // Used up: after a combo neither button does anything until it is pressed again.
    setup(); pair(0,TL,BL,CB); dyn.hc[0].hold_btn=AP_HC_UNUSED; dyn.hc[2].hold_btn=AP_HC_UNUSED;
    down(BL); down(TL); assert(pressed[CB]==1); down(TLL); up(TLL); assert(downs[3]==1); up(TL); assert(!keydown[CB]); ball(9,0,5); down(TL); up(TL);
    assert(pressed[CB]==1 && pressed[KC_A]==1 && !downs[0]); up(BL); clean(); assert(!downs[0]);
    // Three buttons rolled within the window: only the last two can combine, the first acts on its own.
    setup(); pair(0,TL,TR,CB);
    key(BR,true); tick(5); key(TL,true); tick(5); key(TR,true); tick(50); assert(host==4 && pressed[CB]==1); up(BR); up(TL); up(TR); clean(); assert(downs[2]==1);
    setup(); pair(0,TL,TR,CB); // a stranger in the middle breaks it: three plain presses, in order
    key(TL,true); tick(5); key(BR,true); assert(pressed[KC_A]==1); tick(5); key(TR,true); tick(60); assert(!pressed[CB] && host==(4|16)); up(BR); up(TL); up(TR); clean();
    // Knob chord during the window.
    setup(); pair(0,TL,TR,CB); dyn.hc[9]=(ap_hc_t){.hold_btn=TL,.trigger_mask=AP_HC_KNOB_BIT(1),.out=0x31};
    key(TL,true); for(int i=0;i<13;i++) turn(0,40); assert(pressed[0x31]); up(TL); clean(); assert(!pressed[KC_A] && !pressed[CB]);
    // Click lock: the locked button lets go and the combo still fires, both ways round. Nothing else happens.
    for(int order=0;order<2;order++){
        setup(); pair(0,BL,TR,CB); lock(BL); assert(host==1);
        key(order?TR:BL,true); tick(15); key(order?BL:TR,true); tick(60); assert(!host && pressed[CB]==1); up(BL); up(TR); clean(); assert(downs[0]==1 && !downs[4]);
        lock(BL); down(BL); tick(60); down(TR); assert(!host||host==0); up(TR); up(BL); clean(); assert(pressed[CB]==1 && downs[4]==1);
    }
    setup(); pair(0,BL,TR,CB); down(BL); down(KR); assert(host==1); up(KR); up(BL); assert(host==1 && !pressed[CB]); tap(BL); clean(); // locking within the window
    // Cruise: starts from a combo, and a combo's buttons only stop it.
    setup(); pair(0,TL,TR,AP_CRUISE);
    key(TL,true); key(TR,true); assert(cruise_on); up(TL); up(TR); assert(cruise_on); key(TL,true); assert(!cruise_on); key(TR,true); assert(!cruise_on); up(TL); up(TR); clean(); assert(!other && !downs[4]);
    // Ball gestures and Deferred drag scroll on a combo button.
    setup(); pair(0,TL,TR,CB); dyn.hc[9]=(ap_hc_t){.hold_btn=TL,.trigger_mask=AP_HC_BALL_BIT(3),.out=0x31};
    key(TL,true); ball(5,0,12); assert(pressed[0x31]==1 && !px); up(TL); clean(); assert(!pressed[KC_A]);
    key(TL,true); ball(1,0,3); key(TR,true); assert(pressed[CB]==1); ball(5,0,12); assert(pressed[0x31]==1 && px==60); up(TL); up(TR); clean();
    // Tap dances: as a combo button and as the output.
    setup(); keys[TL]=TD(3); dyn.td[2].tap=0x32; dyn.td[2].hold=0x33; pair(0,TL,TR,TD(4)); dyn.td[3].tap=0x34; dyn.td[3].hold=0x35;
    tap(TL); tick(300); assert(pressed[0x32]==1); down(TL); tick(300); up(TL); assert(pressed[0x33]==1);
    key(TL,true); key(TR,true); tick(300); assert(pressed[0x35]==1); up(TL); up(TR);
    key(TL,true); key(TR,true); tick(20); up(TL); up(TR); tick(300); assert(pressed[0x34]==1 && other==4); clean();
    // Another button's chord inside the window: the waiting press goes out first, once, and cannot combine any more.
    setup(); pair(0,TL,TR,CB); dyn.hc_host[BR]=HC_MODE_DEFERRED; // BR + BL sends 0x28
    down(BR); key(TL,true); tick(5); assert(!pressed[KC_A]); key(BL,true); assert(pressed[KC_A]==1 && pressed[0x28]==1); tick(5); key(TR,true); tick(60);
    assert(!pressed[CB] && host==(4|16)); up(TR); up(BL); up(TL); up(BR); clean(); assert(pressed[KC_A]==1);
    // A chord that needs two more buttons and does not get them: presses come out in the order they went in.
    setup(); keys[TL]=MS_BTN4; dyn.hc_host[TL]=HC_MODE_LIVE; pair(0,TL,KL,CB); dyn.hc[9]=(ap_hc_t){.hold_btn=TL,.trigger_mask=1<<TR|1<<BR,.out=0x31};
    key(TL,true); tick(2); key(TR,true); tick(20); key(TR,false); assert(host==8||host==(8|16)); up(TL); clean(); assert(downs[3]==1 && downs[4]==1);
    // Click Lock as a combo button: it keeps its own job in both orders.
    for(int order=0;order<2;order++){
        setup(); pair(0,BL,KR,CB); key(order?KR:BL,true); tick(10); key(order?BL:KR,true); tick(60); up(KR); up(BL); tick(50);
        assert(!pressed[CB] && host==(order?0:1)); if(!order) tap(BL); clean();
    }
    setup(); dyn.hc_host[BL]=HC_MODE_LIVE; pair(0,BL,KR,CB); key(BL,true); assert(host==1); up(BL); clean(); // and its partner is not delayed
    // Smart auto-unblock does not cut the window short.
    setup(); dyn.hc_unblock_ms=50; combo.term=120; dyn.hc_host[BL]=HC_MODE_SMART; pair(0,BL,TR,CB); key(BL,true); tick(80); assert(!host); key(TR,true); assert(pressed[CB]==1); up(BL); up(TR); clean(); assert(!downs[0]);
    // The chord counter does not count combos.
    setup(); uint16_t before[128]; memcpy(before,hc_count.n,sizeof before); pair(0,TL,TR,CB);
    key(TL,true); key(TR,true); up(TL); up(TR); clean(); assert(pressed[CB]==1 && !memcmp(before,hc_count.n,sizeof before));
}
static void combo_storage(void){
    memset(ee,0,sizeof ee); combo_load(); assert(combo.term==40 && !combo.pair[0]);
    uint8_t d[4]={27,0,1<<BL|1<<TR}, e[4]={27,1,0x57,0x03}, t[1]={55}, bad[4]={2,0,7}, g[4]={27,1};
    assert(dyn_via_set(id_ap_combo,d)&&dyn_via_set(id_ap_combo,e)&&dyn_via_set(id_ap_combo_term,t)&&dyn_via_set(id_ap_combo,bad));
    memset(&combo,0,sizeof combo); combo_load();
    assert(combo.pair[27]==(1<<BL|1<<TR) && combo.out[27]==0x5703 && combo.term==55 && !combo.pair[2]);
    combo_via(id_ap_combo,g,false); assert(g[2]==0x57 && g[3]==3);
    uint8_t far[4]={28,0,3}; assert(!combo_via(id_ap_combo,far,true));
    for(int i=0;i<AP_COMBO_ADDR;i++) assert(!ee[i]);
    for(int i=AP_COMBO_ADDR+88;i<4096;i++) assert(!ee[i]);
}
// Two presses with everything else random: host modes, a chord or a combo on the pair, gap, nudges, releases, hand.
// Each button gives its own click, or its part of the combo or chord. Never two of them, never none.
static void combo_one_result(void){
    srand(5);
    int hits=0, chorded=0, plain=0;
    for(int n=0;n<60000;n++){
        setup();
        for(int i=0;i<8;i++){dyn.hc[i].hold_btn=AP_HC_UNUSED; dyn.hc_host[i]=rand()%3|(rand()&4);}
        int a=rand()%7, b=rand()%7; if(a==b) continue; // KR is Click Lock
        combo.term=15+rand()%106;
        if(rand()%4) pair(rand()%28,a,b,CB);
        int kind=rand()%4;
        if(kind==1) dyn.hc[0]=(ap_hc_t){.hold_btn=a,.trigger_mask=1<<b,.out=0x2B};
        if(kind==2) dyn.hc[0]=(ap_hc_t){.hold_btn=b,.trigger_mask=1<<a,.out=0x2B};
        if(rand()%3==0) dyn.hc[1]=(ap_hc_t){.hold_btn=a,.trigger_mask=1<<KR,.out=0x31}; // unrelated
        if(rand()%3==0) dyn.hc[2]=(ap_hc_t){.hold_btn=b,.trigger_mask=1<<KR,.out=0x31};
        if(rand()%4==0) dyn.hc_hold_term=rand()%80;
        int gap=rand()%140, nudge=rand()%3?rand()%8:rand()%40;
        key(a,true);
        for(int i=0;i<gap;i++){ball_x=i<nudge?rand()%2:0; ball_y=0; tick(1);}
        bool early=rand()%4==0; if(early) key(a,false);                      // rolled off a first
        key(b,true);
        for(int i=rand()%150;i>0;i--){ball_x=rand()%20==0; tick(1);}
        int first=rand()&1?a:b;
        if(!(early&&first==a)) key(first,false);
        tick(rand()%60);
        if(row0>>a&1) key(a,false);
        if(row0>>b&1) key(b,false);
        clean();
        int A=clicks(a), B=clicks(b), c=pressed[CB], h=pressed[0x2B];
        assert(A<=1 && B<=1 && c+h<=1 && !pressed[0x31]);
        assert(!c||(!A&&!B&&!early&&gap<combo.term&&kind!=1&&kind!=2)); // the combo alone
        assert(!h||(!B&&kind==1));                                       // a chord uses up its second button (a may have clicked: Live mode or a drag)
        assert(c||h||(A&&B));                                            // else both do their own job
        hits+=c; chorded+=h; plain+=!c&&!h;
    }
    assert(hits>5000 && chorded>5000 && plain>5000);
}

static void left_edges(int n,int first_gap){ // n clicks, evenly spaced, each long enough to register
    int e=edges-2*n; assert(e>=0);
    if(e) assert(edge_t[e]-edge_t[e-1]>=(uint32_t)first_gap);
    for(int i=0;i<n;i++){assert(edge_t[e+2*i+1]-edge_t[e+2*i]==25); if(i) assert(edge_t[e+2*i]-edge_t[e+2*i-1]==35);}
}
static void multi_click(void){
    for(int n=2;n<=3;n++){
        uint16_t kc=n==2?AP_DBLCLK:AP_TPLCLK;
        setup(); keys[TL]=kc;
        tap(TL); tick(200); assert(downs[0]==n && edges==2*n); left_edges(n,0); clean();
        // The pointer rests during a nudge and catches up afterwards. Real movement is not held.
        setup(); keys[TL]=kc;
        key(TL,true); ball(1,0,6); assert(!px); tick(200); assert(px==6 && downs[0]==n); up(TL); clean();
        seen(); key(TL,true); ball(4,0,3); assert(px==12); ball(4,0,3); assert(px==24); up(TL); clean();
        // Other buttons work meanwhile. A second press of the key while it runs adds nothing.
        setup(); keys[TL]=kc;
        key(TL,true); tick(10); key(BR,true); assert(host==(1|4)); up(BR); key(TL,false); key(TL,true); up(TL); tick(200); assert(downs[0]==n && downs[2]==1); clean();
        // From a chord on the left button itself, from rest and in a drag that lets go early, from a combo, from a tap dance.
        setup(); dyn.hc[5]=(ap_hc_t){.hold_btn=BL,.trigger_mask=1<<TL,.out=kc}; dyn.hc[2].hold_btn=AP_HC_UNUSED;
        down(BL); tap(TL); tick(200); up(BL); clean(); assert(downs[0]==n); left_edges(n,0);
        down(BL); roll(9); assert(host==1); tick(300); tap(TL); tick(200); assert(!host); up(BL); clean(); assert(downs[0]==2*n+1);
        setup(); pair(0,TL,TR,kc); key(TL,true); key(TR,true); tick(200); up(TL); up(TR); clean(); assert(downs[0]==n && !downs[4] && !other);
        setup(); keys[TL]=TD(1); dyn.td[0].tap=KC_A; dyn.td[0].double_tap=kc;
        tap(TL); tap(TL); tick(500); clean(); assert(downs[0]==n && !other);
        // Left held but not sent yet (AJ's Smart left button): only the clicks, not one more.
        setup(); keys[TL]=kc; down(BL); tap(TL); tick(200); up(BL); clean(); assert(downs[0]==n);
        // Left held in a drag, or locked: it lets go, then clicks, and is not down afterwards.
        setup(); keys[TL]=kc; down(BL); roll(9); assert(host==1); tap(TL); tick(200); assert(!host && downs[0]==1+n); left_edges(n,35); ball(3,0,4); up(BL); clean(); assert(downs[0]==1+n);
        setup(); keys[TL]=kc; lock(BL); assert(host==1); tap(TL); assert(!cl_lock); tick(200); assert(!host && downs[0]==1+n); left_edges(n,35); clean();
        // The same when the clicks come from another button's chord, a combo or a tap dance while left waits.
        for(int via=0;via<3;via++) for(int mode=1;mode<3;mode++){
            setup(); dyn.hc_host[BL]=mode; dyn.hc[1].hold_btn=dyn.hc[2].hold_btn=AP_HC_UNUSED;
            if(via==0){dyn.hc[5]=(ap_hc_t){.hold_btn=TRR,.trigger_mask=1<<TL,.out=kc}; down(TRR);}
            if(via==1) pair(0,TL,TR,kc);
            if(via==2){keys[TL]=TD(1); dyn.td[0].tap=kc;}
            down(BL); key(TL,true); if(via==1){key(TR,true); up(TR);} up(TL); tick(450); up(BL); if(via==0) up(TRR);
            clean(); assert(downs[0]==n+(via&&mode==1)); // Smart left was already sent when the combo or dance button went down
        }
        // A dance that only contains the clicks and turns out to be a plain tap leaves the waiting left click alone.
        for(int mode=1;mode<3;mode++){
            setup(); dyn.hc_host[BL]=mode; keys[TL]=TD(1); dyn.td[0].tap=KC_A; dyn.td[0].double_tap=kc; dyn.hc[2].hold_btn=AP_HC_UNUSED;
            down(BL); tick(100); tap(TL); tick(400); up(BL); clean(); assert(pressed[KC_A]==1 && downs[0]==1);
        }
        // Click Lock during the clicks with left held: the lock wins and holds.
        for(int at=0;at<150;at+=4){
            setup(); keys[TL]=kc; dyn.hc_host[BL]=HC_MODE_LIVE; down(BL); key(TL,true); tick(at); tap(KR); up(TL); up(BL); tick(200); assert(host==1 && cl_lock==1); tap(BL); clean();
        }
        // Pressed again right after it finished: still a full gap between clicks.
        setup(); keys[TL]=kc; key(TL,true); key(TL,false); tick(60*n-34); key(TL,true); tick(300); up(TL); assert(downs[0]==2*n); left_edges(2*n,0); clean();
        // Left released while the clicks run: they are not cut short.
        setup(); keys[TL]=kc; dyn.hc_host[BL]=HC_MODE_LIVE; down(BL); assert(host==1); key(TL,true); tick(45); key(BL,false); tick(200); up(TL); assert(downs[0]==1+n); left_edges(n,35); clean();
        // Left pressed for real while they run: the real press wins and its release lifts it. Never stuck.
        for(int at=0;at<150;at+=4){
            setup(); keys[TL]=kc; dyn.hc_host[BL]=HC_MODE_LIVE;
            key(TL,true); tick(at); key(BL,true); tick(300); assert(host==1); up(TL); up(BL); assert(!host); clean();
            setup(); keys[TL]=kc; key(TL,true); tick(at); tap(KR); tick(200); assert(!cl_lock); up(TL); clean(); assert(downs[0]==n); // Click Lock ignores them
            setup(); keys[TL]=kc; key(TL,true); tick(at); USB_DRIVER.state=USB_SUSPENDED; tick(20); USB_DRIVER.state=USB_ACTIVE; tick(1); assert(!host); up(TL); clean();
        }
    }
}
// Random input. Once every button is up, only locked clicks may still be down, and Click Lock clears those.
static void fuzz(void){
    srand(22);
    for(int n=0;n<20000;n++){
        setup();
        if(n&1){keys[KR]=KC_MUTE; chords(AP_CLICK_LOCK);}
        if(n&2){keys[TLL]=TD(3); dyn.td[2].hold=MS_BTN4;}
        if(n&4) dyn.hc_hold_term=30;
        for(int c=0;c<8;c++) dyn.hc_host[c]=rand()%3|(rand()&4);
        if(n&8) keys[TL]=TD(0);
        if(n&64) for(int i=0;i<6;i++) pair(i,rand()%8,rand()%8,(uint16_t[]){KC_A,MS_BTN1,AP_CLICK_LOCK,AP_CRUISE,AP_DBLCLK,TD(3)}[i]);
        if(n&128) keys[BR]=AP_TPLCLK;
        combo.term=15+rand()%80; combo_sanitize();
        if(n&16) keys[KL]=AP_CRUISE;
        else if(n&32) dyn.hc[20]=(ap_hc_t){.hold_btn=TRR,.trigger_mask=1<<KL,.out=AP_CRUISE};
        for(int s=0;s<25;s++){
            int c=rand()%8;
            if(rand()%5==0) roll(rand()%5-2);
            else if(rand()%6==0){for(int i=0;i<30;i++){turn(c&1,(c&2)?20:-20);} assert(!cruise_on||abs(cruise_level)<15);}
            else if(rand()%40==0) swapped=!swapped;
            else key(c,!(row0>>c&1));
            tick(rand()%3?rand()%15:rand()%260);
        }
        for(int c=0;c<8;c++) if(row0>>c&1) key(c,false);
        tick(600);
        assert(host==cl_lock);
        bool was=cruise_on;
        seen(); tick(700); assert(was||!sv);                 // nothing scrolls on its own unless cruise is on
        if(was){int o=other; tap(TL); assert(!cruise_on && other==o); seen(); tick(700); assert(!sv);}
        better_dragscroll_set_toggled(false);
        swapped=false; tick(1);
        keys[KR]=AP_CLICK_LOCK; tap(KR); clean();
    }
}
int main(void){
    each_button();
    release_all();
    other_order();
    lock_beats_chords();
    tap_dances();
    lock_key_with_chords();
    chord_output();
    hands();
    usb();
    hand_switch_while_held();
    keys_after_sleep();
    reboot_waits_for_bottom_left();
    drag_scroll_with_lock();
    cruise();
    cruise_noise();
    cruise_stops();
    counter();
    combos();
    combo_timing();
    combo_drag();
    combo_rules();
    combo_storage();
    combo_one_result();
    multi_click();
    fuzz();
    puts("v23 click lock, cruise scroll, chord counter, combo, multi-click, sleep and reboot checks passed");
}
C
${CC:-cc} -std=c11 -g -Wall -Wno-unused-function -fsanitize=undefined,address -fno-sanitize-recover=undefined -I"$src" -I"$tmp" "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
