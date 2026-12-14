/* Copyright 2025 Plodah
 * Copyright 2023 Colin Lam (Ploopy Corporation)
 * Copyright 2020 Christopher Courtney, aka Drashna Jael're  (@drashna) <drashna@live.com>
 * Copyright 2019 Sunjun Kim
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

 #if defined(BETTER_DRAGSCROLL)
    #include QMK_KEYBOARD_H
    #include "better_dragscroll.h"
    #include "ploopy_via.h"
    #if defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
      #include "dragscroll_straighten.h"
    #endif // defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)

    int16_t ap_scroll_notch(void); // keymap.c: 120 on Windows/Linux hi-res, 1 elsewhere

    int16_t accumulated_h = 0;
    int16_t accumulated_v = 0;
    int32_t accumulated_q_h = 0, accumulated_q_v = 0; // A+: quarter-unit drag scroll remainders

    void better_dragscroll_init(void){
        ds_state = dragscroll_state_default;
    }

    void better_dragscroll_resetacc(void){
        accumulated_h = 0;
        accumulated_v = 0;
        accumulated_q_h = accumulated_q_v = 0;
        #if defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
            drgstraight_reset();
        #endif // defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
    }

    void better_dragscroll_momentary(bool pressed){
        dprintf("ds_mo\n");
        ds_state.enabled_bypress = pressed;
        ds_state.toggled = false;
        if(pressed){
            better_dragscroll_resetacc();
        }
    }

    void better_dragscroll_set_toggled(bool enabled){
        bool was_on = ds_state.enabled_bypress;
        ds_state.enabled_bypress = enabled;
        ds_state.toggled = enabled;
        if(enabled && !was_on){
            better_dragscroll_resetacc();
        }
    }

    static bool better_dragscroll_should_end_on_keypress(void){
        #if defined(BETTER_DRAGSCROLL_INDEFINITE)
            return false;
        #elif defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
            return ploopyvia_config.dragscroll_enable_end_on_keypress;
        #elif defined(BETTER_DRAGSCROLL_END_ON_KEYPRESS)
            return true;
        #else
            return false;
        #endif
    }

    static void better_dragscroll_end_on_keypress(void) {
        if (!better_dragscroll_should_end_on_keypress()) return;
        if (ds_state.toggled) better_dragscroll_set_toggled(false);
    }

    report_mouse_t pointing_device_task_better_dragscroll(report_mouse_t mouse_report) {
        #if defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
            if(ploopyvia_config.pointer_invert_h){
                mouse_report.x = -mouse_report.x;
            }
            if(ploopyvia_config.pointer_invert_v){
                mouse_report.y = -mouse_report.y;
            }
        #else
            #if defined(BETTER_DRAGSCROLL_POINTERINVERT_X)
                mouse_report.x = -mouse_report.x;
            #endif // BETTER_DRAGSCROLL_POINTERINVERT_X
            #if defined(BETTER_DRAGSCROLL_POINTERINVERT_Y)
                mouse_report.y = -mouse_report.y;
            #endif // BETTER_DRAGSCROLL_POINTERINVERT_Y
        #endif // defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)

        if (ds_state.enabled_bylock || ds_state.enabled_bypress) {
            accumulated_v += mouse_report.y;
            accumulated_h += mouse_report.x;
            #if defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
                if(ploopyvia_config.dragscroll_straighten_sensitivity){
                    mouse_report = pointing_device_task_dragscroll_straighten(mouse_report);
                    if ( drgstraight_cancel_x ){ accumulated_h = 0; accumulated_q_h = 0; }
                    if ( drgstraight_cancel_y ){ accumulated_v = 0; accumulated_q_v = 0; }
                }
            #endif // defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)

            #if defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
                int32_t scale = 4 * (int32_t)ap_scroll_notch();
                if(ploopyvia_config.dragscroll_divisor_h > 0){
                    // A+: divisor is stored in quarters, so divide quarter-units to keep 0.25 steps.
                    // Scaled by the host notch so a divisor means the same ball travel per notch on every OS.
                    accumulated_q_h += (int32_t)mouse_report.x * scale;
                    int32_t out_h = accumulated_q_h / ploopyvia_config.dragscroll_divisor_h;
                    out_h = MIN(MAX(out_h, INT16_MIN), INT16_MAX);
                    mouse_report.h = ploopyvia_config.dragscroll_invert_h ? -out_h : out_h;
                    accumulated_q_h %= ploopyvia_config.dragscroll_divisor_h;
                }
                if(ploopyvia_config.dragscroll_divisor_v > 0){
                    accumulated_q_v += (int32_t)mouse_report.y * scale;
                    int32_t out_v = accumulated_q_v / ploopyvia_config.dragscroll_divisor_v;
                    out_v = MIN(MAX(out_v, INT16_MIN), INT16_MAX);
                    mouse_report.v = ploopyvia_config.dragscroll_invert_v ? -out_v : out_v;
                    accumulated_q_v %= ploopyvia_config.dragscroll_divisor_v;
                }
            #else // defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
                mouse_report.h = (accumulated_h) / BETTER_DRAGSCROLL_DIVISOR_H;
                if(ploopyvia_config.dragscroll_invert_h){mouse_report.h = -mouse_report.h; }
                accumulated_h = (accumulated_h) % BETTER_DRAGSCROLL_DIVISOR_H;

                mouse_report.v = (accumulated_v) / BETTER_DRAGSCROLL_DIVISOR_V;
                if(ploopyvia_config.dragscroll_invert_v){mouse_report.v = -mouse_report.v; }
                accumulated_v = (accumulated_v) % BETTER_DRAGSCROLL_DIVISOR_V;
            #endif // defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)

            // Clear the X and Y values of the mouse report
            mouse_report.x = 0;
            mouse_report.y = 0;
        }
        else{
            better_dragscroll_resetacc();
        }
        return mouse_report;
    }

    #if defined(BETTER_DRAGSCROLL_SCRLK_ENABLE) || defined(BETTER_DRAGSCROLL_CAPLK_ENABLE) || defined(BETTER_DRAGSCROLL_NUMLK_ENABLE) || (defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS))
    bool led_update_better_dragscroll(led_t led_state) {
        if( false
        #if (defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS))
            || ( ploopyvia_config.dragscroll_enable_caps == 1 && led_state.caps_lock)
            || ( ploopyvia_config.dragscroll_enable_caps == 2 && ! led_state.caps_lock )
            || ( ploopyvia_config.dragscroll_enable_num == 1 && led_state.num_lock)
            || ( ploopyvia_config.dragscroll_enable_num == 2 && ! led_state.num_lock )
            || ( ploopyvia_config.dragscroll_enable_scroll == 1 && led_state.scroll_lock)
            || ( ploopyvia_config.dragscroll_enable_scroll == 2 && ! led_state.scroll_lock )
            || ( ploopyvia_config.dragscroll_enable_layer_a == get_highest_layer(layer_state | default_layer_state) )
            || ( ploopyvia_config.dragscroll_enable_layer_b == get_highest_layer(layer_state | default_layer_state) )
            || ( ploopyvia_config.dragscroll_enable_permanently )
        #else // (defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS))
            #if defined(BETTER_DRAGSCROLL_SCRLK_ENABLE)
                || led_state.scroll_lock
            #endif // BETTER_DRAGSCROLL_SCRLK_ENABLE
            #if defined(BETTER_DRAGSCROLL_CAPLK_ENABLE)
                || led_state.caps_lock
            #endif // BETTER_DRAGSCROLL_CAPLK_ENABLE
            #if defined(BETTER_DRAGSCROLL_NUMLK_ENABLE)
                || led_state.num_lock
            #endif // BETTER_DRAGSCROLL_NUMLK_ENABLE
        #endif // (defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS))
        ){
            ds_state.enabled_bylock = true;
            better_dragscroll_resetacc();
        }
        else {
            ds_state.enabled_bylock = false;
        }
        dprintf("ds_en_bylock %d\n",ds_state.enabled_bylock);
        return true;
    }
    #endif // defined(DRAGSCROLL_SCRLK_ENABLE) || defined(DRAGSCROLL_CAPLK_ENABLE)
#endif // defined(BETTER_DRAGSCROLL)
