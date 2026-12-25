// Left-hand mode is the mirror image of right-hand mode. Random sessions on the real chord, combo, dance, knob, cruise,
// click lock, drag scroll and gesture code. test_hands.sh runs them once per hand and compares every report and key.
//   mirror <hand> <mirror option> <kind> <runs> [seed]   one line per session: seed and hash. With a seed: that one, in full
//   switch <0|1> <kind> <runs> [seed]                    0: hands switched and straight back, 1: switched, input mirrored after it
#include <math.h>
#include "test_model.h"
#define N(a) (int)(sizeof(a)/sizeof((a)[0]))
enum {KEYS, KNOBS, REVERSED, CHORDS, KNOB_CHORDS, COMBOS, LOCK, CRUISE, DRAG, ALL};
static uint32_t rs; static int rnd(int n){rs=rs*1664525u+1013904223u; return (rs>>8)%n;}
static void via8(uint8_t id,int v){uint8_t d[4]={v}; aplus_via_set(id,d);}
static const uint8_t other_btn[8]={5,4,3,2,1,0,7,6}; // written out here, not taken from the firmware

static uint16_t any_key(int kind){
    static const uint16_t plain[]={MS_BTN1,MS_BTN2,MS_BTN3,MS_BTN4,MS_BTN5,MS_BTN1,0x04,0x05,0x06,0x07,0x08,0x2C,KC_NO,TD(1),TD(2),TD(3),TD(4)};
    int r=rnd(10);
    if(kind==LOCK||kind==ALL) if(!r) return AP_CLICK_LOCK;
    if(kind==CRUISE||kind==ALL) if(r==1) return AP_CRUISE;
    if(kind==DRAG||kind==ALL) if(r==2) return TD(0);
    if(kind==ALL){if(r==3) return AP_DBLCLK; if(r==4&&!rnd(4)) return AP_HAND;}
    return plain[rnd(N(plain))];
}
static void config(int kind){
    bool all=kind==ALL;
    setup();
    ap.led_flags=LEDF_ALL; ap.led_brightness=4;
    for(int i=0;i<AP_HC_COUNT;i++) dyn.hc[i]=(ap_hc_t){.hold_btn=AP_HC_UNUSED};
    for(int i=0;i<8;i++) {keys[i]=any_key(kind); dyn.hc_host[i]=rnd(64);}
    if(kind==LOCK) keys[rnd(8)]=AP_CLICK_LOCK;
    if(kind==CRUISE) keys[rnd(8)]=AP_CRUISE;
    static const uint16_t turn[]={MS_WHLU,MS_WHLD,MS_WHLL,MS_WHLR,0x50,0x51,KC_VOLU,KC_VOLD,TD(1),KC_NO};
    for(int i=0;i<4;i++) knob_keys[i]=rnd(3)?turn[i]:turn[rnd(N(turn))];
    for(int i=0;i<4;i++) dyn.td[i]=(ap_td_t){.tap=rnd(2)?0x10+i:MS_BTN1+rnd(5),.hold=rnd(3)?0x14+i:0,.double_tap=rnd(2)?0x18+i:0,.tap_hold=rnd(2)?0x1C+i:0,.term=100+rnd(300)};
    int chords=kind==CHORDS||kind==KNOB_CHORDS||all?6+rnd(20):0;
    for(int i=0;i<chords;i++){
        int hold=rnd(8); uint16_t t; uint8_t sub=0;
        bool knob=kind==KNOB_CHORDS?rnd(4):all&&!rnd(3);
        if(knob) t=AP_HC_KNOB_BIT(rnd(4));
        else if(all&&!rnd(5)) t=AP_HC_BALL_BIT(rnd(4));
        else {t=1<<rnd(8); if(!rnd(4)) t|=1<<rnd(8);}
        if(!rnd(4)) {sub=1<<rnd(8); if(!rnd(3)) sub|=1<<rnd(8);}
        dyn.hc[i]=(ap_hc_t){.hold_btn=hold,.sub_mask=sub,.trigger_mask=t,.out=rnd(3)?0x1F+i:any_key(kind)};
    }
    if(kind==COMBOS||all) for(int i=0,n=2+rnd(8);i<n;i++){combo.pair[i]=1<<rnd(8)|1<<rnd(8); combo.out[i]=rnd(3)?0x3A+i:any_key(kind);}
    combo.term=15+rnd(100);
    dyn.hc_hold_term=rnd(2)?0:rnd(300); dyn.hc_unblock_ms=rnd(2)?0:50+rnd(300); dyn.hc_move_thresh=1+rnd(20);
    dyn_sanitize(); combo_sanitize();
    os=1+rnd(4); ap.host_os=rnd(3); ap.hires=rnd(3); ap.drag_lines=rnd(2); ap.div_v=1+rnd(8); ap.div_h=1+rnd(8);
    ap.lowres_tick=60+rnd(300); ap.key_tick=60+rnd(300); ap.mac_scroll_pace=rnd(2)?20:rnd(60); ap.ds_timeout=rnd(4);
    ap.orientation=rnd(8);
    via8(id_ap_invert_l,rnd(2)); via8(id_ap_invert_r,kind==REVERSED||kind==CRUISE||all?rnd(2):ap.invert_l);
#if __has_include("aplus_gesture.h")
    gesture_defaults();
    if(all) for(int g=0;g<BG_COUNT;g++){uint8_t k[4]={g,1,0,0x68+g},on[3]={g,0,rnd(2)}; gesture_via(171,k,true); gesture_via(171,on,true);}
    if(all) via8(172,rnd(2));
#endif
}

