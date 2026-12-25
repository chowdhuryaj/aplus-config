// Free-ball gestures: the real detector (aplus_gesture.c) against simulated hands. Prints hit rates and false triggers.
// Lengths are mil of ball surface, times ms. The hands are models, not recordings: they rank the gestures and find
// bugs, they do not promise a rate on a real ball.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aplus_gesture.h"

static const char *names[BG_COUNT] = {"2x circle CW", "2x circle CCW", "wiggle U-D", "wiggle L-R", "2x out up", "2x out down", "2x out left", "2x out right"};
static const char *cols[BG_COUNT]  = {"CW", "CCW", "wigUD", "wigLR", "outU", "outD", "outL", "outR"};

/* ---- random numbers ---- */
static uint64_t seed = 1;
static double rnd(void) {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return (seed >> 11) / 9007199254740992.0;
}
static double in(double a, double b) { return a + (b - a) * rnd(); }
static int    pick(int a, int b) { return a + (int)(rnd() * (b - a + 1)); }
static double sgn(void) { return rnd() < .5 ? -1 : 1; }
static double rad(double deg) { return deg * M_PI / 180; }
static double around(double sd) { // 1, give or take sd
    double g = sqrt(-2 * log(1 - rnd())) * cos(2 * M_PI * rnd());
    return 1 + sd * fmax(-2.5, fmin(2.5, g));
}

/* ---- a hand: one position per ms ---- */
#define MAX 60000
static double px[MAX], py[MAX];
static int    len;
static void at(double x, double y) {
    assert(len < MAX);
    px[len]   = x;
    py[len++] = y;
}
static double cx(void) { return len ? px[len - 1] : 0; }
static double cy(void) { return len ? py[len - 1] : 0; }
static void rest(double ms) {
    double x = cx(), y = cy();
    for (int i = 0; i < ms; i++) at(x, y);
}
// Reach (dx, dy) in ms along a minimum-jerk speed curve, bowed sideways by bow * length.
static void go(double dx, double dy, double ms, double bow) {
    double x = cx(), y = cy();
    int    n = ms < 1 ? 1 : ms;
    for (int i = 1; i <= n; i++) {
        double t = (double)i / n, u = t * t * t * (10 - 15 * t + 6 * t * t), b = sin(M_PI * u) * bow;
        at(x + dx * u - dy * b, y + dy * u + dx * b);
    }
}
typedef struct {
    double w, h, tilt, from, loops, ms, drift, wobble; // ms per loop
    int    dir;                                        // 1 = clockwise
    double grow;                                       // -0.9 = spirals in to a tenth of the size
} circle_t;
static void circle(circle_t c) {
    double x = cx(), y = cy(), T = c.loops * c.ms, ramp = fmin(80, T / 6), a = c.from, bx = 0, by = 0;
    double p = in(0, 6.28), q = in(0, 6.28), d = in(0, 6.28), full = c.loops * 2 * M_PI / (T - ramp);
    int    n = T;
    for (int i = 0; i <= n; i++) {
        a += c.dir * full * fmin(1, fmin(i / ramp, (T - i) / ramp)) * (1 + 0.2 * sin(2 * M_PI * i / c.ms + p));
        double r  = 1 + c.wobble * 0.5 * (sin(2 * a + q) + sin(0.7 * a + p));
        r *= 1 + c.grow * i / T;
        double ex = c.w / 2 * r * cos(a), ey = c.h / 2 * r * sin(a), k = c.drift * i / c.ms * c.w;
        double qx = ex * cos(c.tilt) - ey * sin(c.tilt) + k * cos(d), qy = ex * sin(c.tilt) + ey * cos(c.tilt) + k * sin(d);
        if (!i) {
            bx = qx;
            by = qy;
        }
        at(x + qx - bx, y + qy - by);
    }
}

