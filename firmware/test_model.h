// A small model of QMK around the real firmware code that test_model.sh cuts out. Included by test_v22.sh and test_gestures.sh.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {int16_t x,y,h,v; uint8_t buttons;} report_mouse_t;
typedef struct {int col,row;} pos;
typedef struct {struct {pos key; int type; uint16_t time; bool pressed;} event; uint16_t keycode; struct {uint8_t count;} tap;} keyrecord_t;
typedef struct {bool pressed,finished; uint8_t count;} tap_dance_state_t; // 8 bits as in QMK: a knob can tap a dance hundreds of times
#define APLUS_DYN_OFFSET 64
#define EECONFIG_USER_DATA_SIZE 1056
#include "aplus_dynamic.h"
#include "aplus_motion.h"
#if __has_include("aplus_gesture.h") // not in v23 and older
#    include "aplus_gesture.h"
#endif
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
uint32_t ms=1000;
#define timer_read() ((uint16_t)ms)
#define timer_read32() ms
#define timer_elapsed(t) ((uint16_t)(ms-(t)))
#define timer_elapsed32(t) (ms-(t))
static uint8_t row0;
static bool swapped;
#define mirror ap.combo_mirror // the option of v23 and older
#define matrix_get_row(r) row0
#define is_swap_hands_on() swapped
#define keypos_t pos
#define PROGMEM
#define MATRIX_ROWS 2
#define MATRIX_COLS 8
#include "hands.inc"
static void swap_hands_on(void){swapped=true;}
static void swap_hands_off(void){swapped=false;}
bool ap_hc_mirror(void);
void ap_led_hc_flash(void){}
void ap_hc_drag_set(bool on){(void)on;}
void ap_hc_ball_rate_cfg(ap_ball_rate_t *c){*c=(ap_ball_rate_t){.thresh=40,.speed_low=200,.speed_high=2000,.curve=10};}
bool ap_os_repeat_ok(uint16_t k){(void)k; return false;}
void ap_wheel_notch(uint16_t k);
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
static FILE *trace_to; // every report and key, for test_gestures_trace.c
static void host_mouse_send(report_mouse_t *r){
    if(USB_DRIVER.state!=USB_ACTIVE) return;
    if(trace_to) fprintf(trace_to,"%u %d %d %d %d %d\n",ms,r->buttons,r->x,r->y,r->v,r->h);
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
        if(trace_to) fprintf(trace_to,"key %u %d %d\n",ms,k,on);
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
static uint16_t knob_keys[4]={MS_WHLU,MS_WHLD,KC_VOLD,KC_VOLU}; // L up, L down, R up, R down
static uint16_t keymap_key_to_keycode(int l,pos p){(void)l; return p.row?(p.col<4?knob_keys[p.col]:0):keys[p.col];}
#include "hosts.inc"

/* Storage: 4 KB EEPROM, with write counting for flash wear. */
#define AP_GESTURE_ADDR 3698 // config.h
#define AP_COMBO_ADDR 3720
#define AP_COUNT_ADDR 3808
#define TOTAL_EEPROM_BYTE_COUNT 4096
static uint8_t ee[4096];
static int ee_bytes;
static void eeprom_read_block(void *d,const void *at,size_t n){memcpy(d,ee+(uintptr_t)at,n);}
static void eeprom_update_block(const void *s,void *at,size_t n){
    assert((uintptr_t)at>=AP_GESTURE_ADDR && (uintptr_t)at+n<sizeof ee);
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
#include "config.inc"
static aplus_config_t ap;
bool ap_hc_mirror(void){return ap.combo_mirror;}
static int blinks;
static bool aplus_ready;
static void hand_anim_start(bool left){(void)left;}
static void ap_apply_led(void){}
static void ap_save(void){}
static int16_t sat16(int32_t v){return MIN(MAX(v,INT16_MIN),INT16_MAX);}
#define VIA_FIRMWARE_VERSION 3
void aplus_via_set(uint8_t id,uint8_t *d);
void aplus_via_get(uint8_t id,uint8_t *d);
static void blink(int n){(void)n; blinks++;}
static uint8_t app_mod, app_down;
static uint32_t app_t, ap_activity;
static void app_release(void){}
static report_mouse_t wheel_pending;
static uint16_t angle[2]; // knob positions, 5760 = one turn
static uint16_t tmag5273_get_angle(uint8_t a){return angle[a];}
static int16_t calculate_wheel_delta(uint16_t a,uint16_t b){int d=a-b; return d>2880?d-5760:d<-2880?d+5760:d;}
static uint32_t ap_scroll_t;
#define MAKE_KEYEVENT(r,c,down) (keyrecord_t){.event={.key={.col=(c),.row=(r)},.pressed=(down),.time=timer_read()}}
static void action_exec(keyrecord_t r);
static struct {uint8_t dpi_config;} keyboard_config;
static uint16_t dpi_array[]={500,800,1200,1600,2400};
static uint32_t ap_motion_t;
static bool ap_moved;
#define tap_dance_count() (1+AP_TD_COUNT)
// v24's macro space, in front of the gestures. 1129 = its start.
static uint16_t dynamic_keymap_macro_get_buffer_size(void){return AP_GESTURE_ADDR-1129;}
static uint8_t dynamic_keymap_macro_get_count(void){return 16;}
static void dynamic_keymap_macro_get_buffer(uint16_t at,uint16_t n,uint8_t *d){memcpy(d,ee+1129+at,n);}
static void dynamic_keymap_macro_set_buffer(uint16_t at,uint16_t n,uint8_t *d){memcpy(ee+1129+at,d,n);}
int16_t ap_scroll_notch(void);
#include "better_dragscroll.c"
#include "td0.inc"
static int release_after=-1; // ms until bottom left is let go while the firmware waits to reboot
static void matrix_scan(void){if(release_after>=0&&!release_after--) row0&=~1;}
#include "keymap.inc"
int16_t ap_scroll_notch(void){return notch();}
void ap_wheel_notch(uint16_t kc){add_scroll(&wheel_pending,kc,notch());}
#define AP_HAND 0x7E1C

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
    } else if(kc==AP_HAND){
        if(down){uint8_t v=!ap.left_handed; aplus_via_set(id_ap_left_handed,&v);}
    } else if(kc>=MS_WHLU&&kc<=MS_WHLR){
        if(down) ap_wheel_notch(kc);
    } else if(kc>KC_TRNS) key_code(kc,down);
}
void action_tapping_process(keyrecord_t r){process(r.keycode?r.keycode:keymap_key_to_keycode(0,r.event.key),&r);}
static void action_exec(keyrecord_t r){ // the mirroring of QMK's process_hand_swap: a release goes where its press went
    static bool was[MATRIX_ROWS][MATRIX_COLS];
    pos p=r.event.key;
    if(r.event.pressed) was[p.row][p.col]=swapped;
    if(was[p.row][p.col]) r.event.key=hand_swap_config[p.row][p.col];
    if(ap_hc_pre_process(keymap_key_to_keycode(0,r.event.key),&r)) action_tapping_process(r);
}
static int ball_x, ball_y;
static void tick(int n){
    while(n--){
        ms++;
        ap_hc_task();
        click_lock_usb_task();
        if(active>=0&&ms-tapped>(active?dyn.td[active-1].term:200)) dance_finish(active);
        report_mouse_t r={.x=ball_x,.y=ball_y,.buttons=report.buttons};
        ball_x=ball_y=0;
        ap_orient_report(&r);
        ap_motion_task(&r);
        r=pointing_device_task_aplus(pointing_device_task_better_dragscroll(r));
        report=r;
        report.buttons|=mk;
        pointing_device_send();
    }
}
static void key(int col,bool down){
    row0=down?row0|1<<col:row0&~(1<<col);
    action_exec(MAKE_KEYEVENT(0,col,down));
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
    ap.combo_mirror=true;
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
