// SPDX-License-Identifier: GPL-2.0-or-later
/* Free-ball gesture detector: double circle, wiggles and double out-and-back.
 *
 * Ball counts become mil (1/1000 inch of ball surface) with the DPI in force, so the limits below mean the same
 * finger movement at every DPI, and time comes from the clock, so the report rate does not matter.
 *
 * A try starts when the ball leaves a pause and ends at the next pause. During a try the path is cut into short
 * samples that feed two trackers at once:
 *   circle   how far the direction of travel has turned, the path length and the area it encloses
 *   strokes  turning points along the main axis
 * The first tracker to be sure wins and ends the try. A double circle and a wiggle with 4 reversals fire at once.
 * A double out-and-back is also the start of a longer wiggle, so it is decided when the ball stops. */
#include <stdlib.h>
#include "aplus_gesture.h"

// Guards. Each is removed once in test_gestures.sh to prove that its test catches it.
#ifndef BG_PAUSE_MS
#    define BG_PAUSE_MS 150 // the ball must rest this long before a gesture, and this long means it stopped
#endif
#ifndef BG_COOLDOWN_MS
#    define BG_COOLDOWN_MS 400 // after a gesture, before the next one may start
#endif
#ifndef BG_LIMIT_MS
#    define BG_LIMIT_MS 1500 // whole gesture
#endif
#ifndef BG_STROKE_MS
#    define BG_STROKE_MS 300 // one stroke of a wiggle or out-and-back
#endif
#ifndef BG_SPEED
#    define BG_SPEED 12 // slowest average speed, in 0.1 inch per second (= 0.1 mil per ms)
#endif
#ifndef BG_CIRCLE_MIL
#    define BG_CIRCLE_MIL 120 // smallest circle, across its narrow side
#endif
#ifndef BG_STROKE_MIL
#    define BG_STROKE_MIL 150 // shortest stroke
#endif
#ifndef BG_LONG_MIL
#    define BG_LONG_MIL 1600 // longest stroke: farther is travel to another window or monitor
#endif
// Shape
#define BG_STILL_MIL 8     // movement inside this does not count as moving: a hand resting on the ball
#define BG_STEP_MIL 20     // sample length
#define BG_FAR_MIL 16000   // farther from the start than any gesture; also keeps the products below inside 32 bits
#define BG_DOUBLE 470      // turning for a double circle: 256 = one loop. The last strokes of loop two flatten out
#define BG_SCROLL 576      // 2 1/4 loops: circling goes on, so scroll
#define BG_BACK 40         // turning back this far is not a circle
#define BG_CUSP 112        // a sharper corner than this is a reversal, not circling
#define BG_ROUND 55        // percent: area against that of a true circle with the same path. A 3.5:1 oval is 57
#define BG_HOLD_MS 600     // longest wait after loop two
#define BG_FLOW_MS 400     // scrolling ends unless an eighth of a turn is done in this time, so the pointer cannot stay frozen

enum { MOVING, READY, TRY, HOLD, SCROLL }; // MOVING = ordinary mousing, waiting for a pause

static struct {
    uint8_t  state;
    uint8_t  found; // HOLD: the double circle to fire if circling stops
    uint32_t start, fired, at; // try began, last gesture, last real movement
    uint32_t mark_at;          // time of the last 1/8 turn
    bool     cooling;
    int32_t  fx, fy;   // conversion remainders
    int32_t  x, y;     // mil from where the try started
    int32_t  ax, ay;   // where the ball last was when it really moved
    int32_t  sx, sy;   // last sample
    int32_t  path;     // summed sample lengths
    // circle
    bool     no_circle, turning;
    uint8_t  dir;      // direction of the last sample
    int16_t  turn, peak, mark_turn, scroll_turn;
    int32_t  area2, mark_path, loop; // twice the enclosed area; path at the last 1/8 turn; path of one loop
    int32_t  one;              // path of loop one
    int32_t  x0, x1, y0, y1;
    uint8_t  marks;             // eighths of a turn done
    int16_t  mx[16], my[16];    // where each one was reached
    // strokes
    bool     no_stroke, vertical;
    int8_t   sign;     // direction of the current stroke, 0 = main axis not known yet
    uint8_t  n;        // finished strokes
    int32_t  tc, tp, tpath;  // last turning point: along, across, path
    int32_t  ec, ep, epath;  // farthest point since
    uint32_t tt, et;
    int32_t  low, high;      // shortest and longest stroke
    int32_t  pt[5];          // turning points along the axis, pt[0] = start
} g;