/* ---- the ball and sensor ---- */
static const int dpis[] = {500, 800, 1200, 1600, 2400}, rates[] = {1, 2, 8, 0}; // AJ's presets; ms, 0 = uneven, 1 to 9
static int    dpi = 800, every = 1;
static bool   scroll_on, scrolled;
static double tremor = 2; // a resting hand shakes the ball this much, mil
static int    got[BG_COUNT], total, turned, fired_ms;
static void any_setup(void) {
    dpi   = dpis[pick(0, 4)];
    every = rates[pick(0, 3)];
}
static void feed(int dx, int dy, uint32_t now, int ms) {
    uint8_t w = bg_feed(dx, dy, dpi, now, scroll_on);
    if (bg_scrolling()) scrolled = true;
    turned += bg_take_turn();
    if (w == BG_NONE) return;
    got[w]++;
    total++;
    fired_ms = ms;
}
static void play(void) {
    memset(got, 0, sizeof got);
    total = turned = 0;
    scrolled       = false;
    long     sx = 0, sy = 0;
    double   f = in(8, 12), p = in(0, 6), q = in(0, 6), amp = in(0, tremor);
    uint32_t t0 = in(0, 4294967295.0); // any clock value: it wraps after 49 days
    bg_reset(t0);
    for (int i = 0, last = 0; i < len;) {
        for (int k = last + 1; k < i; k++) feed(0, 0, t0 + k, k); // the main loop also runs between reports
        double t = i / 1000.0, noise = rnd() < 0.1 ? in(-1, 1) : 0;
        long   x = lround((px[i] + amp * sin(2 * M_PI * f * t + p)) * dpi / 1000 + noise);
        long   y = lround((py[i] + amp * sin(2 * M_PI * f * 1.13 * t + q)) * dpi / 1000 - noise);
        feed(x - sx, y - sy, t0 + i, i);
        sx   = x;
        sy   = y;
        last = i;
        i += every ? every : pick(1, 9);
    }
}

/* ---- the gestures, by someone who means them ---- */
typedef struct {
    double size, ms, shape, tilt; // mil; per loop or stroke; narrow / wide, or how bowed a stroke is; degrees
    double loops, drift;          // circles: how many, and how far each loop lands from the last, as part of its width
} spec;
static void start(void) {
    len = 0;
    at(0, 0);
    if (rnd() < .6) go(in(-900, 900), in(-900, 900), in(100, 500), in(-.1, .1)); // mousing first
    rest(in(200, 700));
}
static void do_circle(int what, spec s) {
    circle((circle_t){.w = s.size, .h = s.size * s.shape, .tilt = rad(s.tilt), .from = in(0, 6.28), .loops = s.loops, .ms = s.ms,
                      .drift = s.drift, .wobble = in(0, .12), .dir = what == BG_CW ? 1 : -1});
}
static void do_wiggle(int what, spec s, int reversals) {
    double a = rad(what == BG_WIGGLE_H ? s.tilt : 90 + s.tilt), ux = cos(a), uy = sin(a), pos = 0, side = sgn(), off = 0;
    for (int i = 0; i <= reversals; i++, side = -side) {
        double d = side * s.size / 2 * around(.12) - pos, o = in(-.08, .08) * s.size - off;
        go(d * ux - o * uy, d * uy + o * ux, s.ms * around(.1) * (i ? 1 : .75), side * in(0, s.shape));
        pos += d;
        off += o;
    }
}
static void do_out(int what, spec s) {
    static const int deg[] = {-90, 90, 180, 0}; // up, down, left, right
    double a = rad(deg[what - BG_OUT_UP] + s.tilt), ux = cos(a), uy = sin(a), pos = 0, off = 0;
    for (int i = 0; i < 4; i++) {
        double d = (i & 1 ? in(-.15, .15) * s.size : s.size * around(.12)) - pos, o = in(-.08, .08) * s.size - off;
        go(d * ux - o * uy, d * uy + o * ux, s.ms * around(.1) * (i & 1 ? 1.15 : 1), sgn() * in(0, s.shape));
        rest(i == 1 ? in(0, 70) : in(0, 15));
        pos += d;
        off += o;
    }
}
static spec natural(int what) {
    if (what <= BG_CCW) return (spec){in(250, 1000), in(280, 620), in(.5, 1), in(0, 180), in(1.93, 2.15), in(0, .12)};
    if (what <= BG_WIGGLE_H) return (spec){in(300, 1100), in(80, 190), in(0, .12), in(-20, 20), 0, 0};
    return (spec){in(300, 1100), in(85, 200), in(0, .1), in(-20, 20), 0, 0};
}
// field 0 to 5 pins one part of the spec to value
static bool hit(int what, int field, double value, int *wrong) {
    spec s = natural(what);
    if (field == 0) s.size = value;
    if (field == 1) s.ms = value;
    if (field == 2) s.shape = value;
    if (field == 3) s.tilt = value;
    if (field == 4) s.loops = value;
    if (field == 5) s.drift = value;
    start();
    if (what <= BG_CCW) do_circle(what, s);
    else if (what <= BG_WIGGLE_H) do_wiggle(what, s, pick(3, 5));
    else do_out(what, s);
    rest(500);
    play();
    assert(total <= 1); // never two for one movement
    if (total && !got[what] && wrong) ++*wrong;
    return got[what];
}
static double rate(int what, int n, int field, double value) {
    int h = 0;
    for (int i = 0; i < n; i++) h += hit(what, field, value, NULL);
    return 100. * h / n;
}

