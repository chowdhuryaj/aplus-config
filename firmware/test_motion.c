// SPDX-License-Identifier: GPL-2.0-or-later
#include "shim.h"
#include "dragscroll_straighten.c"
#include "aplus_motion.c"
#include "better_dragscroll.c"

static uint8_t cleared;
void ap_clear_drag_lines(uint8_t mask) { cleared = mask; }
void ap_motion_changed(void) { better_dragscroll_resetacc(); }

static report_mouse_t point(int x, int y, unsigned ms) {
    now += ms;
    report_mouse_t r = {.x=x,.y=y};
    motion_cursor(&r);
    return r;
}
static report_mouse_t wheel(int x, int y) {
    now += 12;
    return pointing_device_task_better_dragscroll((report_mouse_t){.x=x,.y=y});
}
int main(void) {
    memset(ee,0xAA,sizeof ee);
    motion_init(false);
    assert(writes == 1 && !memcmp(profile(),linear.v,FIELDS));
    for (int i=0; i<446; i++) assert(ee[i]==0xAA);
    assert(ee[478]==0xAA && ee[479]==0xAA);
    assert(point(-32768,32767,1).x == -32768);
    uint8_t buf[29]={1,1,11,20,33,16,30,65,2,16,65,2,35,20,90,100};
    now=UINT32_MAX-100;
    motion_via(164,buf,true);
    assert(preview && writes==1 && !saved.active);
    uint8_t info[29]={0};
    motion_via(164,info,false);
    assert(info[0] && info[1]==60 && !memcmp(info+3,buf+2,FIELDS));
    assert(gain(profile(),0)==563 && gain(profile(),400)==1024 && gain(profile(),3000)==1689);
    for(int i=0;i<240;i++) assert(point(i%2?1:-1,0,1).x==0);
    motion_reset_cursor();
    int sum=0;
    for(int i=0;i<100;i++) sum+=point(1,0,125).x;
    assert(sum>=53 && sum<=55);
    assert(point(100,0,1).x>=164);
    for(int i=0;i<100;i++) assert(point(0,0,2).x==0);
    assert(point(INT16_MAX,0,4).x==INT16_MAX);
    int32_t carry=0;
    assert(motion_knob(80,4,&carry)>80);
    better_dragscroll_momentary(true);
    for(int i=0;i<20;i++) assert(wheel(2,11).h==0);
    int h=0;
    for(int i=0;i<10;i++) h+=wheel(11,0).h;
    assert(h>0);
    for(int i=0;i<30;i++) wheel(6,6);
    assert(!locked);
    assert(reversal(&(axis_t){.sign=1},-1,2)==0);
    axis_t a={.sign=1};
    assert(reversal(&a,-2,2)==0 && reversal(&a,-2,2)==-4);
    now=started+59999; motion_tick(); assert(preview);
    now++; motion_tick(); assert(!preview && writes==1 && !locked);
    assert(!memcmp(profile(),linear.v,FIELDS));
    // Plodah returns unchanged axes even when cancel flags are true.
    drgstraight_set_sensitivity(60);
    for(int mode=0;mode<2;mode++) {
        notch=mode?120:1;
        for(int axis=0;axis<2;axis++) {
            better_dragscroll_momentary(true);
            for(int i=0;i<50;i++) wheel(axis?6:1,axis?1:6);
            report_mouse_t r=wheel(axis?26:8,axis?8:26);
            assert(!r.x && !r.y);
            if(axis) assert(drgstraight_cancel_y && !r.v && r.h>0 && cleared==AP_CANCEL_Y);
            else assert(drgstraight_cancel_x && !r.h && r.v>0 && cleared==AP_CANCEL_X);
        }
    }
    ploopyvia_config.dragscroll_straighten_sensitivity=0;
    better_dragscroll_momentary(true);
    report_mouse_t r=wheel(8,8);
    assert(r.v==120 && r.h==120);
    // Capture aggregate raw counts without changing the output or EEPROM.
    uint8_t start[29]={1};
    motion_via(165,start,true);
    assert(point(3,4,100).y==4);
    motion_via(165,info,false);
    assert(info[0] && info[4]==5 && info[12]==5);
    now+=60000;motion_tick();assert(!sample.enabled);
    motion_via(164,buf,true);
    uint8_t cancel[29]={0};
    motion_via(164,cancel,true);
    assert(!preview && writes==1);
    buf[0]=2;
    motion_via(164,buf,true);
    assert(!preview && writes==2);
    motion_init(false);
    assert(writes==2 && saved.active==1 && !memcmp(profile(),buf+2,FIELDS));
    assert(!memcmp(saved.grip[0].v,linear.v,FIELDS));
    buf[2]=0;motion_via(164,buf,true);
    assert(writes==2);
    uint8_t field[29]={1,WINDOW,0};
    motion_via(163,field,true);
    motion_via(163,field,false);
    assert(field[2]==4 && writes==3);
    field[0]=255;motion_via(163,field,true);assert(writes==3);
    ee[AP_MOTION_OFFSET+4]^=1;motion_init(false);
    assert(!saved.active && !memcmp(profile(),linear.v,FIELDS));
    puts("v17 motion, scroll, storage and trial checks passed");
}
