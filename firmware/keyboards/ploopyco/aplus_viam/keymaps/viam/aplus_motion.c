// SPDX-License-Identifier: GPL-2.0-or-later
// Profiles live after the hold-chords at the end of the user block. All wire fields
// are bytes. Keep the limits, curve and field order in sync with via.js.
#include QMK_KEYBOARD_H
#include "aplus_motion.h"
#include <string.h>
#include <stdlib.h>

enum { FINE, CRUISE, FLICK, SLOW, FAST, STABILITY, RADIUS, WINDOW, AXIS, REVERSE,
       BALL_BOOST, KNOB_BOOST, BALL_SPEED, KNOB_SPEED, FIELDS };
typedef struct { uint8_t v[FIELDS]; } profile_t;
typedef struct {
    uint8_t tag, version, active;
    profile_t grip[2];
    uint8_t check;
} profiles_t;
_Static_assert(sizeof(profiles_t) == 32 && AP_MOTION_OFFSET + sizeof(profiles_t) <= EECONFIG_USER_DATA_SIZE, "motion storage");
static const profile_t linear = {{20,20,20,16,30,0,2,16,0,0,0,0,100,100}};
static const uint8_t minimum[] = {5,5,5,2,5,0,1,4,0,0,0,0,25,25};
static const uint8_t maximum[] = {60,60,60,100,200,100,8,40,95,12,150,150,200,200};
static profiles_t saved;
static bool ready;
static profile_t trial;
static bool preview;
static uint32_t started;
#define TRIAL_MS 60000U
static const uint8_t *profile(void) { return !ready ? linear.v : preview ? trial.v : saved.grip[saved.active].v; }

// Reset the other accumulators (QMK drag divisors, line conversion and knobs)
// at the same time as the motion profile. No preview residue in the saved one.
extern void ap_motion_changed(void);

typedef struct { uint32_t last, speed; int32_t vx, vy; } velocity_t;
typedef struct { int32_t carry, pending; int8_t sign; } axis_t;
typedef struct { velocity_t velocity; axis_t x, y; } filter_t;
static filter_t cursor, drag;
static int32_t evidence_x, evidence_y;
static uint8_t locked;
typedef struct {
    bool enabled;
    uint32_t start, travel, peak;
    int32_t x, y;
    uint32_t radius;
} sample_t;
static sample_t sample;

void motion_reset_cursor(void) { cursor = (filter_t){0}; }
void motion_reset_drag(void) {
    drag = (filter_t){0};
    evidence_x = evidence_y = locked = 0;
}
static void changed(void) {
    motion_reset_cursor();
    motion_reset_drag();
    ap_motion_changed();
}
static uint8_t checksum(const profiles_t *p) {
    const uint8_t *b = (const uint8_t *)p;
    uint8_t sum = 0;
    for (size_t i = 0; i < sizeof(*p)-1; ++i) sum = sum * 31 + b[i];
    return sum;
}
static void persist(void) {
    saved.check = checksum(&saved);
    eeconfig_update_user_datablock(&saved, AP_MOTION_OFFSET, sizeof(saved));
}
static bool valid(const uint8_t *v) {
    for (int i = 0; i < FIELDS; ++i) if (v[i] < minimum[i] || v[i] > maximum[i]) return false;
    return true;
}
void motion_init(bool reset) {
    preview = sample.enabled = false;
    if (!reset) eeconfig_read_user_datablock(&saved, AP_MOTION_OFFSET, sizeof(saved));
    if (reset || saved.tag != 0xB7 || saved.version != 1 || saved.active > 1 ||
        saved.check != checksum(&saved) || !valid(saved.grip[0].v) || !valid(saved.grip[1].v)) {
        saved = (profiles_t){.tag=0xB7, .version=1, .grip={linear, linear}};
        persist();
    }
    ready = true;
    changed();
}
void motion_tick(void) {
    if (preview && timer_elapsed32(started) >= TRIAL_MS) { preview = false; changed(); }
    if (sample.enabled && timer_elapsed32(sample.start) >= 60000) sample.enabled = false;
}

