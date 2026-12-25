// Free-ball gestures inside the firmware: guards, actions, practice mode, circle to scroll, VIA and storage.
// The detector itself is tested in test_gestures.c.
#include <math.h>
#include "test_model.h"
#define PRE setup(); swapped=false; ap.orientation=0; ploopyvia_config.pointer_invert_h=ploopyvia_config.pointer_invert_v=0; keyboard_config.dpi_config=1; gesture_defaults(); tick(700)

/* ---- drawing with the ball ---- */
static double bx, by, cx, cy; // ball position in mil, and what was sent of it, in counts
static double turn_deg;       // the whole drawing turned clockwise
static int    dpi(void){return dpi_array[keyboard_config.dpi_config];}
static void ball_to(double x,double y){
    double a=turn_deg*M_PI/180, u=x*cos(a)-y*sin(a), v=x*sin(a)+y*cos(a);
    long wx=lround(u*dpi()/1000), wy=lround(v*dpi()/1000);
    ball_x+=wx-(long)cx; ball_y+=wy-(long)cy; cx=wx; cy=wy; bx=x; by=y;
    tick(1);
}
static void line(double dx,double dy,int n){double x=bx,y=by; for(int i=1;i<=n;i++){double t=(double)i/n,u=t*t*(3-2*t); ball_to(x+dx*u,y+dy*u);}}
static double phase; // where on the circle, so that one call carries on from the last
static void from_rest(void){bx=by=cx=cy=phase=0;}
static void circles(double loops,int dir,int each){ // 0.5 inch across, `each` ms a loop
    double x=bx-250+250*cos(phase),y=by+250*sin(phase),a=phase; int n=lround(loops*each);
    for(int i=1;i<=n;i++){phase=a+dir*2*M_PI*i/each; ball_to(x+250-250*cos(phase),y-250*sin(phase));}
}
// The shape alone: no rest before or after. Upright on the ball.
static void shape(int g){
    static const int ux[]={0,0,-1,1}, uy[]={-1,1,0,0};
    if(g<=BG_CCW) circles(2.05,g==BG_CW?1:-1,400);
    else if(g<=BG_WIGGLE_H) for(int i=0;i<6;i++){double d=(i?600:300)*(i&1?-1:1); line(g==BG_WIGGLE_H?d:0,g==BG_WIGGLE_V?d:0,110);}
    else for(int i=0;i<4;i++){double d=500*(i&1?-1:1); line(d*ux[g-BG_OUT_UP],d*uy[g-BG_OUT_UP],120);}
}
static void draw(int g){from_rest(); shape(g); tick(170);} // 170 ms: decided, and the next one may start
static void set8(uint8_t id,uint8_t v){uint8_t d[4]={v}; assert(gesture_via(id,d,true));}
static void assign(int g,bool on,uint16_t key){
    uint8_t a[4]={g,0,on}, b[4]={g,1,key>>8,key};
    assert(gesture_via(171,a,true) && gesture_via(171,b,true));
}
static void assign_all(void){for(int g=0;g<BG_COUNT;g++) assign(g,true,0x04+g); tick(200);} // changing a setting starts a new pause
static int  keys_sent(void){int n=0; for(int i=0;i<BG_COUNT;i++) n+=pressed[4+i]; return n;}
static bool only(int g){return keys_sent()==1 && pressed[4+g]==1;}
static void clear(void){memset(pressed,0,sizeof pressed); other=0; seen(); tick(450);}

static void actions(void){
    PRE;
    for(int g=0;g<BG_COUNT;g++) draw(g);
    assert(!keys_sent() && !other);                        // off by default
    for(int g=0;g<BG_COUNT;g++) assign(g,false,4+g);
    for(int g=0;g<BG_COUNT;g++) {draw(g); tick(400);}
    assert(!other);                                        // assigned, but switched off
    for(int p=0;p<5;p++) for(int g=0;g<BG_COUNT;g++){      // each DPI preset
        keyboard_config.dpi_config=p; assign(g,true,4+g); clear();
        draw(g); assert(only(g) && !keydown[4+g]);         // pressed and let go
        assert(px==(long)cx && py==(long)cy);              // the pointer went where the ball went
        assign(g,false,4+g);
    }
    assign(BG_CW,true,0); clear(); draw(BG_CW); assert(!other); // on, nothing assigned
    assign(BG_CW,true,TD(0)); clear(); draw(BG_CW); tick(300); assert(ds_state.toggled); better_dragscroll_set_toggled(false); // any key works, drag scroll too
    clean();
}