/* ---- ordinary mousing, close to the gestures on purpose ---- */
static void reach(double lo, double hi, double fast, double slow) {
    double a = in(0, 6.28), r = in(lo, hi);
    go(r * cos(a), r * sin(a), in(fast, slow), in(-.15, .15));
}
static void m_sweeps(void) {
    for (int n = pick(2, 7); n--;) {
        reach(800, 4000, 120, 900);
        rest(in(0, 500));
    }
}
static void m_aim(void) {
    for (int n = pick(4, 14); n--;) {
        reach(10, 220, 60, 320);
        rest(in(0, 220));
    }
}
static void m_overshoot(void) {
    for (int n = pick(1, 4); n--;) {
        double a = in(0, 6.28), r = in(400, 2600), o = in(.05, .45), b = in(.1, .6);
        double leg[] = {r, -r * o, r * o * b, rnd() < .5 ? -r * o * b * .5 : 0};
        for (int i = 0; i < 4; i++) {
            go(leg[i] * cos(a), leg[i] * sin(a), i ? in(60, 200) : in(100, 350), in(-.1, .1));
            rest(in(0, 60));
        }
        rest(in(100, 600));
    }
}
static void around_finding(double loops, double ms) {
    double w = in(150, 1500);
    if (rnd() < .5) {
        reach(50, 600, 80, 300);
        rest(in(0, 300));
    }
    circle((circle_t){.w = w, .h = w * in(.4, 1), .tilt = in(0, 3.14), .from = in(0, 6.28), .loops = loops, .ms = ms, .drift = in(0, .2), .wobble = in(0, .2), .dir = sgn()});
    if (rnd() < .6) {
        rest(in(0, 200));
        reach(50, 1500, 80, 500);
    }
}
static void m_once(void) { around_finding(in(.9, 1.5), in(250, 1200)); }
static void m_twice_slow(void) { around_finding(in(1.8, 2.6), in(900, 2200)); }
static void shake(double tilt) { // where is the cursor? 2 to 7 reversals, from the middle or from one side
    double a = rad(tilt), A = in(200, 2200), ms = in(60, 320), side = sgn(), pos = 0, slide = in(-.12, .12) * A;
    bool   middle = rnd() < .5;
    int    n = pick(2, 7);
    for (int i = 0; i <= n; i++, side = -side) {
        double d = (middle ? side * A / 2 : i & 1 ? 0 : side * A) * around(.15) - pos;
        go(d * cos(a) - slide * sin(a), d * sin(a) + slide * cos(a), ms * around(.15) * (middle && !i ? .5 : 1), in(-.1, .1));
        pos += d;
    }
    rest(in(0, 400));
    if (rnd() < .5) reach(100, 1500, 100, 500); // found it, go on
}
static void m_hunt_side(void) { shake(in(-25, 25)); }
static void m_hunt_up(void) { shake(90 + in(-25, 25)); }
static void m_hunt_diag(void) { shake(sgn() * 45 + in(-15, 15)); }
static void m_reading(void) {
    double w = in(500, 2500), line = in(15, 60), ms = in(300, 3000), back = in(100, 450);
    for (int n = pick(3, 9); n--;) {
        go(w * around(.1), in(-15, 15), ms * around(.15), in(-.02, .02));
        rest(in(0, 120));
        go(-w * around(.1), line, back * around(.1), in(-.05, .05));
        rest(in(0, 200));
    }
}
static void there_and_back(double w, double a, double fast, double slow, double dwell, int times) {
    double ms = in(fast, slow);
    for (int i = 0; i < 2 * times; i++) {
        double r = w * around(.08) * (i & 1 ? -1 : 1);
        go(r * cos(a), r * sin(a), ms * around(.15), in(-.1, .1));
        rest(dwell * around(.3));
    }
}
static void m_monitors(void) { there_and_back(in(1500, 5000), rad(in(-15, 15)), 140, 600, in(0, 700), pick(1, 4)); }
static void m_compare(void) { there_and_back(in(150, 1800), in(0, 6.28), 110, 500, in(0, 600), pick(1, 3)); }
static void m_flick_once(void) {
    there_and_back(in(200, 2000), in(0, 6.28), 70, 250, in(0, 60), 1);
    if (rnd() < .5) {
        rest(in(0, 300));
        reach(50, 800, 80, 300);
    }
}
static void m_scribble(void) { // aimless, every direction and speed
    double A = in(100, 900), f = in(3, 31), g = in(3, 31), h = in(2, 19), p = in(0, 6), q = in(0, 6), r = in(0, 6), x = cx(), y = cy();
    int    n = in(800, 4000);
    for (int i = 1; i <= n; i++) {
        double t = i / 1000.0;
        at(x + A * (sin(f * t + p) - sin(p) + .5 * (sin(h * t + r) - sin(r))), y + A * (sin(g * t + q) - sin(q) + .5 * (cos(h * t + r) - cos(r))));
    }
}
static void m_eight(void) {
    double w = in(250, 1200), ms = in(300, 1000);
    int    d = sgn();
    for (int n = pick(2, 4); n--; d = -d) circle((circle_t){.w = w, .h = w * in(.6, 1), .from = in(0, 6.28), .loops = in(.8, 1.1), .ms = ms, .wobble = .05, .dir = d});
}
// The next ones have the shape of a gesture. Nothing but the meaning is different, so high numbers are expected.
static void m_once_and_half(void) { around_finding(in(1.3, 1.7), in(250, 1200)); }
static void m_compare_fast(void) { there_and_back(in(150, 1500), in(0, 6.28), 100, 260, in(0, 120), pick(1, 3)); }
static void m_home_in(void) { // too far, back, too far: every correction only a little smaller
    double a = in(0, 6.28), L = in(200, 900) * .6;
    for (int n = pick(3, 6); n--;) {
        go(L * cos(a), L * sin(a), in(90, 240), in(-.1, .1));
        rest(in(0, 60));
        L *= -around(.1) * in(.75, 1) * (fabs(L) < 200 ? 1.3 : 1);
    }
}
static void m_window(void) { // up-down strokes as for window level, but with no button
    double A = in(200, 900);
    for (int n = pick(3, 8); n--; A = -A) go(in(-60, 60), A * around(.2), in(120, 300), in(-.1, .1));
}
static void m_arcs(void) { // the thumb swings on an arc
    double r = in(400, 1200), sw = in(1, 2), a = in(0, 6.28);
    for (int n = pick(2, 6); n--; sw = -sw) {
        double x = cx(), y = cy();
        int    ms = in(100, 280);
        for (int i = 1; i <= ms; i++) {
            double t = (double)i / ms, b = a + sw * t * t * (3 - 2 * t);
            at(x + r * (cos(b) - cos(a)), y + r * (sin(b) - sin(a)));
        }
        a += sw;
    }
}
static void m_spiral(void) { circle((circle_t){.w = in(600, 1800), .h = in(500, 1500), .from = in(0, 6.28), .loops = in(1.5, 2.5), .ms = in(270, 600), .grow = -in(.7, .98), .dir = sgn()}); }
static void m_idle_circles(void) { around_finding(in(3, 6), in(250, 900)); }
static const struct {
    const char *name;
    void (*make)(void);
    double limit; // most false triggers per 1000 that the test accepts, 0 = only printed
} mousing[] = {
    {"long sweeps", m_sweeps, .5},
    {"small precise aiming", m_aim, .5},
    {"overshoot + correction", m_overshoot, .5},
    {"circle a finding once", m_once, 2},
    {"circle it twice, slowly", m_twice_slow, 1},
    {"hunting shake, side", m_hunt_side, 0},
    {"hunting shake, up-down", m_hunt_up, 0},
    {"hunting shake, diagonal", m_hunt_diag, .5},
    {"reading lines", m_reading, 2},
    {"other monitor and back", m_monitors, 1},
    {"between two spots", m_compare, 30},
    {"one quick out and back", m_flick_once, .5},
    {"aimless scribble", m_scribble, 0},
    {"figure of eight", m_eight, 1},
    {"spiral in on a target", m_spiral, 60},
    {"circle it 1.3-1.7 times", m_once_and_half, 20},
    {"two spots, no pauses", m_compare_fast, 0},
    {"homing in, back and forth", m_home_in, 0},
    {"up-down strokes", m_window, 0},
    {"thumb swings on an arc", m_arcs, 0},
    {"idle circling, 3-6 loops", m_idle_circles, 0},
};

