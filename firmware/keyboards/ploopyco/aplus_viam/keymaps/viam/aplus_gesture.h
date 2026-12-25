// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
#include <stdbool.h>

// Free-ball gestures: recognized from ball movement alone, no button held. Detector only: no QMK calls, no storage.
// Order is part of the saved layout and of the page (via.js ballGestures).
enum { BG_CW, BG_CCW, BG_WIGGLE_V, BG_WIGGLE_H, BG_OUT_UP, BG_OUT_DOWN, BG_OUT_LEFT, BG_OUT_RIGHT, BG_COUNT, BG_NONE = 0xFF };

// Feed every ball report, zero movement included. x right, y down, as the pointer moves on the screen.
// scroll = circle to scroll is on: a double circle then waits to see whether the circling goes on.
// Returns the gesture that was just completed, or BG_NONE. At most one per movement.
uint8_t bg_feed(int16_t dx, int16_t dy, uint16_t dpi, uint32_t now, bool scroll);
// Something else is using the ball or the buttons: forget everything. A new pause is needed afterwards.
void bg_reset(uint32_t now);
bool bg_scrolling(void);
// Circling since the last call while scrolling. 256 = one full circle, clockwise positive.
int16_t bg_take_turn(void);
