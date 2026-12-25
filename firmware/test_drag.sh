#!/bin/sh
# Compile the firmware Hold-Chord state machine with simulated QMK events.
set -eu
cd "$(dirname "$0")"
src=keyboards/ploopyco/aplus_viam/keymaps/viam
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static int16_t hc_sat16/,/^}/p; /^uint16_t combo_count/,/^\/\* ---- Storage/p; /^void dyn_grow/,/^}/p' "$src/aplus_dynamic.c" > "$tmp/hosts.inc"
cat > "$tmp/test.c" <<'C'
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
typedef struct {int x,y; uint8_t buttons;} report_mouse_t;
typedef struct {int col,row;} pos;
typedef struct {struct {pos key; int type,time; bool pressed;} event; int keycode;} keyrecord_t;
typedef struct {bool pressed,finished; int count;} tap_dance_state_t;
#define APLUS_DYN_OFFSET 64
#define EECONFIG_USER_DATA_SIZE 1056
#define AP_MOTION_OFFSET 1022
#include "aplus_dynamic.h"
static uint8_t ee[EECONFIG_USER_DATA_SIZE];
static void eeconfig_read_user_datablock(void *d,int at,size_t n){assert(at+n<=sizeof(ee));memcpy(d,ee+at,n);}
static void eeconfig_update_user_datablock(const void *s,int at,size_t n){assert(at+n<=sizeof(ee));memcpy(ee+at,s,n);}
ap_dyn_t dyn;
enum {KEY_EVENT=0, KC_NO=0, KC_TRNS=1, MS_BTN2=210, MS_BTN5=213};
#define TD(i) (0x5700+(i))
#define QK_TAP_DANCE_GET_INDEX(k) ((k)&255)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MAKE_COMBOEVENT(down) {.pressed=(down),.type=1}
#define pgm_read_byte(p) (*(p))
static uint16_t now=100;
#define timer_read() now
#define timer_read32() 100
#define timer_elapsed(t) ((uint16_t)(now-(t)))
#define timer_elapsed32(t) (100-(t))
#define matrix_get_row(r) 1
#define is_swap_hands_on() false
pos hand_swap_config[1][8];
bool ap_hc_mirror(void){return true;}
void ap_hand_changed(void){}
void ap_led_hc_flash(void){}
void ap_hc_drag_set(bool on){assert(!on);}
void ap_hc_ball_rate_cfg(ap_ball_rate_t *cfg){assert(0);}
static int events;
static keyrecord_t sent[16];
void action_tapping_process(keyrecord_t r){assert(events<16);sent[events++]=r;}
static tap_dance_state_t dance;
tap_dance_state_t *tap_dance_get_state(int idx){assert(idx==3);return &dance;}
void preprocess_tap_dance(int kc,keyrecord_t *r){assert(r->event.pressed);dance.finished=true;}
// Click Lock and cruise scroll are tested in test_v22.sh. No mouse button reaches the report here.
bool ap_cruise_stop(void){return false;}
enum {MS_BTN1=209};
#define IS_MOUSEKEY_BUTTON(k) ((k)>=MS_BTN1 && (k)<=MS_BTN1+7)
static report_mouse_t pointing_device_get_report(void){return (report_mouse_t){0};}
static void pointing_device_set_report(report_mouse_t r){(void)r;}
static void pointing_device_send(void){}
static uint8_t pointing_device_handle_buttons(uint8_t b,bool on,int i){(void)on;(void)i;return b;}
static void mousekey_on(int k){(void)k;}
static void mousekey_off(int k){(void)k;}
static void register_code(int k){(void)k;assert(0);}
static void unregister_code(int k){(void)k;assert(0);}
#define keypos_t pos
static uint16_t keymap_key_to_keycode(int l,pos p){(void)l;(void)p;return 0;}
#include "hosts.inc"

static bool button(int col, int code, bool down) {
    keyrecord_t r={.event={.key.col=col,.pressed=down}};
    return ap_hc_pre_process(code,&r);
}