/* ---- one tidy example of each gesture ---- */
static void tidy(int what, double pause, double scale, double slower) {
    len = 0;
    at(0, 0);
    go(700, 200, 200, 0); // ordinary movement first
    rest(pause);
    if (what <= BG_CCW) {
        circle((circle_t){.w = 500 * scale, .h = 450 * scale, .loops = 2.05, .ms = 400 * slower, .dir = what == BG_CW ? 1 : -1});
    } else {
        bool   v = what == BG_WIGGLE_V || what == BG_OUT_UP || what == BG_OUT_DOWN, wiggle = what <= BG_WIGGLE_H;
        double r = (what == BG_OUT_UP || what == BG_OUT_LEFT ? -500 : 500) * scale;
        for (int i = 0; i < (wiggle ? 6 : 4); i++, r = -r) go(v ? 0 : r * (wiggle && !i ? .5 : 1), v ? r * (wiggle && !i ? .5 : 1) : 0, 120 * slower, 0);
    }
    rest(400);
}

// Each guard: the same gesture fires, and with one thing out of range it does not. `only` picks one for the mutation run.
static void guards(const char *only) {
#define GUARD(n) if (!only || !strcmp(only, n))
    tremor = 0;
    for (int d = 0; d < 5; d++) for (int r = 0; r < 4; r++) for (int w = 0; w < BG_COUNT; w++) {
        dpi   = dpis[d];
        every = rates[r];
        bool c = w <= BG_CCW;
        tidy(w, 300, 1, 1);
        play();
        assert(total == 1 && got[w]);
        GUARD("pause") { tidy(w, 60, 1, 1); play(); assert(!total); } // straight out of a movement
        GUARD("limit") if (c) { tidy(w, 300, 3, 2.5); play(); assert(!total); }     // 2 s, but 4 inch/s
        GUARD("speed") if (c) { tidy(w, 300, .42, 1.75); play(); assert(!total); }  // 0.9 inch/s, but 1.4 s
        GUARD("size") if (c) { tidy(w, 300, .21, .4); play(); assert(!total); }     // 0.1 inch, quick
        GUARD("stroke-size") if (!c) { tidy(w, 300, .24, .5); play(); assert(!total); } // 0.12 inch, quick
        GUARD("stroke-time") if (!c) { tidy(w, 300, 2.5, 2.9); play(); assert(!total); } // 0.35 s each, but 3.6 inch/s
        GUARD("cooldown") if (w >= BG_OUT_UP) { // the same again, 20 ms after the first one fired
            tidy(w, 300, 1, 1);
            len -= 400 - 170;
            int n = len;
            for (int i = n - 170 - 480; i < n; i++) at(px[i], py[i]);
            rest(400);
            play();
            assert(total == 1);
        }
        GUARD("stroke-long") if (!c) { tidy(w, 300, 3.6, 1); play(); assert(!total); } // 1.8 inch
    }
    dpi = 800, every = 1, tremor = 2;
}