static void put32(uint8_t *d, uint32_t v) {
    d[0] = v >> 24; d[1] = v >> 16; d[2] = v >> 8; d[3] = v;
}
// 162/163 are persistent VIA settings. 164 atomically tries, cancels or
// commits an entire profile. 165 only collects aggregate raw motion on request.
bool motion_via(uint8_t id, uint8_t *d, bool write) {
    if (id < 162 || id > 165) return false;
    motion_tick();
    if (id == 165) {
        if (write) {
            sample = (sample_t){.enabled=d[0]==1, .start=timer_read32()};
        } else {
            d[0] = sample.enabled;
            put32(d+1, sample.travel); put32(d+5, sample.peak); put32(d+9, sample.radius);
        }
        return true;
    }
    if (id == 164) {
        if (!write) {
            d[0] = preview;
            d[1] = preview ? (TRIAL_MS - timer_elapsed32(started) + 999) / 1000 : 0;
            d[2] = saved.active;
            memcpy(d+3, profile(), FIELDS);
            return true;
        }
        if (d[0] == 0) {
            if (preview) { preview = false; changed(); }
            return true;
        }
        if (d[1] > 1 || !valid(d+2) || (d[0] != 1 && d[0] != 2)) return true;
        preview = d[0] == 1;
        if (preview) {
            memcpy(trial.v, d+2, FIELDS);
            started = timer_read32();
        } else {
            saved.active = d[1];
            memcpy(saved.grip[saved.active].v, d+2, FIELDS);
            persist();
        }
        changed();
        return true;
    }
    if (id == 162) {
        if (!write) { d[0] = saved.active; return true; }
        if (*d > 1) return true;
        saved.active = *d;
    } else {
        uint8_t i = d[0], f = d[1];
        if (i > 1 || f >= FIELDS) return true;
        if (!write) { d[2] = saved.grip[i].v[f]; return true; }
        saved.grip[i].v[f] = MIN(MAX(d[2], minimum[f]), maximum[f]);
    }
    preview = false;
    persist();
    changed();
    return true;
}

// Speed from elapsed time and approximate Euclidean distance. The decay
// includes quiet reports without requiring a fixed USB polling frequency.
static uint32_t norm(int32_t x, int32_t y) {
    uint32_t a = abs(x), b = abs(y);
    return MAX(a,b) + (3 * MIN(a,b) + 4) / 8;
}
static uint32_t speed(velocity_t *v, uint32_t distance, uint32_t dt, uint32_t window) {
    uint32_t decay = MIN(dt, window);
    v->speed = MIN(100000U, (v->speed * (window - decay) + distance * 1000U) / window);
    v->last = timer_read32();
    return v->speed;
}
// A rapid +1/-1 wobble has high path speed but little net velocity.
// Estimate the signed components before taking magnitude for cursor gain.
static uint32_t cursor_speed(int32_t x, int32_t y, uint32_t dt, int32_t window) {
    velocity_t *v = &cursor.velocity;
    int32_t keep = window - (int32_t)MIN(dt, (uint32_t)window);
    v->vx = (v->vx * keep + x * 1000) / window;
    v->vy = (v->vy * keep + y * 1000) / window;
    v->vx = MIN(MAX(v->vx, -100000), 100000);
    v->vy = MIN(MAX(v->vy, -100000), 100000);
    v->last = timer_read32();
    return norm(v->vx, v->vy);
}
static uint32_t ramp(uint32_t s, uint32_t lo, uint32_t hi) {
    if (s <= lo) return 0;
    if (s >= hi) return 1024;
    uint32_t t = (s - lo) * 1024 / (hi - lo);
    return (t * t * (3072 - 2*t)) >> 20;
}
static int32_t gain(const uint8_t *p, uint32_t s) {
    uint32_t lo = p[SLOW] * 25, hi = MAX(p[FAST] * 100U, lo * 2);
    int32_t a = ramp(s, lo/2, lo), b = ramp(s, hi*3/5, hi);
    return (p[FINE]*1024 + (p[CRUISE]-p[FINE])*a + (p[FLICK]-p[CRUISE])*b) / 20;
}
static int16_t scale(int32_t x, int32_t factor, int32_t *carry) {
    int32_t value = x * factor + *carry;
    *carry = value % 1024;
    return MIN(MAX(value / 1024, -32767), 32767);
}