static void directions(void){
    PRE; assign_all();
    for(int o=0;o<8;o++) for(int hand=0;hand<2;hand++) for(int g=0;g<BG_COUNT;g++){ // device turned, either hand
        ap.orientation=o; swapped=hand; turn_deg=-45*o; tick(1); clear();
        draw(g); assert(only(g));
    }
    ap.orientation=0; swapped=false; turn_deg=0;
    // Invert X / Y: what counts is where the pointer goes. The ball below is rolled the opposite way on that axis.
    static const int seen_as[3][BG_COUNT]={
        {BG_CCW,BG_CW,BG_WIGGLE_V,BG_WIGGLE_H,BG_OUT_UP,BG_OUT_DOWN,BG_OUT_RIGHT,BG_OUT_LEFT},   // X
        {BG_CCW,BG_CW,BG_WIGGLE_V,BG_WIGGLE_H,BG_OUT_DOWN,BG_OUT_UP,BG_OUT_LEFT,BG_OUT_RIGHT},   // Y
        {BG_CW,BG_CCW,BG_WIGGLE_V,BG_WIGGLE_H,BG_OUT_DOWN,BG_OUT_UP,BG_OUT_RIGHT,BG_OUT_LEFT}};  // both = upside down
    for(int k=1;k<4;k++) for(int g=0;g<BG_COUNT;g++){
        ploopyvia_config.pointer_invert_h=k&1; ploopyvia_config.pointer_invert_v=k>>1; clear();
        draw(g); assert(only(seen_as[k-1][g]));
    }
    // And the pointer agrees: after half of an "up", it is above where it started.
    ploopyvia_config.pointer_invert_h=0; ploopyvia_config.pointer_invert_v=1; clear();
    from_rest(); line(0,500,100); assert(py<0); line(0,-500,100); line(0,500,100); line(0,-500,100); tick(170); assert(only(BG_OUT_UP));
    PRE;
}

/* ---- guards: each one alone stops every gesture ---- */
static void turn_knob(int g,int w){ // the ball draws while a knob turns
    from_rest();
    for(int i=1;i<=820;i++){double a=(g==BG_CW?1:-1)*2*M_PI*i/400; angle[w]=(angle[w]+2)%5760; ball_to(250-250*cos(a),-250*sin(a));}
    tick(170);
}
static void guards(const char *only_this){
    #define G(n) if(!only_this||!strcmp(only_this,n))
    for(int g=0;g<BG_COUNT;g++){
        PRE; assign_all(); draw(g); assert(only(g)); clear();
        G("button")   {row0=1<<KL; tick(5); draw(g); assert(!keys_sent()); row0=0; tick(5); clear(); draw(g); assert(only(g)); clear();}
        G("locked")   {mk=report.buttons=4; tick(5); draw(g); assert(!keys_sent()); mk=report.buttons=0; clear();} // a mouse button down, no switch pressed
        G("drag")     {better_dragscroll_set_toggled(true); tick(5); draw(g); assert(!keys_sent()); better_dragscroll_set_toggled(false); clear();}
        G("drag")     {better_dragscroll_momentary(true); tick(5); draw(g); assert(!keys_sent()); better_dragscroll_momentary(false); clear();}
        G("sniper")   {ds_state.sniper_a_enabled=true; tick(5); draw(g); assert(!keys_sent()); ds_state.sniper_a_enabled=false; clear();}
        G("cruise")   {ap_cruise_toggle(); tick(5); draw(g); assert(!keys_sent()); ap_cruise_stop(); clear();}
        G("knob") if(g<=BG_CCW) for(int w=0;w<2;w++) {turn_knob(g,w); assert(!keys_sent()); clear();}
        G("busy")     {dyn.td[2].term=2000; dyn.td[2].tap=0x20; dyn.td[2].double_tap=0x21; keys[KR]=TD(3); down(KR); up(KR); tick(500); // waiting for a second tap
                       draw(g); assert(!keys_sent()); tick(2000); assert(pressed[0x20]==1); clear();}
        G("release")  {down(KL); up(KL); clear(); down(KL); up(KL); tick(200); memset(pressed,0,sizeof pressed); draw(g); assert(!keys_sent()); clear();} // 0.2 s after a button
        // A button in the middle: the gesture does not carry on after it.
        from_rest(); if(g<=BG_CCW){circles(1,g==BG_CW?1:-1,400); down(KL); up(KL); circles(1.05,g==BG_CW?1:-1,400); tick(170); assert(!keys_sent());}
        clear();
    }
    clean();
}
// Every way a button can be "in use" that ap_hc_busy knows of, one at a time.
static void busy(void){
    PRE; assert(!ap_hc_busy());
    #define B(name,var,on,off) var=on; assert(ap_hc_busy()); var=off; assert(!ap_hc_busy());
    B("held",hc_held,1,0) B("pend",hc_pend,1,0) B("sub",hc_sub_mask,1,0) B("out",hc_out,5,0) B("tap",hc_tap_kc,5,0) B("up",hc_pend_up_mask,1,0)
    B("combo",cb_new,3,AP_HC_UNUSED) B("combo wait",cb_temp,1,0) B("lock",cl_lock,1,0) B("clicks",mc_n,2,0)
    for(int i=0;i<=AP_TD_COUNT;i++){dance[i].count=1; assert(ap_hc_busy()); dance[i].count=0;}
    // The real things: a Hold-Chord output and a combo held down.
    down(BL); assert(ap_hc_busy()); down(TLL); assert(ap_hc_busy()); up(TLL); up(BL); clean(); assert(!ap_hc_busy());
}