// Shapes that are close and must not count. Each one is the only test of its own rule in the detector.
static void near_misses(void) {
    tremor = 0;
    for (int d = 0; d < 5; d++) for (int r = 0; r < 3; r++) { // ms 1, 2, 8
        dpi   = dpis[d];
        every = rates[r];
#define NOTHING(...) do { start(); __VA_ARGS__; rest(400); play(); assert(!total); } while (0)
        for (int dir = -1; dir <= 1; dir += 2) {
            NOTHING(circle((circle_t){.w = 700, .h = 700, .loops = 1.75, .ms = 400, .dir = dir}));
            start(); // a sliver: may be a wiggle, never a circle
            circle((circle_t){.w = 1000, .h = 150, .loops = 2.2, .ms = 600, .dir = dir});
            rest(400);
            play();
            assert(!got[BG_CW] && !got[BG_CCW]);
            NOTHING(circle((circle_t){.w = 1200, .h = 1200, .loops = 2.2, .ms = 400, .grow = -.9, .dir = dir}));   // spiral
            NOTHING(circle((circle_t){.w = 500, .h = 500, .loops = 2.2, .ms = 400, .drift = .9, .dir = dir}));     // coils along
        }
        NOTHING(for (int i = 0; i < 6; i++) go(i & 1 ? -400 : 400, i & 1 ? -400 : 400, 110, 0));                   // diagonal
        NOTHING(for (int i = 0; i < 6; i++) go(i & 1 ? -500 : 500, 0, 150, i & 1 ? .6 : -.6));                     // bowed like half circles
        NOTHING(for (int i = 0; i < 6; i++) go((double[]){500, -500, 170, -170, 500, -500}[i], 0, 110, 0));        // uneven
    }
    dpi = 800, every = 1, tremor = 2;
}