static int32_t max32(int32_t a, int32_t b) { return a > b ? a : b; }
// Length within 7%, no square root.
static int32_t norm(int32_t x, int32_t y) {
    x = abs(x);
    y = abs(y);
    return x > y ? x + (3 * y + 4) / 8 : y + (3 * x + 4) / 8;
}
// Direction, 256 = full turn, clockwise on the screen from right. Within 4 degrees; the error does not add up.
static uint8_t direction(int32_t x, int32_t y) {
    int32_t ax = abs(x), ay = abs(y);
    int32_t a  = ax >= ay ? (ax ? 32 * ay / ax : 0) : 64 - 32 * ax / ay;
    if (x < 0) a = 128 - a;
    return y < 0 ? -a : a;
}

void bg_reset(uint32_t now) {
    g.state = MOVING;
    g.at    = now;
    g.x = g.y = g.ax = g.ay = g.fx = g.fy = 0;
}
bool    bg_scrolling(void) { return g.state == SCROLL; }
int16_t bg_take_turn(void) {
    int16_t t     = g.scroll_turn;
    g.scroll_turn = 0;
    return t;
}

static void begin(uint32_t now) {
    g.state = TRY;
    g.start = g.tt = g.et = now;
    g.x -= g.ax;
    g.y -= g.ay;
    g.sx = g.sy = g.path = g.area2 = g.x0 = g.x1 = g.y0 = g.y1 = 0;
    g.no_circle = g.turning = g.no_stroke = false;
    g.turn = g.peak = g.mark_turn = g.mark_path = 0;
    g.marks = 0;
    g.sign = g.n = 0;
    g.tc = g.tp = g.tpath = g.ec = g.ep = g.epath = g.high = g.pt[0] = 0;
    g.low = BG_FAR_MIL;
}

static uint8_t fire(uint8_t what, uint8_t next, uint32_t now) {
    g.state   = next;
    g.fired   = now;
    g.cooling = true;
    return what;
}

static bool fast_enough(int32_t path, uint32_t ms) { return path * 10 >= (int32_t)ms * BG_SPEED; }

static bool is_double_circle(uint32_t now) {
    int32_t turn = abs(g.turn);
    if (turn < BG_DOUBLE) return false;
    if (g.x1 - g.x0 < BG_CIRCLE_MIL || g.y1 - g.y0 < BG_CIRCLE_MIL) return false;
    if (now - g.start > BG_LIMIT_MS || !fast_enough(g.path, now - g.start)) return false;
    g.loop = g.path * 256 / turn;
    if (norm(g.x, g.y) * 5 > g.loop * 2) return false; // two loops end near where they began
    // Both loops are about the same size. Homing in on a target spirals.
    int32_t two = (g.path - g.one) * 256 / (turn - 256);
    if (two * 3 < g.one * 2 || g.one * 3 < two * 2) return false;
    // Loop two runs over loop one. A turn into or out of a single loop adds to the total but lies elsewhere.
    int32_t wide = max32(g.x1 - g.x0, g.y1 - g.y0);
    for (uint8_t k = 1; k + 8 <= g.marks; k++) {
        if (norm(g.mx[k + 7] - g.mx[k - 1], g.my[k + 7] - g.my[k - 1]) * 5 > wide * 2) return false;
    }
    int32_t a = g.turn < 0 ? -g.area2 : g.area2; // the area has the sign of the turning
    // 4 pi * area * loops / path^2: 1 for a circle, 0 for a line
    return a > 0 && (int64_t)a * turn * 245 >= (int64_t)g.path * g.path * BG_ROUND * 100;
}

// The current stroke, up to its farthest point, is a quick, straight one along the axis.
static bool good_stroke(void) {
    int32_t  along = abs(g.ec - g.tc), across = abs(g.ep - g.tp);
    uint32_t ms    = g.et - g.tt;
    if (ms > BG_STROKE_MS || !fast_enough(along, ms) || along > BG_LONG_MIL) return false;
    if (across * 100 > along * 58) return false;                                 // within 30 degrees of the axis
    if ((g.epath - g.tpath) * 5 > norm(along, across) * 6 + 5 * BG_STEP_MIL) return false; // half a circle would be 1.57
    if (!g.n) return along * 3 >= BG_STROKE_MIL * 2; // a wiggle starts in the middle, with half a stroke
    int32_t low = along < g.low ? along : g.low, high = max32(along, g.high);
    return along >= BG_STROKE_MIL && low * 5 >= high * 2; // none under 40% of the longest: overshoot and correction shrinks faster
}

