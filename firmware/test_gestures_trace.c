#include <math.h>
#include "test_model.h"
// A long random session on the real chord, dance, drag, knob, cruise and pointer code. Prints every report the computer
// sees. mode 0 = assigned but all off, 1 = all on, 2 = practice mode. Also compiled against v23, which has no gestures.
static uint32_t rs; static int rnd(int n){rs=rs*1664525u+1013904223u; return (rs>>8)%n;}
static void trace(int mode){
#if __has_include("aplus_gesture.h")
    for(int g=0;g<BG_COUNT;g++){uint8_t key[4]={g,1,0,0x68+g}, on[4]={g,0,mode==1}; gesture_via(171,key,true); gesture_via(171,on,true);} // F13 and up
    uint8_t practice[1]={mode==2}; gesture_via(173,practice,true);
#endif
    for(int run=0;run<300;run++){
        rs=run*7919+1; setup(); swapped=false; tick(300);
        os=rnd(4)+1; ap.host_os=rnd(3); ap.hires=rnd(3); ap.drag_lines=rnd(2); ap.orientation=rnd(8); keyboard_config.dpi_config=rnd(5);
        ploopyvia_config.pointer_invert_h=rnd(2); ploopyvia_config.pointer_invert_v=rnd(2);
        uint8_t prof[32]={2,rnd(2),5+rnd(55),5+rnd(55),5+rnd(55),2+rnd(98),5+rnd(195),rnd(100),1+rnd(8),4+rnd(36),rnd(95),rnd(12),rnd(150),rnd(150),25+rnd(175),25+rnd(175)};
        motion_via(164,prof,true); // a random motion profile: cursor shaping on
        for(int i=0;i<40;i++) switch(rnd(9)){
            case 0: {int c=rnd(8); key(c,!(row0>>c&1)); tick(rnd(60)); break;}
            case 1: for(int k=rnd(200);k--;){angle[1]=(angle[1]+rnd(30))%5760; tick(1);} break;
            case 2: for(int k=rnd(400);k--;){ball_x=rnd(41)-20; ball_y=rnd(41)-20; tick(1);} break;
            case 3: tick(rnd(900)); break;
            case 4: for(int c=0;c<8;c++) if(row0>>c&1) key(c,false); tick(400); break;
            default: for(int c=0;c<8;c++) if(row0>>c&1) key(c,false); if(ds_state.toggled) better_dragscroll_set_toggled(false); ap_cruise_stop(); tick(rnd(2)*500); // a gesture
                {double a=0; int g=rnd(8), n=300+rnd(700), amp=2+rnd(9), sx=0, sy=0;
                 for(int k=0;k<n;k++){a=k*2*M_PI/(200+50*(g&3)); int x=lround(amp*40*sin(a)), y=lround(amp*40*(g<4?1-cos(a):g&1?.05*k/n:.1*sin(a/2))); ball_x=x-sx; ball_y=y-sy; sx=x; sy=y; tick(1);}} tick(200);
        }
        for(int c=0;c<8;c++) if(row0>>c&1) key(c,false);
        tick(600); better_dragscroll_set_toggled(false); ap_cruise_stop(); ap_click_unlock(0xFF); tick(100);
    }
}

int main(int argc,char **argv){(void)argc; trace_to=stdout; trace(atoi(argv[1]));}