static void one_loop_never(void) { // up to 1 1/2 loops on their own, any size, speed and shape
    for (int i = 0; i < 20000; i++) {
        any_setup();
        scroll_on = i & 1;
        start();
        circle((circle_t){.w = in(150, 1500), .h = in(150, 1500), .tilt = in(0, 3), .from = in(0, 6), .loops = in(.5, 1.5), .ms = in(150, 900), .drift = in(0, .2), .wobble = in(0, .1), .dir = sgn()});
        rest(400);
        play();
        assert(!got[BG_CW] && !got[BG_CCW] && !scrolled);
    }
    scroll_on = false;
}

static void circle_scroll(void) {
    int    n = 4000, scrolls = 0, signs = 0, action = 0, left = 0;
    double least = 1e9, most = 0;
    scroll_on = true;
    for (int i = 0; i < n; i++) {
        any_setup();
        int      dir = sgn(), what = dir > 0 ? BG_CW : BG_CCW;
        circle_t c = {.w = in(300, 900), .tilt = in(0, 3), .from = in(0, 6), .loops = in(4, 8), .ms = in(300, 620), .drift = in(0, .08), .wobble = in(0, .1), .dir = dir};
        c.h = c.w * in(.5, 1);
        start(); // keep circling: scrolls that way and fires nothing
        circle(c);
        rest(500);
        play();
        if (scrolled && !total) scrolls++;
        if (scrolled) {
            double part = fabs(turned / 256.0) / (c.loops - 2.25);
            signs += (turned > 0) == (dir > 0);
            least = fmin(least, part);
            most  = fmax(most, part);
        }
        assert(!bg_scrolling()); // stopped: ordinary mousing
        start(); // two loops and a stop: the action
        do_circle(what, natural(what));
        rest(500);
        play();
        action += total == 1 && got[what];
        assert(!(scrolled && total));
        c.loops = 4, c.drift = 0;
        start(); // circling, then off in a straight line without a stop
        circle(c);
        len -= 40;
        go(3000 * dir, 400, 600, 0);
        play();
        left += scrolled && !bg_scrolling();
    }
    printf("\nCircle to scroll on, %d runs each\n  keeps circling: scrolls %.1f%%, that way round %.1f%%, counts %.0f to %.0f%% of the extra turning\n"
           "  two loops, then stops: the action %.1f%%\n  leaves in a straight line: ordinary mousing again %.1f%%\n",
           n, 100. * scrolls / n, 100. * signs / n, 100 * least, 100 * most, 100. * action / n, 100. * left / n);
    dpi = 800, every = 1, tremor = 0;
    // The ball never quite rests after circling: the pointer must come back within 0.7 s anyway.
    for (int A = 9; A <= 19; A += 2) for (int hz = 4; hz <= 12; hz += 4) {
        start();
        circle((circle_t){.w = 500, .h = 500, .loops = 4, .ms = 400, .dir = 1});
        double x = cx(), y = cy();
        for (int i = 0; i < 700; i++) at(x + A * sin(2 * M_PI * hz * i / 1000), y);
        play();
        assert(scrolled && !bg_scrolling());
    }
    // Circling back during the wait after loop two is not going on: the action, and no scrolling.
    start();
    circle((circle_t){.w = 500, .h = 500, .loops = 2, .ms = 400, .dir = 1});
    circle((circle_t){.w = 500, .h = 500, .loops = 1, .ms = 400, .dir = -1});
    play();
    assert(total == 1 && got[BG_CW] && !scrolled);
    // Creeping on, too slow to scroll and too fast to be a stop: decided within 600 ms.
    start();
    circle((circle_t){.w = 500, .h = 500, .loops = 2, .ms = 400, .dir = 1});
    int stop = len;
    circle((circle_t){.w = 500, .h = 500, .loops = .2, .ms = 5000, .dir = 1});
    play();
    assert(total == 1 && got[BG_CW] && !scrolled && fired_ms - stop < 650);
    int ms[3];
    for (int k = 0; k < 3; k++) {
        scroll_on = k == 1;
        tidy(k == 2 ? BG_OUT_UP : BG_CW, 300, 1, 1);
        play();
        ms[k] = fired_ms - (len - 400);
    }
    scroll_on = false, tremor = 2;
    printf("  fires this long after the movement ends: double circle %d ms, with circle to scroll on %d ms, out and back %d ms\n", ms[0], ms[1], ms[2]);
    assert(scrolls > n * .9 && signs > n * .9 && left > n * .9);
}

