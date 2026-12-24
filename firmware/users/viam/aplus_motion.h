// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#define AP_MOTION_OFFSET 1022 // 446 before v20
#define AP_CANCEL_X 1
#define AP_CANCEL_Y 2
void motion_init(bool reset);
void motion_tick(void);
void motion_reset_drag(void);
void motion_reset_cursor(void);
void motion_cursor(report_mouse_t *r);
uint8_t motion_drag(report_mouse_t *r);
bool motion_adaptive_axis(void);
int32_t motion_knob(int32_t delta, uint32_t elapsed, int32_t *fraction);
bool motion_via(uint8_t id, uint8_t *d, bool write);