static uint32_t be32(uint8_t *d){return (uint32_t)d[0]<<24|d[1]<<16|d[2]<<8|d[3];}
static void practice(void){
    PRE; uint8_t d[32]={0};
    for(int g=0;g<4;g++) assign(g,true,4+g); // four on, four off: all are watched, none fires
    set8(172,1);                             // circle to scroll is on too
    set8(173,1); tick(5000);
    assert(gesture_via(174,d,false) && d[16]==BG_NONE && be32(d+17)==5 && be32(d+21)==0);
    int want[BG_COUNT]={0};
    for(int n=0;n<3;n++) for(int g=n;g<BG_COUNT;g++){draw(g); tick(400); want[g]++;}
    from_rest(); circles(6,1,400); tick(200); want[BG_CW]++;     // keeps circling: one double circle, no scrolling
    assert(px && !sv && !notches && !other);
    tick(7000); memset(d,0,sizeof d);
    assert(gesture_via(174,d,false) && d[16]==BG_CW && be32(d+21)>=7 && be32(d+21)<=9 && be32(d+17)>20);
    for(int g=0;g<BG_COUNT;g++) assert(d[2*g]==0 && d[2*g+1]==want[g]);
    gest_n[BG_CW]=65535; draw(BG_CW); tick(400); assert(gest_n[BG_CW]==65535); // stops, does not start over
    // A replug: still practice mode, counts start again.
    gest=(ap_gesture_t){0}; memset(gest_n,9,sizeof gest_n); gesture_load(); assert(gest.practice==1 && gest.on==0x0F && !gest_n[3]);
    draw(BG_CW); assert(!other); gesture_via(174,d,false); assert(d[1]==1);
    gesture_via(174,d,true); gesture_via(174,d,false); assert(d[1]==0 && d[16]==BG_NONE && be32(d+17)==0); // reset
    set8(173,0); set8(172,0); clear(); draw(BG_CW); assert(only(BG_CW)); // off: works for real
    clean();
}