int main(int argc, char **argv) {
    guards(argc > 1 ? argv[1] : NULL);
    if (argc > 1) {
        if (!strcmp(argv[1], "shape")) near_misses();
        return 0;
    }
    seed = 20261225;
    near_misses();
    one_loop_never();
    puts("Guards hold at every DPI and report interval. A circle of up to 1.5 loops with a pause before and after never fired (20000 runs).\n");

    int    n = 4000;
    double worst = 100;
    printf("Hit rate, %% (%d runs each: size, speed, shape, start, tilt, noise, DPI and report interval random)\n", n);
    for (int w = 0; w < BG_COUNT; w++) {
        int h = 0, wrong = 0;
        for (int i = 0; i < n; i++) {
            any_setup();
            h += hit(w, -1, 0, &wrong);
        }
        printf("  %-14s %5.1f   another gesture instead: %.1f\n", names[w], 100. * h / n, 100. * wrong / n);
        worst = fmin(worst, 100. * h / n);
    }
    puts("\nHit rate by report interval and DPI (500 800 1200 1600 2400), %");
    for (int w = 0; w < BG_COUNT; w++) {
        printf("  %-14s", names[w]);
        for (int r = 0; r < 4; r++) {
            if (rates[r]) printf("  %d ms:", rates[r]);
            else printf("  uneven:");
            for (int d = 0; d < 5; d++) {
                dpi = dpis[d], every = rates[r];
                printf("%4.0f", rate(w, 400, -1, 0));
            }
        }
        puts("");
    }
    for (int k = 0; k < 4; k++) {
        dpi = (int[]){100, 300, 1000, 12000}[k], every = 1;
        printf("  %5d DPI:", dpi);
        for (int w = 0; w < BG_COUNT; w++) printf(" %s %.0f", cols[w], rate(w, 400, -1, 0));
        puts("");
    }
    puts("\nOne circle, not two: double circles per 1000 runs, by how far it goes round (leaving at once or not)");
    for (int k = 0; k < 6; k++) {
        int hits = 0;
        for (int i = 0; i < 20000; i++) {
            any_setup();
            start();
            around_finding(1 + k * .1, in(250, 1200));
            rest(400);
            play();
            hits += got[BG_CW] + got[BG_CCW];
        }
        printf("  %.1f loops: %.2f\n", 1 + k * .1, hits / 20.);
        assert(k > 2 || !hits); // one loop, a bit over included: never
    }
    static const struct {
        const char *name;
        int         field, circles;
        double      v[9];
    } sweep[] = {
        {"across, mil", 0, 1, {120, 160, 200, 300, 500, 800, 1200, 1800, 2500}},
        {"ms per loop", 1, 1, {150, 200, 280, 400, 550, 700, 800, 900, 1100}},
        {"narrow/wide", 2, 1, {.15, .2, .25, .3, .35, .4, .5, .7, 1}},
        {"loops", 4, 1, {1.5, 1.6, 1.7, 1.8, 1.9, 2, 2.2, 2.5, 3}},
        {"drift per loop", 5, 1, {0, .1, .15, .2, .25, .3, .35, .4, .5}},
        {"length, mil", 0, 0, {120, 160, 200, 300, 500, 800, 1200, 1800, 2500}},
        {"ms per stroke", 1, 0, {40, 60, 80, 110, 150, 200, 240, 280, 340}},
        {"bow of stroke", 2, 0, {0, .05, .1, .15, .2, .25, .3, .4, .5}},
        {"tilt, degrees", 3, 0, {0, 10, 15, 20, 25, 30, 35, 40, 45}},
    };
    puts("\nWhere it works: hit rate, %, one thing swept, the rest random (800 DPI, 1 ms)");
    dpi = 800, every = 1;
    for (unsigned s = 0; s < sizeof sweep / sizeof *sweep; s++) {
        printf("  %-14s", sweep[s].name);
        for (int k = 0; k < 9; k++) printf("%6g", sweep[s].v[k]);
        puts("");
        for (int w = sweep[s].circles ? 0 : 2; w < (sweep[s].circles ? 1 : 7); w += w == 4 ? 2 : 1) {
            printf("    %-12s", names[w]);
            for (int k = 0; k < 9; k++) printf("%6.0f", rate(w, 400, sweep[s].field, sweep[s].v[k]));
            puts("");
        }
    }
    circle_scroll();

    int    runs = 20000;
    double sum[BG_COUNT] = {0};
    printf("\nFalse triggers per 1000 runs of ordinary mousing (%d runs each. From hunting shake and from 1.3-1.7 times on,\nthe movement has the shape of a gesture)\n  %-25s", runs, "");
    for (int w = 0; w < BG_COUNT; w++) printf("%7s", cols[w]);
    puts("    any");
    for (unsigned k = 0; k < sizeof mousing / sizeof *mousing; k++) {
        int c[BG_COUNT] = {0}, any = 0;
        for (int i = 0; i < runs; i++) {
            any_setup();
            start();
            mousing[k].make();
            rest(400);
            play();
            for (int w = 0; w < BG_COUNT; w++) c[w] += got[w];
            any += total > 0;
        }
        printf("  %-25s", mousing[k].name);
        for (int w = 0; w < BG_COUNT; w++) {
            printf("%7.1f", 1000. * c[w] / runs);
            sum[w] += 1000. * c[w] / runs;
        }
        printf("%7.1f\n", 1000. * any / runs);
        assert(!mousing[k].limit || 1000. * any / runs <= mousing[k].limit);
    }
    printf("  %-25s", "sum");
    for (int w = 0; w < BG_COUNT; w++) printf("%7.1f", sum[w]);
    puts("");
    assert(worst > 85);
    puts("\nfree-ball gesture checks passed");
}