// v19 -> v20: the first 446 bytes and the motion profiles survive, new slots are off, last slot is usable.
static void test_grow(void) {
    uint8_t old[EECONFIG_USER_DATA_SIZE];
    for (unsigned i=0;i<sizeof(ee);i++) old[i]=ee[i]=i*7+3;
    dyn_grow();
    assert(!memcmp(ee,old,446) && !memcmp(ee+1022,old+446,32));
    eeconfig_read_user_datablock(&dyn,APLUS_DYN_OFFSET,sizeof(dyn));
    for (int i=32;i<AP_HC_COUNT;i++) assert(dyn.hc[i].hold_btn==AP_HC_UNUSED && !dyn.hc[i].trigger_mask && !dyn.hc[i].out && !dyn.hc[i].sub_mask);
    memset(&dyn,0,sizeof(dyn));
    for (int i=0;i<AP_HC_COUNT;i++) dyn.hc[i].hold_btn=AP_HC_UNUSED;
    dyn.hc[127]=(ap_hc_t){.hold_btn=5,.trigger_mask=1<<2,.out=42};
    assert(hc_find_btn(5,0,1<<2,true,false)==127);
    memset(&dyn,0,sizeof(dyn));
}

static void test_right_click(int col) {
    dyn.hc_host[col]=HC_MODE_SMART;
    dyn.hc_unblock_ms=50;
    dyn.hc[0]=(ap_hc_t){.hold_btn=col,.trigger_mask=1<<2,.out=42};
    dyn.hc[1]=(ap_hc_t){.hold_btn=col,.trigger_mask=AP_HC_KNOB_BIT(0),.out=5};
    report_mouse_t m={0};
    // Stationary holds never send RMB down, even after the Smart timeout.
    assert(!button(col,MS_BTN2,true));
    now+=1000;
    ap_hc_task();
    assert(!ap_hc_motion_task(&m) && !events);
    assert(!button(col,MS_BTN2,false));
    assert(events==1 && sent[0].event.pressed && sent[0].event.key.col==col);
    now+=10;
    ap_hc_task();
    assert(events==2 && !sent[1].event.pressed && sent[1].event.key.col==col);
    events=0;
    // A chord consumes the press, including motion after the child releases.
    assert(!button(col,MS_BTN2,true));
    assert(!button(2,4,true));
    assert(!button(2,4,false));
    m.x=3;
    assert(!ap_hc_motion_task(&m) && m.x==3);
    assert(!button(col,MS_BTN2,false));
    assert(events==2 && sent[0].keycode==42 && sent[0].event.pressed &&
           sent[1].keycode==42 && !sent[1].event.pressed);
    events=0;
    assert(!button(col,MS_BTN2,true));
    uint8_t host;
    assert(ap_hc_knob_lookup(0,&host)==5 && host==col);
    ap_hc_knob_commit(host,false);
    assert(!ap_hc_motion_task(&m) && !events);
    assert(!button(col,MS_BTN2,false) && !events);
    assert(!hc_pend_up_mask && !hc_held && !drag_hosts && !hc_deferred);
    dyn.hc_unblock_ms=0;
}

int main(void) {
    test_grow();
    test_right_click(4);
    test_right_click(1);
    dyn.hc[0]=(ap_hc_t){.hold_btn=1,.trigger_mask=AP_HC_BALL_BIT(0),.out=4};
    dyn.hc[1]=(ap_hc_t){.hold_btn=1,.trigger_mask=AP_HC_KNOB_BIT(0),.out=5};
    dyn.td[2].tap=MS_BTN5;
    for(int mode=0;mode<=2;mode++) for(int i=0;i<=4;i++){
        dyn.hc_host[1]=mode|4|8; // saved early release and scroll
        int code=i==4?TD(3):MS_BTN2+i;
        keyrecord_t r={.event={.key.col=1,.pressed=true}};
        assert(ap_hc_pre_process(code,&r)==(code!=MS_BTN2));
        dance=(tap_dance_state_t){.pressed=true,.count=1};
        report_mouse_t m={0};
        assert(!ap_hc_motion_task(&m) && !dance.finished && !events);
        m.x=1; m.y=-60;
        assert(!ap_hc_motion_task(&m) && m.x==1 && m.y==-60);
        assert(dance.finished==(i==4));
        assert(events==(code==MS_BTN2));
        if(events) assert(sent[0].event.key.col==1 && sent[0].event.pressed);
        assert(!ap_hc_motion_task(&m) && events==(code==MS_BTN2));
        uint8_t host;
        assert(ap_hc_knob_lookup(0,&host)==5);
        ap_hc_knob_commit(host,false);
        assert(events==(code==MS_BTN2));
        events=0;
        r.event.pressed=false;
        assert(ap_hc_pre_process(code,&r));
        assert(!drag_hosts && !hc_held && !hc_deferred);
    }
    keyrecord_t other={.event={.key.col=1,.pressed=true}};
    assert(!ap_hc_pre_process(MS_BTN2-1,&other));
    assert(!drag_hosts && hc_deferred);
}
C
cc -std=c11 -I"$src" "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
echo 'MB2–5 drag checks passed'