// Hold a bounded signed displacement at low speed. Opposite samples cancel
// before emission. Sustained rolls cross the band, preserving fractional steps.
// No timer emits motion after a stop, and no delayed movement on a fast roll.
static int16_t steady(axis_t *a, int32_t x, int32_t factor, int32_t band) {
    if (!band) a->pending = 0;
    if (!x) return 0;
    int32_t value = a->pending + x * factor;
    a->pending = MIN(MAX(value, -band), band);
    value += a->carry - a->pending;
    a->carry = value % 1024;
    return MIN(MAX(value / 1024, -32767), 32767);
}
void motion_cursor(report_mouse_t *r) {
    if (!r->x && !r->y) return;
    const uint8_t *p = profile();
    bool bypass = !p[STABILITY] && p[FINE]==20 && p[CRUISE]==20 && p[FLICK]==20;
    if (bypass && !sample.enabled) return;
    uint32_t dt = timer_elapsed32(cursor.velocity.last);
    if (dt >= 500) cursor.x.pending = cursor.y.pending = 0;
    uint32_t distance = norm(r->x,r->y);
    uint32_t s = cursor_speed(r->x, r->y, dt, p[WINDOW]);
    if (sample.enabled) {
        sample.travel += distance;
        sample.peak = MAX(sample.peak, s);
        sample.x += r->x; sample.y += r->y;
        sample.radius = MAX(sample.radius, norm(sample.x, sample.y));
    }
    if (bypass) return;
    int32_t factor = gain(p,s);
    uint32_t lo = p[SLOW]*25;
    int32_t band = p[STABILITY] * p[RADIUS] * (1024 - ramp(s,lo/2,lo*2)) / 100;
    r->x = steady(&cursor.x,r->x,factor,band);
    r->y = steady(&cursor.y,r->y,factor,band);
}

static int32_t reversal(axis_t *a, int32_t x, uint8_t threshold) {
    if (!x) return 0;
    int8_t dir = x > 0 ? 1 : -1;
    if (a->sign && dir != a->sign && threshold) {
        a->pending += x;
        if (abs(a->pending) <= threshold) return 0;
        x = a->pending;
        a->carry = 0;
    }
    a->sign = dir;
    a->pending = 0;
    return x;
}

bool motion_adaptive_axis(void) { return profile()[AXIS] != 0; }
uint8_t motion_drag(report_mouse_t *r) {
    if (!r->x && !r->y) return 0;
    const uint8_t *p = profile();
    uint32_t dt = timer_elapsed32(drag.velocity.last);
    if (dt >= 180) motion_reset_drag();
    int32_t x = r->x, y = r->y;
    uint32_t s = speed(&drag.velocity,norm(x,y),dt,16);
    // Short directional history with hysteresis. Sustained diagonals unlock.
    if (p[AXIS]) {
        uint32_t keep = 24 - MIN(dt,24U);
        evidence_x = MIN(100000U, evidence_x * keep / 24 + abs(x));
        evidence_y = MIN(100000U, evidence_y * keep / 24 + abs(y));
        int32_t strength = p[AXIS];
        if (locked == AP_CANCEL_X && evidence_x*100 >= evidence_y*MIN(100,strength+15)) locked = 0;
        if (locked == AP_CANCEL_Y && evidence_y*100 >= evidence_x*MIN(100,strength+15)) locked = 0;
        if (evidence_x*100 < evidence_y*strength) locked = AP_CANCEL_X;
        else if (evidence_y*100 < evidence_x*strength) locked = AP_CANCEL_Y;
        if (locked == AP_CANCEL_X) { x = 0; drag.x = (axis_t){0}; }
        if (locked == AP_CANCEL_Y) { y = 0; drag.y = (axis_t){0}; }
    }
    int32_t factor = p[BALL_SPEED] * (1024 + p[BALL_BOOST]*ramp(s,400,4000)/100) / 100;
    r->x = scale(reversal(&drag.x,x,p[REVERSE]),factor,&drag.x.carry);
    r->y = scale(reversal(&drag.y,y,p[REVERSE]),factor,&drag.y.carry);
    return locked;
}

int32_t motion_knob(int32_t delta, uint32_t elapsed, int32_t *fraction) {
    const uint8_t *p = profile();
    uint32_t s = abs(delta)*1000U / MAX(elapsed,1U);
    int32_t factor = p[KNOB_SPEED] * (1024 + p[KNOB_BOOST]*ramp(s,800,8000)/100) / 100;
    return scale(delta,factor,fraction);
}