static void end_stroke(void) {
    if (!good_stroke()) {
        g.no_stroke = true;
        return;
    }
    int32_t along = abs(g.ec - g.tc);
    if (g.n && along < g.low) g.low = along;
    if (g.n && along > g.high) g.high = along;
    if (++g.n < 5) g.pt[g.n] = g.ec;
    g.tc    = g.ec;
    g.tp    = g.ep;
    g.tpath = g.epath;
    g.tt    = g.et;
    g.sign  = -g.sign;
}

static bool strokes(uint32_t now) { // true = a wiggle with 4 reversals
    if (g.no_stroke) return false;
    if (!g.sign) {
        if (abs(g.x) < 100 && abs(g.y) < 100) return false;
        g.vertical = abs(g.y) > abs(g.x);
        g.sign     = (g.vertical ? g.y : g.x) < 0 ? -1 : 1;
    }
    int32_t c = g.vertical ? g.y : g.x, p = g.vertical ? g.x : g.y;
    int32_t back = (g.ec - c) * g.sign;
    if (back >= max32(50, abs(g.ec - g.tc) / 5)) { // turned around
        end_stroke();
        back = -1;
    }
    if (back < 0) {
        g.ec    = c;
        g.ep    = p;
        g.epath = g.path;
        g.et    = now;
    }
    return g.n >= 4 && !g.no_stroke && now - g.start <= BG_LIMIT_MS && good_stroke();
}

// The ball has stopped: four strokes are a double out-and-back or a wiggle with 3 reversals.
static uint8_t stopped(void) {
    if (g.no_stroke || !g.sign) return BG_NONE;
    if (g.n == 3) end_stroke();
    if (g.no_stroke || g.n != 4 || g.et - g.start > BG_LIMIT_MS) return BG_NONE;
    int32_t end = g.vertical ? g.y : g.x;
    int8_t  s   = g.pt[1] < 0 ? -1 : 1;
    int32_t one = g.pt[1] * s, two = g.pt[3] * s, out = max32(one, two), mid = g.pt[2] * s;
    if (one * 2 >= out && two * 2 >= out && one >= BG_STROKE_MIL && abs(mid) * 20 <= out * 7 && abs(g.pt[4]) * 20 <= out * 7 && abs(end) * 20 <= out * 7)
        return g.vertical ? (s < 0 ? BG_OUT_UP : BG_OUT_DOWN) : (s < 0 ? BG_OUT_LEFT : BG_OUT_RIGHT);
    if (mid * 2 <= -out) return g.vertical ? BG_WIGGLE_V : BG_WIGGLE_H; // swings to both sides of the start
    return BG_NONE; // in between: could be either, so neither
}

// Has the path gone on without turning? A straight run is not circling. Ovals have flat sides, so allow 3/8 of a loop.
static bool straight(int32_t loop, uint32_t now) {
    if (abs(g.turn - g.mark_turn) >= 32) {
        g.mark_turn = g.turn;
        g.mark_path = g.path;
        g.mark_at   = now;
    }
    return g.path - g.mark_path > loop * 3 / 8 + 60;
}