static void circle_scroll(void){
    PRE; assign_all(); set8(172,1);
    for(int dir=-1;dir<=1;dir+=2) for(int host_kind=0;host_kind<7;host_kind++){
        os=host_kind==0?OS_MACOS:host_kind==1||host_kind>4?OS_WINDOWS:host_kind==2?OS_LINUX:OS_WINDOWS;
        ap.host_os=host_kind==3?AP_OS_MAC:0;     // Mac behind SterlingKey: looks like Windows, Host OS says macOS
        ap.hires=host_kind==4?2:0;               // Never smooth, behind an adapter: 1-unit notches
        if(host_kind==5){ap.hires=2; ap.host_os=AP_OS_PC;} // whole notches on Windows
        ap.drag_lines=host_kind==6;              // the same, through "Line by line"
        ap.mac_scroll_pace=20;
        clear(); from_rest(); circles(2.1,dir,400);
        assert(px==(long)cx && py==(long)cy && !sv);        // still an ordinary pointer
        circles(0.3,dir,400); long fx=px,fy=py; circles(3,dir,400); tick(1);
        assert(px==fx && py==fy && !keys_sent());            // pointer holds still, no action
        bool whole=host_kind==0||host_kind>2, unit1=host_kind==0||host_kind==3||host_kind==4;
        long n=unit1?sv:sv/120;
        assert((n>0)==(dir<0) && labs(n)>=34 && labs(n)<=39); // 12 a circle: clockwise is down
        if(whole){assert(biggest==(unit1?1:120) && sv%(unit1?1:120)==0);} else assert(biggest<60);
        if(unit1) for(int i=1;i<notches;i++) assert(notch_t[i]-notch_t[i-1]>=20);
        long s=sv; tick(400); assert(sv==s && !keys_sent()); // stops with the ball
        line(300,0,200); assert(px>fx+100);                  // and the pointer is back
    }
    ap.hires=ap.host_os=0; ap.drag_lines=false; os=OS_MACOS;
    clear(); draw(BG_CW); assert(only(BG_CW) && !sv);        // two circles and a stop: the action
    clear(); from_rest(); circles(2.05,1,400); line(900,0,200); tick(200); assert(only(BG_CW) && !sv); // or straight off
    clear(); from_rest(); circles(4,1,400); assert(sv); long s=sv, x=px; line(2500,0,300); assert(px>x+500 && labs(sv-s)<=4 && !keys_sent()); // a straight line ends scrolling; the corner into it is a quarter turn, 3 notches
    // A button ends it at once, without an action.
    clear(); from_rest(); circles(4,1,400); assert(sv); s=sv; x=px; down(KL); up(KL); circles(2.3,1,400); assert(sv==s && labs(px-x)>50 && !keys_sent()); clear();
    // Or while it is still undecided.
    from_rest(); circles(1.95,1,400); down(KL); up(KL); tick(300); assert(!keys_sent() && !sv); clear();
    // Faster than the Mac pace allows: the surplus is dropped, so turning back scrolls back at once.
    ap.mac_scroll_pace=120; from_rest(); circles(6,1,250); s=sv; assert(s<0 && s>-16); circles(.4,-1,400); assert(sv>s); ap.mac_scroll_pace=20; tick(300); clear();
    // Reversing scrolls back.
    from_rest(); circles(4,1,400); s=sv; circles(2,-1,400); assert(sv>s+10); clear();
    assign(BG_CW,false,4); draw(BG_CW); assert(!keys_sent()); clear(); from_rest(); circles(4,1,400); assert(sv); // scrolling needs no action
    clear(); clean();
}

static void via_and_storage(void){
    PRE; uint8_t d[8];
    for(int g=0;g<BG_COUNT;g++) assign(g,g&1,0x7E40+g);
    for(int g=0;g<BG_COUNT;g++){
        d[0]=g; d[1]=0; gesture_via(171,d,false); assert(d[2]==(g&1));
        d[1]=1; gesture_via(171,d,false); assert(d[2]==0x7E && d[3]==0x40+g);
    }
    ap_gesture_t was=gest;
    for(int g=0;g<256;g++) for(int f=0;f<256;f++) if(g>=BG_COUNT||f>1){d[0]=g; d[1]=f; d[2]=d[3]=0xFF; assert(gesture_via(171,d,true));} // junk from the host changes nothing
    assert(!memcmp(&was,&gest,sizeof gest) && !gesture_via(170,d,false) && !gesture_via(175,d,false));
    // Kept over a restart, and the last byte is 0.
    gest=(ap_gesture_t){0}; gesture_load(); assert(!memcmp(&was,&gest,sizeof gest) && !ee[AP_COMBO_ADDR-1]);
    // Any changed byte: everything off, and nothing is written.
    for(int i=0;i<(int)sizeof gest;i++) for(int b=0;b<8;b++){
        uint8_t keep[sizeof ee]; ee[AP_GESTURE_ADDR+i]^=1<<b; memcpy(keep,ee,sizeof ee);
        gesture_load(); assert(!gest.on && !gest.scroll && !gest.practice && !gest.key[3] && !memcmp(keep,ee,sizeof ee));
        ee[AP_GESTURE_ADDR+i]^=1<<b;
    }
    PRE;
}

int main(int argc,char **argv){
    if(argc>1 && !strcmp(argv[1],"busy")) busy();
    guards(argc>1?argv[1]:NULL);
    if(argc>1) return 0;
    busy();
    actions();
    directions();
    practice();
    circle_scroll();
    via_and_storage();
    puts("gesture guards, actions, directions, practice mode, circle to scroll and VIA checks passed");
}
