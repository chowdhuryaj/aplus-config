#if defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
    #include QMK_KEYBOARD_H
    #define VIA_DPI_STORE_RATIO 100
    #include "ploopy_via.h"
    _Static_assert(sizeof(via_ploopystuff_config) <= EECONFIG_USER_DATA_SIZE, "config storage insufficient!");

    #define COMBINE_UINT8(a, b) ((a << 8) | b)
    void ploopyvia_config_load(void) {
        eeconfig_read_user_datablock(&ploopyvia_config, 0, sizeof(ploopyvia_config)); // A+: block shares the datablock
    }

    void ploopyvia_config_save(void) {
        eeconfig_update_user_datablock(&ploopyvia_config, 0, sizeof(ploopyvia_config));
    }

    void update_dpi(void) {
        for (int i = 0; i < 5; i++) {
            dpi_array[i] = ploopyvia_config.dpi_presets[i];
        }
        pointing_device_set_cpi(dpi_array[keyboard_config.dpi_config]);
        pvv_dprintf("Set CPI:%d\n", dpi_array[keyboard_config.dpi_config]);
        eeconfig_update_kb(keyboard_config.raw);
    }

    #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
        void pmw_rotation_update_via(void) {
            int8_t pmw_rotation_temp = ploopyvia_config.pointer_rotation_is_ccw
                ? ploopyvia_config.pointer_rotation_value
                : -ploopyvia_config.pointer_rotation_value;
            pmw_rotation_set_config(true, pmw_rotation_temp);
            pmw_rotation_config_to_sensor();
        }
    #endif

    void keyboard_post_init_user_viamenus(void) {
        ploopyvia_config_load();
        update_dpi();
        #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
            pmw_rotation_update_via();
        #endif
        #if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
            drgstraight_set_sensitivity(ploopyvia_config.dragscroll_straighten_sensitivity);
        #endif
        pvv_dprintf("keyboard_post_init_user\n");
    }

    void eeconfig_init_user(void) {
        ploopyvia_config = ploopyvia_config_default;
        eeconfig_init_aplus(); // A+: own defaults, may adjust plodah defaults
        ploopyvia_config_save();
        pvv_dprintf("eeconfig_init_user\n");
    }

    void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
        uint8_t *command_id        = &(data[0]);
        uint8_t *channel_id        = &(data[1]);
        uint8_t *value_id_and_data = &(data[2]);

        if (*channel_id == id_custom_channel) {
            switch (*command_id) {
                case id_custom_set_value:
                    ploopyvia_config_set_value(value_id_and_data);
                    break;
                case id_custom_get_value:
                    ploopyvia_config_get_value(value_id_and_data);
                    break;
                case id_custom_save:
                    ploopyvia_config_save();
                    break;
                default:
                    *command_id = id_unhandled;
                    break;
            }
            return;
        }

        *command_id = id_unhandled;
    }

    void ploopyvia_config_set_value(uint8_t *data) {
        uint8_t *value_id   = &(data[0]);
        uint8_t *value_data = &(data[1]);

        switch (*value_id) {
            case id_ploopystuff_dpi_activepreset:
                if (*value_data >= 5) break; // A+: host input indexes dpi_array[5]
                keyboard_config.dpi_config = *value_data;
                update_dpi();
                break;

            case id_ploopystuff_pointer_invert_h:
                ploopyvia_config.pointer_invert_h = *value_data;
                break;

            case id_ploopystuff_pointer_invert_v:
                ploopyvia_config.pointer_invert_v = *value_data;
                break;

            #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
                case id_ploopystuff_pointer_rotation_value:
                    ploopyvia_config.pointer_rotation_value = *value_data;
                    pmw_rotation_update_via();
                    break;

                case id_ploopystuff_pointer_rotation_is_ccw:
                    ploopyvia_config.pointer_rotation_is_ccw = *value_data;
                    pmw_rotation_update_via();
                    break;
            #endif

            case id_ploopystuff_dragscroll_invert_h:
                ploopyvia_config.dragscroll_invert_h = *value_data;
                break;

            case id_ploopystuff_dragscroll_invert_v:
                ploopyvia_config.dragscroll_invert_v = *value_data;
                break;

            case id_ploopystuff_dragscroll_divisor_h:
                ploopyvia_config.dragscroll_divisor_h = *value_data;
                break;

            case id_ploopystuff_dragscroll_divisor_v:
                ploopyvia_config.dragscroll_divisor_v = *value_data;
                break;

            case id_ploopystuff_dragscroll_enable_end_on_keypress:
                ploopyvia_config.dragscroll_enable_end_on_keypress = *value_data;
                break;

            case id_ploopystuff_dpi_presets:
                if (value_data[0] >= 5) break; // A+: bounds check host index
                ploopyvia_config.dpi_presets[value_data[0]] = value_data[1] * VIA_DPI_STORE_RATIO;
                update_dpi();
                break;

            case id_ploopystuff_sniper_a_dpi:
                ploopyvia_config.sniper_a_dpi = (uint8_t)*value_data * VIA_DPI_STORE_RATIO;
                break;

            #if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
                case id_ploopystuff_dragscroll_straighten_sensitivity:
                    ploopyvia_config.dragscroll_straighten_sensitivity = *value_data;
                    drgstraight_set_sensitivity(ploopyvia_config.dragscroll_straighten_sensitivity);
                    break;
            #endif

            case id_ploopystuff_task_switch_delay:
                ploopyvia_config.task_switch_delay = MIN(COMBINE_UINT8(value_data[0], value_data[1]), 10000);
                break;

            default:
                aplus_via_set(*value_id, value_data);
                break;
        }
    }

    void ploopyvia_config_get_value(uint8_t *data) {
        uint8_t *value_id   = &(data[0]);
        uint8_t *value_data = &(data[1]);

        switch (*value_id) {
            case id_ploopystuff_dpi_activepreset:
                *value_data = keyboard_config.dpi_config;
                break;

            case id_ploopystuff_pointer_invert_h:
                *value_data = ploopyvia_config.pointer_invert_h;
                break;

            case id_ploopystuff_pointer_invert_v:
                *value_data = ploopyvia_config.pointer_invert_v;
                break;

            #ifdef COMMUNITY_MODULE_PMW_ROTATION_ENABLE
                case id_ploopystuff_pointer_rotation_value:
                    *value_data = ploopyvia_config.pointer_rotation_value;
                    break;

                case id_ploopystuff_pointer_rotation_is_ccw:
                    *value_data = ploopyvia_config.pointer_rotation_is_ccw;
                    break;
            #endif

            case id_ploopystuff_dragscroll_invert_h:
                *value_data = ploopyvia_config.dragscroll_invert_h;
                break;

            case id_ploopystuff_dragscroll_invert_v:
                *value_data = ploopyvia_config.dragscroll_invert_v;
                break;

            case id_ploopystuff_dragscroll_divisor_h:
                *value_data = ploopyvia_config.dragscroll_divisor_h;
                break;

            case id_ploopystuff_dragscroll_divisor_v:
                *value_data = ploopyvia_config.dragscroll_divisor_v;
                break;

            case id_ploopystuff_dragscroll_enable_end_on_keypress:
                *value_data = ploopyvia_config.dragscroll_enable_end_on_keypress;
                break;

            case id_ploopystuff_dpi_presets:
                if (value_data[0] >= 5) break; // A+: bounds check host index
                value_data[1] = ploopyvia_config.dpi_presets[value_data[0]] / VIA_DPI_STORE_RATIO;
                break;

            case id_ploopystuff_sniper_a_dpi:
                *value_data = ploopyvia_config.sniper_a_dpi / VIA_DPI_STORE_RATIO;
                break;

            #if defined(COMMUNITY_MODULE_DRAGSCROLL_STRAIGHTEN_ENABLE)
                case id_ploopystuff_dragscroll_straighten_sensitivity:
                    *value_data = ploopyvia_config.dragscroll_straighten_sensitivity;
                    break;
            #endif

            case id_ploopystuff_config_size:
                value_data[0] = sizeof(ploopyvia_config) >> 8;
                value_data[1] = sizeof(ploopyvia_config) & 0xFF;
                break;

            case id_ploopystuff_task_switch_delay:
                value_data[0] = ploopyvia_config.task_switch_delay >> 8;
                value_data[1] = ploopyvia_config.task_switch_delay & 0xFF;
                break;

            default:
                aplus_via_get(*value_id, value_data);
                break;
        }
    }
#endif // if defined(VIA_ENABLE) && defined(PLOOPY_VIAMENUS)