// Input in right-hand terms. `flip` = the other hand is doing it: buttons and knobs on the other side, the same turn, the same ball.
static bool flip;
static bool held[8]; static uint8_t held_at[8]; // which button that really is
static int  turning[2], ball_kind, ball_t;
static uint8_t before; // held since before a hand switch: that finger is in the way of its own and the opposite button
static void push(int c){
    int p=flip?other_btn[c]:c;
    if(held[c]||(before&(1<<c|1<<other_btn[c]))) return;
    held[c]=true; held_at[c]=p; key(p,true);
}
static void let_go(int c){if(held[c]){held[c]=false; before&=~(1<<c); key(held_at[c],false);}}
static void step(void){
    for(int k=0;k<2;k++) if(turning[k]){int p=flip?1-k:k; angle[p]=(angle[p]+5760+turning[k])%5760;}
    if(ball_kind){
        static double bx,by; double a=ball_t*.0157, x,y; // 400 ms a round
        if(ball_kind==1){x=200*cos(a);y=200*sin(a);} else if(ball_kind==2){x=200*cos(a);y=-200*sin(a);} else if(ball_kind==3){x=240*sin(2*a);y=0;} else {x=ball_t*(ball_kind-6);y=ball_t*.7;}
        if(ball_t++){ball_x=(int)x-(int)bx; ball_y=(int)y-(int)by;}
        bx=x; by=y;
    }
    tick(1);
}
static void pass(int n){while(n--) step();}
static void act(int kind){
    bool knobs=kind==KNOBS||kind==REVERSED||kind==KNOB_CHORDS||kind==CRUISE||kind==LOCK||kind==ALL;
    switch(rnd(knobs?10:7)){
        case 0: case 1: case 2: case 3: {int c=rnd(8); if(held[c]) let_go(c); else push(c); break;}
        case 4: for(int c=0;c<8;c++) let_go(c); break;
        case 5: if(kind==DRAG||kind==ALL||kind==CHORDS){ball_kind=rnd(9); ball_t=0;} break;
        case 6: {int c=rnd(8); push(c); pass(rnd(60)); let_go(c); break;}
        default: turning[rnd(2)]=rnd(3)?rnd(61)-30:0;
    }
    pass(rnd(4)?rnd(80):rnd(700));
}
static void settle(void){ // everything let go and finished, so that sessions do not depend on each other
    for(int c=0;c<8;c++) let_go(c);
    turning[0]=turning[1]=ball_kind=0; tick(2500);
    better_dragscroll_set_toggled(false); ap_cruise_stop(); ap_click_unlock(0xFF); ap_multi_click_cancel();
    if(app_mod) app_mod=0;
    tick(600);
    assert(!row0 && !host && !mk && !hc_out && !hc_held && !cb_temp);
    for(int i=0;i<256;i++) assert(!keydown[i]);            // nothing stays down
}
static bool full; static char *text; static size_t size;
static void begin(void){trace_to=open_memstream(&text,&size);}
static void done(uint32_t seed){
    fclose(trace_to); trace_to=NULL;
    uint32_t h=2166136261u; for(size_t i=0;i<size;i++) h=(h^(uint8_t)text[i])*16777619u;
    if(full) fwrite(text,1,size,stdout); else printf("%u %08x %zu\n",seed,h,size);
    free(text);
}

int main(int argc,char **argv){
    bool sw=!strcmp(argv[1],"switch"); int a=2, hand=atoi(argv[a++]), opt=sw?1:atoi(argv[a++]), kind=atoi(argv[a++]), runs=atoi(argv[a++]);
    uint32_t seed=1; if(a<argc){seed=atoi(argv[a]); runs=1; full=true;}
    aplus_ready=true;
#if __has_include("aplus_gesture.h") // 145, the old option: takes any write, always reads 1, and keeps what was written for v22
    for(int v=0;v<2;v++){uint8_t d[4]={9}; via8(id_ap_combo_mirror,v); aplus_via_get(id_ap_combo_mirror,d); assert(ap.combo_mirror==v && (d[0]==1||getenv("REPORT")));}
#endif
    for(;runs--;seed++){
        rs=seed*2654435761u+kind; config(kind); via8(id_ap_combo_mirror,opt);
        flip=!sw&&hand; via8(id_ap_left_handed,flip); tick(1500);
        begin();
        for(int i=0,n=10+rnd(40);i<n;i++) act(kind);
        if(sw){
            // Buttons may be held, knobs may be turning: they go on. From here on the input is mirrored in one of the two.
            if(rnd(2)) for(int c=0;c<8;c++) let_go(c);
            for(int k=0;k<2;k++) if(held[6+k]) let_go(6+k); // a knob cannot be turned with its button held under the other hand
            pass(rnd(3)?0:rnd(300));
            ap_click_unlock(0xFF); ap_cruise_stop(); // the switch does this too (test_v22.sh), but two switches do it 1 ms sooner than one
            tick(4); // the knobs are read every 4 ms: what they turned so far has been seen
            via8(id_ap_left_handed,!hand);
            tick(1); via8(id_ap_left_handed,hand); tick(1); // the last switch at the same moment in both
            flip=hand; before=row0;
            for(int i=0,n=10+rnd(40);i<n;i++){
                for(int c=0;c<8;c++) if((before>>c&1)&&!rnd(3)) let_go(c);
                act(kind);
            }
        }
        done(seed);
        settle();
    }
}
