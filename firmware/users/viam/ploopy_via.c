#if defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
    #include QMK_KEYBOARD_H
    #define VIA_DPI_STORE_RATIO 100
    #include "ploopy_via.h"
    _Static_assert(sizeof(via_ploopystuff_config) <= EECONFIG_USER_DATA_SIZE, "config storage insufficient!");
    //_Static_assert(sizeof(via_ploopystuff_config) != EECONFIG_USER_DATA_SIZE, "config storage incorrect!");

    #define COMBINE_UINT8(a, b) ((a << 8) | b)
    void ploopyvia_config_load(void) {
        // ploopyvia_config.raw = eeconfig_read_user();
        eeconfig_read_user_datablock(&ploopyvia_config, 0, sizeof(ploopyvia_config)); // A+: block shares the datablock
    }

    void ploopyvia_config_save(void) {
        // eeconfig_update_user(ploopyvia_config.raw);
        eeconfig_update_user_datablock(&ploopyvia_config, 0, sizeof(ploopyvia_config));
    }

    #if defined(COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE)
        void update_msjiggler(bool action) {
            if( jiggler_get_state() ^ (action) ) {
                // ^ is an XOR, buddy
                jiggler_toggle();
            }
            ploopyvia_config.msjiggler_enabled = action;
        }
    #endif // COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE

    void update_dpi(void) {
        for (int i=0; i<5; i++){
            dpi_array[i] = ploopyvia_config.dpi_presets[i];
        }
        pointing_device_set_cpi(dpi_array[keyboard_config.dpi_config]);
        pvv_dprintf("Set CPI:%d\n", dpi_array[keyboard_config.dpi_config]);
        eeconfig_update_kb(keyboard_config.raw);
    }

    #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
        void pmw_rotation_update_via(void) {
            int8_t pmw_rotation_temp;
            if(ploopyvia_config.pointer_rotation_is_ccw){
                pmw_rotation_temp = ploopyvia_config.pointer_rotation_value;
            }
            else{
                pmw_rotation_temp = - ploopyvia_config.pointer_rotation_value;
            }
            pmw_rotation_set_config(true, pmw_rotation_temp);
            pmw_rotation_config_to_sensor();
        }
        void pmw_rotation_update_via_keypress(void) {
            int8_t pmw_rotation_temp = pmw_rotation_get_config();
            if(pmw_rotation_temp < 0){
                ploopyvia_config.pointer_rotation_value = - pmw_rotation_temp;
                ploopyvia_config.pointer_rotation_is_ccw = 0;
            }
            else{
                ploopyvia_config.pointer_rotation_value = pmw_rotation_temp;
                ploopyvia_config.pointer_rotation_is_ccw = 1;
            }
        }
    #endif // COMMUNITY_MODULE_PMW_ROTATION_ENABLE

    #if defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)
        void update_pointing_acceleration (void){
            pointing_device_accel_enabled(ploopyvia_config.pointing_accel_enabled);
            pointing_device_accel_set_takeoff((float) ploopyvia_config.pointing_accel_takeoff/100);
            pointing_device_accel_set_growth_rate((float) ploopyvia_config.pointing_accel_growth_rate/100);
            pointing_device_accel_set_offset((float) ploopyvia_config.pointing_accel_offset/100);
            pointing_device_accel_set_limit((float) ploopyvia_config.pointing_accel_limit/100);

            pv_dprintf("MA: e:%d t:%.3f g:%.3f o:%.3f l: %.3f\n",
                pointing_device_accel_get_enabled(),
                pointing_device_accel_get_takeoff(),
                pointing_device_accel_get_growth_rate(),
                pointing_device_accel_get_offset(),
                pointing_device_accel_get_limit()
            );
            pvv_dprintf("MACCEL: ena:%d tak:%.3f grw:%.3f off:%.3f lim: %.3f\n",
                pointing_device_accel_get_enabled(),
                pointing_device_accel_get_takeoff(),
                pointing_device_accel_get_growth_rate(),
                pointing_device_accel_get_offset(),
                pointing_device_accel_get_limit()
            );
        };
    #endif // defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)

    #if defined(COMMUNITY_MODULE_BASIC_POINTING_ACCELERATION_ENABLE)
        void update_pointing_acceleration (void){
            g_basic_pointing_acceleration_config.enabled     = ploopyvia_config.pointing_accel_enabled;
            g_basic_pointing_acceleration_config.growth_rate = ploopyvia_config.pointing_accel_growth_rate;
            g_basic_pointing_acceleration_config.offset      = ploopyvia_config.pointing_accel_offset;
            g_basic_pointing_acceleration_config.limit       = ploopyvia_config.pointing_accel_limit;
            pv_dprintf("MA: e:%d g:%.3f o:%.3f l: %.3f\n",
                g_basic_pointing_acceleration_config.enabled,
                g_basic_pointing_acceleration_config.growth_rate,
                g_basic_pointing_acceleration_config.offset,
                g_basic_pointing_acceleration_config.limit
            );
            pvv_dprintf("MACCEL_BASIC: ena:%d tak:%.3f grw:%.3f off:%.3f lim: %.3f\n",
                g_basic_pointing_acceleration_config.enabled,
                g_basic_pointing_acceleration_config.growth_rate,
                g_basic_pointing_acceleration_config.offset,
                g_basic_pointing_acceleration_config.limit
            );
        }
    #endif // defined(COMMUNITY_MODULE_BASIC_POINTING_ACCELERATION_ENABLE)

    void keyboard_post_init_user_viamenus(void) {
        ploopyvia_config_load();
        // Did this do anything important? Maybe find another way to check for invalid 0 value
        /*
        if(ploopyvia_config.dpi_multiplier == 0){
            eeconfig_init_user();
        }
        */
        update_dpi();
        #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
            pmw_rotation_update_via();
        #endif // COMMUNITY_MODULE_PMW_ROTATION_ENABLE
        #if defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
            drgstraight_set_sensitivity( ploopyvia_config.dragscroll_straighten_sensitivity );
        #endif // defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
        #if(defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)||defined(COMMUNITY_MODULE_BASIC_POINTING_ACCELERATION_ENABLE))
            update_pointing_acceleration();
        #endif // COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE
        #if defined(PLOOPY_MSGESTURE_ENABLE)
            ploopy_msGestureUpdate();
        #endif // defined(PLOOPY_MSGESTURE_ENABLE)
        #if defined(COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE)
            update_msjiggler(ploopyvia_config.msjiggler_enabled);
        #endif // COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE
        led_update_better_dragscroll(host_keyboard_led_state());
        pvv_dprintf("keyboard_post_init_user\n");
    }

    void eeconfig_init_user(void) {
        ploopyvia_config = ploopyvia_config_default;
        eeconfig_init_aplus(); // A+: own defaults, may adjust plodah defaults
        ploopyvia_config_save();
        pvv_dprintf("eeconfig_init_user\n");
    }

    void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
        // data = [ command_id, channel_id, value_id, value_data ]
        uint8_t *command_id        = &(data[0]);
        uint8_t *channel_id        = &(data[1]);
        uint8_t *value_id_and_data = &(data[2]);

        if ( *channel_id == id_custom_channel ) {
            switch ( *command_id )
            {
                case id_custom_set_value:
                {
                    ploopyvia_config_set_value(value_id_and_data);
                    break;
                }
                case id_custom_get_value:
                {
                    ploopyvia_config_get_value(value_id_and_data);
                    break;
                }
                case id_custom_save:
                {
                    ploopyvia_config_save();
                    break;
                }
                default:
                {
                    *command_id = id_unhandled;
                    break;
                }
            }
            return;
        }

        *command_id = id_unhandled;
    }

    void ploopyvia_config_set_value( uint8_t *data ) {
        uint8_t *value_id   = &(data[0]);
        uint8_t *value_data = &(data[1]);

        switch ( *value_id ) {
            case id_ploopystuff_dpi_activepreset:
                if (*value_data >= 5) break; // A+: host input indexes dpi_array[5]
                keyboard_config.dpi_config = *value_data;
                pv_dprintf("dpip:%d\n", keyboard_config.dpi_config);
                pvv_dprintf("dpi_activepreset:%d\n", keyboard_config.dpi_config);
                update_dpi();
                break;

            #ifdef COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE
                case id_ploopystuff_msjiggler_enabled:
                    pv_dprintf("msjg\n");
                    update_msjiggler(*value_data);
                    break;
            #endif // def COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE

            case id_ploopystuff_pointer_invert_h:
                ploopyvia_config.pointer_invert_h = *value_data;
                pv_dprintf("invh:%d\n", ploopyvia_config.pointer_invert_h);
                pvv_dprintf("pointer_invert_h:%d\n", ploopyvia_config.pointer_invert_h);

                break;

            case id_ploopystuff_pointer_invert_v:
                ploopyvia_config.pointer_invert_v = *value_data;
                pv_dprintf("invv:%d\n", ploopyvia_config.pointer_invert_v);
                pvv_dprintf("pointer_invert_v:%d\n", ploopyvia_config.pointer_invert_v);
                break;

            #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
                case id_ploopystuff_pointer_rotation_value:
                        ploopyvia_config.pointer_rotation_value = *value_data;
                        pv_dprintf("rotv:%d\n", ploopyvia_config.pointer_rotation_value);
                        pvv_dprintf("pointer_rotation_value:%d\n", ploopyvia_config.pointer_rotation_value);
                        pmw_rotation_update_via();
                    break;

                case id_ploopystuff_pointer_rotation_is_ccw:
                        ploopyvia_config.pointer_rotation_is_ccw = *value_data;
                        pv_dprintf("rotc:%d\n", ploopyvia_config.pointer_rotation_is_ccw);
                        pvv_dprintf("pointer_rotation_is_ccw:%d\n", ploopyvia_config.pointer_rotation_is_ccw);
                        pmw_rotation_update_via();
                    break;
            #endif // COMMUNITY_MODULE_PMW_ROTATION_ENABLE

            #if defined(PLOOPY_MSGESTURE_ENABLE)
                case id_ploopystuff_gesture_count:
                    ploopyvia_config.gesture_count = *value_data;
                    ploopy_msGestureUpdate();
                    pv_dprintf("gstc:%d\n", ploopyvia_config.gesture_count);
                    pvv_dprintf("gesture_count:%d\n", ploopyvia_config.gesture_count);
                    break;

                case id_ploopystuff_gesture_action_h:
                    ploopyvia_config.gesture_action_h = *value_data;
                    ploopy_msGestureUpdate();
                    pv_dprintf("gstah:%d\n", ploopyvia_config.gesture_action_h);
                    pvv_dprintf("gesture_action_h:%d\n", ploopyvia_config.gesture_action_h);
                    break;

                case id_ploopystuff_gesture_action_v:
                    ploopyvia_config.gesture_action_v = *value_data;
                    ploopy_msGestureUpdate();
                    pv_dprintf("gstav:%d\n", ploopyvia_config.gesture_action_v);
                    pvv_dprintf("gesture_action_v:%d\n", ploopyvia_config.gesture_action_v);
                    break;
            #endif // defined(PLOOPY_MSGESTURE_ENABLE)
            #if defined(COMBO_ENABLE)
                case id_ploopystuff_combos_enabled:
                    ploopyvia_config.combos_enabled = *value_data;
                    pv_dprintf("cmbe:%d\n", ploopyvia_config.combos_enabled);
                    pvv_dprintf("combos_enabled:%d\n", ploopyvia_config.combos_enabled);
                    break;
            #endif // defined(COMBO_ENABLE))

            case id_ploopystuff_dragscroll_invert_h:
                ploopyvia_config.dragscroll_invert_h = *value_data;
                pvv_dprintf("dragscroll_invert_h:%d\n", ploopyvia_config.dragscroll_invert_h);
                break;

            case id_ploopystuff_dragscroll_invert_v:
                ploopyvia_config.dragscroll_invert_v = *value_data;
                pvv_dprintf("dragscroll_invert_v:%d\n", ploopyvia_config.dragscroll_invert_v);
                break;

            case id_ploopystuff_dragscroll_divisor_h:
                ploopyvia_config.dragscroll_divisor_h = *value_data;
                pv_dprintf("dsdh:%d\n", ploopyvia_config.dragscroll_divisor_h);
                pvv_dprintf("dragscroll_divisor_h:%d\n", ploopyvia_config.dragscroll_divisor_h);
                break;

            case id_ploopystuff_dragscroll_divisor_v:
                ploopyvia_config.dragscroll_divisor_v = *value_data;
                pv_dprintf("dsdv:%d\n", ploopyvia_config.dragscroll_divisor_v);
                pvv_dprintf("dragscroll_divisor_v:%d\n", ploopyvia_config.dragscroll_divisor_v);
                break;

            case id_ploopystuff_dragscroll_enable_caps:
                ploopyvia_config.dragscroll_enable_caps = *value_data;
                pvv_dprintf("dragscroll_enable_caps: %d\n", ploopyvia_config.dragscroll_enable_caps);
                led_update_better_dragscroll(host_keyboard_led_state());
                break;

            case id_ploopystuff_dragscroll_enable_num:
                ploopyvia_config.dragscroll_enable_num = *value_data;
                pvv_dprintf("dragscroll_enable_num: %d\n", ploopyvia_config.dragscroll_enable_num);
                led_update_better_dragscroll(host_keyboard_led_state());
                break;

            case id_ploopystuff_dragscroll_enable_scroll:
                ploopyvia_config.dragscroll_enable_scroll = *value_data;
                pvv_dprintf("dragscroll_enable_scroll: %d\n", ploopyvia_config.dragscroll_enable_scroll);
                led_update_better_dragscroll(host_keyboard_led_state());
                break;

            case id_ploopystuff_dragscroll_enable_end_on_keypress:
                ploopyvia_config.dragscroll_enable_end_on_keypress = *value_data;
                pvv_dprintf("dragscroll_enable_end_on_keypress: %d\n", ploopyvia_config.dragscroll_enable_end_on_keypress);
                break;

            case id_ploopystuff_dragscroll_enable_permanently:
                ploopyvia_config.dragscroll_enable_permanently = *value_data;
                pvv_dprintf("dragscroll_enable_permanently: %d\n", ploopyvia_config.dragscroll_enable_permanently);
                led_update_better_dragscroll(host_keyboard_led_state());
                break;

            case id_ploopystuff_dragscroll_enable_layer_a:
                ploopyvia_config.dragscroll_enable_layer_a = *value_data;
                pvv_dprintf("dragscroll_enable_layer_a: %d\n", ploopyvia_config.dragscroll_enable_layer_a);
                led_update_better_dragscroll(host_keyboard_led_state());
                break;

            case id_ploopystuff_dragscroll_enable_layer_b:
                ploopyvia_config.dragscroll_enable_layer_b = *value_data;
                pvv_dprintf("dragscroll_enable_layer_b: %d\n", ploopyvia_config.dragscroll_enable_layer_b);
                led_update_better_dragscroll(host_keyboard_led_state());
                break;

            case id_ploopystuff_dpi_presets:
                if (value_data[0] >= 5) break; // A+: bounds check host index
                ploopyvia_config.dpi_presets[value_data[0]] = (value_data[1] * VIA_DPI_STORE_RATIO );
                pv_dprintf("dpi[%d]:%d\n", value_data[0], value_data[1]);
                pvv_dprintf("dpi_presets[%d]: %d\n", value_data[0], value_data[1]);
                update_dpi();
                break;

            case id_ploopystuff_sniper_a_dpi:
                ploopyvia_config.sniper_a_dpi = ((uint8_t)*value_data * VIA_DPI_STORE_RATIO );
                pv_dprintf("snpa:%d\n", ploopyvia_config.sniper_a_dpi);
                pvv_dprintf("sniper_a_dpi: %d\n", ploopyvia_config.sniper_a_dpi);
                break;

            case id_ploopystuff_sniper_b_dpi:
                ploopyvia_config.sniper_b_dpi = ((uint8_t)*value_data * VIA_DPI_STORE_RATIO);
                pv_dprintf("snpb:%d\n", ploopyvia_config.sniper_b_dpi);
                pvv_dprintf("sniper_b_dpi: %d\n", ploopyvia_config.sniper_b_dpi);
                break;

            #if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
                case id_ploopystuff_dragscroll_straighten_sensitivity:
                    ploopyvia_config.dragscroll_straighten_sensitivity = *value_data;
                    drgstraight_set_sensitivity( ploopyvia_config.dragscroll_straighten_sensitivity );
                    pv_dprintf("dstr:%d\n", ploopyvia_config.dragscroll_straighten_sensitivity);
                    pvv_dprintf("dragscroll_straighten_sensitivity: %d\n", ploopyvia_config.dragscroll_straighten_sensitivity);
                    break;
            #endif // defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)

            case id_ploopystuff_dpi_as_slider:
                ploopyvia_config.dpi_as_slider = *value_data;
                pv_dprintf("dpsl:%d\n", ploopyvia_config.dpi_as_slider);
                pvv_dprintf("dpi_as_slider: %d\n", ploopyvia_config.dpi_as_slider);
                break;

            #if(defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)||defined(COMMUNITY_MODULE_BASIC_POINTING_ACCELERATION_ENABLE))
                case id_pointing_accel_enabled:
                    ploopyvia_config.pointing_accel_enabled = value_data[0];
                    update_pointing_acceleration();
                    break;

                case id_pointing_accel_takeoff:
                    ploopyvia_config.pointing_accel_takeoff = COMBINE_UINT8(value_data[0], value_data[1]);
                    update_pointing_acceleration();
                    break;

                case id_pointing_accel_growth_rate:
                    ploopyvia_config.pointing_accel_growth_rate = COMBINE_UINT8(value_data[0], value_data[1]);
                    update_pointing_acceleration();
                    break;

                case id_pointing_accel_offset:
                    ploopyvia_config.pointing_accel_offset = COMBINE_UINT8(value_data[0], value_data[1]);
                    update_pointing_acceleration();
                    break;

                case id_pointing_accel_limit:
                    ploopyvia_config.pointing_accel_limit = value_data[0];
                    update_pointing_acceleration();
                    break;
            #endif // defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)

            case id_ploopystuff_task_switch_delay:
                ploopyvia_config.task_switch_delay = MIN(COMBINE_UINT8(value_data[0], value_data[1]), 10000);
                break;
            default: aplus_via_set(*value_id, value_data); break; // A+
        }
    }

    void ploopyvia_config_get_value( uint8_t *data ) {
        uint8_t *value_id   = &(data[0]);
        uint8_t *value_data = &(data[1]);

        switch ( *value_id ) {
            case id_ploopystuff_dpi_activepreset:
                *value_data = keyboard_config.dpi_config;
                pv_dprintf("dpip:%d\n", keyboard_config.dpi_config);
                pvv_dprintf("dpi_preset: %d\n", keyboard_config.dpi_config);
                break;

            #ifdef COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE
                case id_ploopystuff_msjiggler_enabled:
                    pv_dprintf("msjg:%d\n", jiggler_get_state());
                    pvv_dprintf("msjiggler_enabled true \n");
                    *value_data = jiggler_get_state();
                    *value_data = true;
                    break;
            #endif // def COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE

            case id_ploopystuff_pointer_invert_h:
                *value_data = ploopyvia_config.pointer_invert_h;
                pv_dprintf("invh:%d\n", ploopyvia_config.pointer_invert_h);
                pvv_dprintf("pointer_invert_h:%d\n", ploopyvia_config.pointer_invert_h);
                break;

            case id_ploopystuff_pointer_invert_v:
                *value_data = ploopyvia_config.pointer_invert_v;
                pv_dprintf("invv:%d\n", ploopyvia_config.pointer_invert_v);
                pvv_dprintf("pointer_invert_v:%d\n", ploopyvia_config.pointer_invert_v);
                break;

            #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
                case id_ploopystuff_pointer_rotation_value:
                    *value_data = ploopyvia_config.pointer_rotation_value;
                    pv_dprintf("rotv:%d\n", ploopyvia_config.pointer_rotation_value);
                    pvv_dprintf("pointer_rotation_value:%d\n", ploopyvia_config.pointer_rotation_value);
                    break;

                case id_ploopystuff_pointer_rotation_is_ccw:
                    *value_data = ploopyvia_config.pointer_rotation_is_ccw;
                    pv_dprintf("rotc:%d\n", ploopyvia_config.pointer_rotation_is_ccw);
                    pvv_dprintf("pointer_rotation_is_ccw:%d\n", ploopyvia_config.pointer_rotation_is_ccw);
                    break;
            #endif // COMMUNITY_MODULE_PMW_ROTATION_ENABLE

            #if defined(PLOOPY_MSGESTURE_ENABLE)
                case id_ploopystuff_gesture_count:
                    *value_data = ploopyvia_config.gesture_count;
                    pv_dprintf("gstc:%d\n", ploopyvia_config.gesture_count);
                    pvv_dprintf("gesture_count:%d\n", ploopyvia_config.gesture_count);
                    break;

                case id_ploopystuff_gesture_action_h:
                    *value_data = ploopyvia_config.gesture_action_h;
                    pv_dprintf("gstah:%d\n", ploopyvia_config.gesture_action_h);
                    pvv_dprintf("gesture_action_h:%d\n", ploopyvia_config.gesture_action_h);
                    break;

                case id_ploopystuff_gesture_action_v:
                    *value_data = ploopyvia_config.gesture_action_v;
                    pv_dprintf("gstav:%d\n", ploopyvia_config.gesture_action_v);
                    pvv_dprintf("gesture_action_v:%d\n", ploopyvia_config.gesture_action_v);
                    break;
            #endif // defined(PLOOPY_MSGESTURE_ENABLE)

            #if defined(COMBO_ENABLE)
                case id_ploopystuff_combos_enabled:
                    *value_data = ploopyvia_config.combos_enabled;
                    pv_dprintf("cmbe:%d\n", ploopyvia_config.combos_enabled);
                    pvv_dprintf("combos_enabled:%d\n", ploopyvia_config.combos_enabled);
                    break;
            #endif // defined(PLOOPY_MSGESTURE_ENABLE))

            case id_ploopystuff_dragscroll_invert_h:
                *value_data = ploopyvia_config.dragscroll_invert_h;
                pv_dprintf("dsih:%d\n", ploopyvia_config.dragscroll_invert_h);
                pvv_dprintf("dragscroll_invert_h:%d\n", ploopyvia_config.dragscroll_invert_h);
                break;

            case id_ploopystuff_dragscroll_invert_v:
                *value_data = ploopyvia_config.dragscroll_invert_v;
                pv_dprintf("dsiv:%d\n", ploopyvia_config.dragscroll_invert_v);
                pvv_dprintf("dragscroll_invert_v:%d\n", ploopyvia_config.dragscroll_invert_v);
                break;

            case id_ploopystuff_dragscroll_divisor_h:
                *value_data = ploopyvia_config.dragscroll_divisor_h;
                pv_dprintf("dsdh:%d\n", ploopyvia_config.dragscroll_divisor_h);
                pvv_dprintf("dragscroll_divisor_h:%d\n", ploopyvia_config.dragscroll_divisor_h);
                break;

            case id_ploopystuff_dragscroll_divisor_v:
                *value_data = ploopyvia_config.dragscroll_divisor_v;
                pv_dprintf("dsdv:%d\n", ploopyvia_config.dragscroll_divisor_v);
                pvv_dprintf("dragscroll_divisor_v:%d\n", ploopyvia_config.dragscroll_divisor_v);
                break;

            case id_ploopystuff_dragscroll_enable_caps:
                *value_data = ploopyvia_config.dragscroll_enable_caps;
                pv_dprintf("dsec:%d\n", ploopyvia_config.dragscroll_enable_caps);
                pvv_dprintf("dragscroll_enable_caps: %d\n", ploopyvia_config.dragscroll_enable_caps);
                break;

            case id_ploopystuff_dragscroll_enable_num:
                *value_data = ploopyvia_config.dragscroll_enable_num;
                pv_dprintf("dsen:%d\n", ploopyvia_config.dragscroll_enable_num);
                pvv_dprintf("dragscroll_enable_num: %d\n", ploopyvia_config.dragscroll_enable_num);
                break;

            case id_ploopystuff_dragscroll_enable_scroll:
                *value_data = ploopyvia_config.dragscroll_enable_scroll;
                pv_dprintf("dses:%d\n", ploopyvia_config.dragscroll_enable_scroll);
                pvv_dprintf("dragscroll_enable_scroll: %d\n", ploopyvia_config.dragscroll_enable_scroll);
                break;

            case id_ploopystuff_dragscroll_enable_end_on_keypress:
                *value_data = ploopyvia_config.dragscroll_enable_end_on_keypress;
                pv_dprintf("dskp:%d\n", ploopyvia_config.dragscroll_enable_end_on_keypress);
                pvv_dprintf("dragscroll_enable_end_on_keypress: %d\n", ploopyvia_config.dragscroll_enable_end_on_keypress);
                break;

            case id_ploopystuff_dragscroll_enable_permanently:
                *value_data = ploopyvia_config.dragscroll_enable_permanently;
                pv_dprintf("dsep:%d\n", ploopyvia_config.dragscroll_enable_permanently);
                pvv_dprintf("dragscroll_enable_permanently: %d\n", ploopyvia_config.dragscroll_enable_permanently);
                break;

            case id_ploopystuff_dragscroll_enable_layer_a:
                *value_data = ploopyvia_config.dragscroll_enable_layer_a;
                pv_dprintf("dsla:%d\n", ploopyvia_config.dragscroll_enable_layer_a);
                pvv_dprintf("dragscroll_enable_layer_a: %d\n", ploopyvia_config.dragscroll_enable_layer_a);
                break;

            case id_ploopystuff_dragscroll_enable_layer_b:
                *value_data = ploopyvia_config.dragscroll_enable_layer_b;
                pv_dprintf("dslb:%d\n", ploopyvia_config.dragscroll_enable_layer_b);
                pvv_dprintf("dragscroll_enable_layer_b: %d\n", ploopyvia_config.dragscroll_enable_layer_b);
                break;

            case id_ploopystuff_dpi_presets:
                if (value_data[0] >= 5) break; // A+: bounds check host index
                value_data[1] = ploopyvia_config.dpi_presets[value_data[0]] / VIA_DPI_STORE_RATIO;
                pv_dprintf("dpi[%d]:%d\n", value_data[0], ploopyvia_config.dpi_presets[value_data[0]]);
                pvv_dprintf("dpi_presets[%d]: %d\n", value_data[0], ploopyvia_config.dpi_presets[value_data[0]]);
                break;

            case id_ploopystuff_sniper_a_dpi:
                *value_data = ploopyvia_config.sniper_a_dpi / VIA_DPI_STORE_RATIO;
                pv_dprintf("snpa:%d\n", ploopyvia_config.sniper_a_dpi);
                pvv_dprintf("sniper_a_dpi: %d\n", ploopyvia_config.sniper_a_dpi);
                break;

            case id_ploopystuff_sniper_b_dpi:
                *value_data = ploopyvia_config.sniper_b_dpi / VIA_DPI_STORE_RATIO;
                pv_dprintf("snpb:%d\n", ploopyvia_config.sniper_b_dpi);
                pvv_dprintf("sniper_b_dpi: %d\n", ploopyvia_config.sniper_b_dpi);
                break;

            #if defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
                case id_ploopystuff_dragscroll_straighten_sensitivity:
                    *value_data = ploopyvia_config.dragscroll_straighten_sensitivity;
                    pv_dprintf("dstr:%d\n", ploopyvia_config.dragscroll_straighten_sensitivity);
                    pvv_dprintf("dragscroll_straighten_sensitivity: %d\n", ploopyvia_config.dragscroll_straighten_sensitivity);
                    break;
            #endif // defined( COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)

            case id_ploopystuff_dpi_as_slider:
                *value_data = ploopyvia_config.dpi_as_slider;
                pvv_dprintf("dpi_as_slider: %d\n", ploopyvia_config.dpi_as_slider);
                break;

            case id_ploopystuff_config_size:
                value_data[0] = sizeof(ploopyvia_config) >> 8;
                value_data[1] = sizeof(ploopyvia_config) & 0xFF;
                pvv_dprintf("config_size: %d\n", sizeof(ploopyvia_config));
                break;

            case id_ploopystuff_feature_combos:
                #if defined(COMBO_ENABLE)
                    *value_data = FEATURE_AVAILABLE;
                    pvv_dprintf("feature_combos: %d\n", FEATURE_AVAILABLE);
                #else
                    *value_data = FEATURE_UNAVAILABLE;
                    pvv_dprintf("feature_combos:%d\n", FEATURE_UNAVAILABLE);
                #endif // COMBO_ENABLE
                break;

            case id_ploopystuff_feature_gestures:
                #if defined(PLOOPY_MSGESTURE_ENABLE)
                    *value_data = FEATURE_AVAILABLE;
                    pvv_dprintf("feature_gestures:%d\n", FEATURE_AVAILABLE);
                #else
                    *value_data = FEATURE_UNAVAILABLE;
                    pvv_dprintf("feature_gestures:%d\n", FEATURE_UNAVAILABLE);
                #endif // PLOOPY_MSGESTURE_ENABLE
                break;

            case id_ploopystuff_feature_dragscroll:
                #if defined(BETTER_DRAGSCROLL)
                    *value_data = FEATURE_AVAILABLE;
                    pvv_dprintf("feature_dragscroll:%d\n", FEATURE_AVAILABLE);
                #else
                    *value_data = FEATURE_UNAVAILABLE;
                    pvv_dprintf("feature_dragscroll:%d\n", FEATURE_UNAVAILABLE);
                #endif // BETTER_DRAGSCROLL
                break;

            case id_ploopystuff_feature_sniper:
                #if defined(BETTER_DRAGSCROLL)
                    *value_data = FEATURE_AVAILABLE;
                    pvv_dprintf("feature_sniper:%d\n", FEATURE_AVAILABLE);
                #else
                    *value_data = FEATURE_UNAVAILABLE;
                    pvv_dprintf("feature_sniper:%d\n", FEATURE_UNAVAILABLE);
                #endif // BETTER_DRAGSCROLL
                break;

            case id_ploopystuff_feature_dragscroll_straighten:
                #if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
                    *value_data = FEATURE_AVAILABLE;
                    pvv_dprintf("feature_dragscroll_straighten:%d\n", FEATURE_AVAILABLE);
                #else
                    *value_data = FEATURE_UNAVAILABLE;
                    pvv_dprintf("feature_dragscroll_straighten:%d\n", FEATURE_UNAVAILABLE);
                #endif // COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE
                break;

            case id_ploopystuff_feature_mouse_jiggler:
                #if defined(COMMUNITY_MODULE_MOUSE_JIGGLER_ENABLE)
                    *value_data = FEATURE_AVAILABLE;
                    pvv_dprintf("feature_mouse_jiggler:%d\n", FEATURE_AVAILABLE);
                #else
                    *value_data = FEATURE_UNAVAILABLE;
                    pvv_dprintf("feature_mouse_jiggler:%d\n", FEATURE_UNAVAILABLE);
                #endif // COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE
                break;

            case id_ploopystuff_feature_sensor_rotation:
                #if defined(POINTING_DEVICE_DRIVER_PMW3360)
                    #if defined(COMMUNITY_MODULE_PMW_ROTATION_ENABLE)
                        *value_data = FEATURE_AVAILABLE;
                        pvv_dprintf("feature_sensor_rotation:%d\n", FEATURE_AVAILABLE);
                    #else
                        *value_data = FEATURE_UNAVAILABLE;
                        pvv_dprintf("feature_sensor_rotation:%d\n", FEATURE_UNAVAILABLE);
                    #endif
                #else
                    *value_data = FEATURE_UNSUPPORTED;
                    pvv_dprintf("feature_sensor_rotation:%d\n", FEATURE_UNSUPPORTED);
                #endif // COMMUNITY_MODULE_PMW_ROTATION_ENABLE
                break;

            case id_ploopystuff_feature_pointing_device_accel:
                #if(defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)||defined(COMMUNITY_MODULE_BASIC_POINTING_ACCELERATION_ENABLE))
                    *value_data = FEATURE_AVAILABLE;
                    pvv_dprintf("feature_pointing_device_accel:%d\n", FEATURE_AVAILABLE);
                #else
                    *value_data = FEATURE_UNAVAILABLE;
                    pvv_dprintf("feature_pointing_device_accel:%d\n", FEATURE_UNAVAILABLE);
                #endif // COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE
                break;

            case id_ploopystuff_sensor_type:
                #if defined(POINTING_DEVICE_DRIVER_PMW3360)
                    *value_data = SENSOR_PMW3360;
                    pvv_dprintf("sensor_type:SENSOR_PMW3360\n");
                #elif defined(POINTING_DEVICE_DRIVER_ADNS5050)
                    *value_data = SENSOR_ADNS5050;
                    pvv_dprintf("sensor_type:SENSOR_ADNS5050\n");
                #elif defined(POINTING_DEVICE_DRIVER_PAW3222)
                    *value_data = SENSOR_PAW3222;
                    pvv_dprintf("sensor_type:SENSOR_PAW3222\n");
                #else
                    *value_data = SENSOR_UNKNOWN;
                    pvv_dprintf("sensor_type:SENSOR_UNKNOWN\n");
                #endif
                break;

            case id_ploopystuff_mcu_type:
                #if defined(QMK_MCU_RP2040)
                    *value_data = MCU_RP2040;
                    pvv_dprintf("mcu_type:MCU_RP2040\n");
                #elif defined(QMK_MCU_ATMEGA32U4)
                    *value_data = MCU_ATMEGA32U4;
                    pvv_dprintf("mcu_type:MCU_ATMEGA32U4\n");
                #elif defined(QMK_MCU_STM32L432)
                    *value_data = MCU_STM32L432;
                    pvv_dprintf("mcu_type:MCU_STM32L432\n");
                #else
                    *value_data = MCU_UNKNOWN;
                    pvv_dprintf("mcu_type:MCU_UNKNOWN");
                #endif
                break;

            #if(defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)||defined(COMMUNITY_MODULE_BASIC_POINTING_ACCELERATION_ENABLE))
                case id_pointing_accel_enabled:
                    value_data[0] = ploopyvia_config.pointing_accel_enabled;
                    pv_dprintf("PAe:%d\n", ploopyvia_config.pointing_accel_enabled);
                    pvv_dprintf("pointing_accel_enabled: %d\n", ploopyvia_config.pointing_accel_enabled);
                    break;
                case id_pointing_accel_takeoff:
                    uint16_t takeoff = ploopyvia_config.pointing_accel_takeoff;
                    value_data[0] = takeoff >> 8;
                    value_data[1] = takeoff & 0xFF;
                    pv_dprintf("PAt:%d\n", takeoff);
                    pvv_dprintf("pointing_accel_takeoff: %d\n", takeoff);
                    break;
                case id_pointing_accel_growth_rate:
                    uint16_t growth_rate = ploopyvia_config.pointing_accel_growth_rate;
                    value_data[0] = growth_rate >> 8;
                    value_data[1] = growth_rate & 0xFF;
                    pv_dprintf("PAg:%d\n", growth_rate);
                    pvv_dprintf("pointing_accel_growth_rate: %d\n", growth_rate);
                    break;
                case id_pointing_accel_offset:
                    uint16_t offset = ploopyvia_config.pointing_accel_offset;
                    value_data[0] = offset >> 8;
                    value_data[1] = offset & 0xFF;
                    pv_dprintf("PAo:%d\n", offset);
                    pvv_dprintf("pointing_accel_offset: %d\n", offset);
                    break;
                case id_pointing_accel_limit:
                    uint8_t limit = ploopyvia_config.pointing_accel_limit;
                    value_data[0] = limit;
                    pv_dprintf("PAl:%d\n", limit);
                    pvv_dprintf("pointing_accel_limit: %d\n", limit);
                    break;
            #endif // defined(COMMUNITY_MODULE_POINTING_DEVICE_ACCEL_ENABLE)

            case id_ploopystuff_task_switch_delay:
                value_data[0] = ploopyvia_config.task_switch_delay >> 8;
                value_data[1] = ploopyvia_config.task_switch_delay & 0xFF;
                break;
            default: aplus_via_get(*value_id, value_data); break; // A+
        }
    }

#endif // if defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