// One more piece of path, at least a step long.
static uint8_t sample(uint32_t now, bool scroll) {
    int32_t dx = g.x - g.sx, dy = g.y - g.sy;
    uint8_t dir = direction(dx, dy);
    int8_t  d   = g.turning ? (int8_t)(dir - g.dir) : 0;
    bool    cusp = abs(d) > BG_CUSP;
    g.turning   = true;
    g.dir       = dir;
    g.path += norm(dx, dy);
    if (g.state != TRY) {
        g.x -= g.sx, g.y -= g.sy, g.ax -= g.sx, g.ay -= g.sy; // only the direction matters now: keep the numbers small
        g.sx = g.x;
        g.sy = g.y;
        if (!cusp) g.turn += d;
        if (g.state == SCROLL && !cusp) g.scroll_turn += d;
        bool away = straight(g.loop, now);
        if (g.state == HOLD) {
            if (abs(g.turn) > g.peak) g.peak = abs(g.turn);
            if (away || cusp || abs(g.turn) < g.peak - BG_BACK) return fire(g.found, MOVING, now);
            if (abs(g.turn) >= BG_SCROLL) {
                g.state       = SCROLL;
                g.scroll_turn = 0;
                g.mark_at     = now;
            }
        } else if (away) {
            fire(BG_NONE, MOVING, now); // cool down as after a gesture
        }
        return BG_NONE;
    }
    g.area2 += g.sx * dy - g.sy * dx;
    g.sx = g.x;
    g.sy = g.y;
    if (g.x < g.x0) g.x0 = g.x;
    if (g.x > g.x1) g.x1 = g.x;
    if (g.y < g.y0) g.y0 = g.y;
    if (g.y > g.y1) g.y1 = g.y;
    if (!g.no_circle) {
        g.turn += d;
        if (abs(g.turn) > g.peak) g.peak = abs(g.turn);
        for (; g.marks < 16 && g.peak >= (g.marks + 1) * 32; g.marks++) {
            g.mx[g.marks] = g.x;
            g.my[g.marks] = g.y;
            if (g.marks == 7) g.one = g.path;
        }
        bool away = straight(g.peak ? g.path * 256 / g.peak : BG_FAR_MIL, now) && g.peak >= 128;
        if (cusp || away || abs(g.turn) < g.peak - BG_BACK) g.no_circle = true;
        else if (is_double_circle(now)) {
            uint8_t what = g.turn > 0 ? BG_CW : BG_CCW;
            if (!scroll) return fire(what, MOVING, now);
            g.state     = HOLD;
            g.found     = what;
            g.start     = now;
            return BG_NONE;
        }
    }
    if (strokes(now)) return fire(g.vertical ? BG_WIGGLE_V : BG_WIGGLE_H, MOVING, now);
    if ((g.no_circle && g.no_stroke) || g.path > BG_FAR_MIL || now - g.start > BG_LIMIT_MS) g.state = MOVING;
    return BG_NONE;
}

uint8_t bg_feed(int16_t dx, int16_t dy, uint16_t dpi, uint32_t now, bool scroll) {
    if (dpi < 100) dpi = 100;
    if (g.cooling && now - g.fired >= BG_COOLDOWN_MS) g.cooling = false;
    if (dx || dy) {
        g.fx += dx * 1000;
        g.fy += dy * 1000;
        g.x += g.fx / dpi;
        g.y += g.fy / dpi;
        g.fx %= dpi;
        g.fy %= dpi;
        int32_t still = max32(BG_STILL_MIL, 2000 / dpi); // two counts at a low DPI
        if (abs(g.x - g.ax) > still || abs(g.y - g.ay) > still) {
            if (g.state == READY) {
                if (g.cooling) g.state = MOVING;
                else begin(now);
            }
            if (g.state == MOVING) g.x = g.y = 0;
            g.ax = g.x;
            g.ay = g.y;
            g.at = now;
        }
    }
    if (g.state != MOVING && g.state != READY) {
        if (abs(g.x) > BG_FAR_MIL || abs(g.y) > BG_FAR_MIL) {
            uint8_t what = g.state == HOLD ? g.found : BG_NONE;
            bg_reset(now);
            return what == BG_NONE ? what : fire(what, MOVING, now);
        }
        if (g.state == HOLD && now - g.start >= BG_HOLD_MS) return fire(g.found, MOVING, now);
        if (g.state == SCROLL && now - g.mark_at >= BG_FLOW_MS) return fire(BG_NONE, MOVING, now);
        int32_t step = max32(BG_STEP_MIL, 3000 / dpi);
        if (abs(g.x - g.sx) >= step || abs(g.y - g.sy) >= step) {
            uint8_t what = sample(now, scroll);
            if (what != BG_NONE) return what;
        }
    }
    if (now - g.at < BG_PAUSE_MS) return BG_NONE;
    uint8_t was = g.state;
    g.state     = READY;
    g.at        = now - BG_PAUSE_MS; // stays "long enough" however long the ball rests: the clock wraps
    if (was == TRY) {
        uint8_t what = stopped();
        if (what != BG_NONE) return fire(what, READY, now);
    }
    if (was == HOLD) return fire(g.found, READY, now);
    if (was == SCROLL) fire(BG_NONE, READY, now);
    return BG_NONE;
}
