#include QMK_KEYBOARD_H
bool ap_combo_pre_process(keyrecord_t *record);
bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
    return ap_combo_pre_process(record);
}
bool process_record_aplus(uint16_t keycode, keyrecord_t *record);
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    // The shared Ploopy driver toggles its own scroll mode before this hook.
    // Ignore retired raw codes even if an older keymap sends one.
    if (keycode == QK_KB_1) is_drag_scroll = false;
    if ((keycode >= QK_KB_1 && keycode <= QK_KB_6) || (keycode >= QK_KB_16 && keycode <= QK_KB_26)) return false;
    if (record->event.pressed && !IS_QK_TAP_DANCE(keycode)) better_dragscroll_end_on_keypress();
    if (!process_record_aplus(keycode, record)) return false;
    process_record_dpi(keycode, record);

    switch (keycode) {


        #if defined(COMMUNITY_MODULE_PMW_ROTATION_ENABLE)
            case PMW_CCW:
            case PMW_CW:
            case PMW_RST:
                process_record_pmw_rotation ((keycode - (PMW_CCW - COMMUNITY_MODULE_PMW_ROTATE_CCW)), record);
                pmw_rotation_update_via_keypress();
                return false;
        #endif // defined(COMMUNITY_MODULE_PMW_ROTATION_ENABLE)

    }
    return true;
}
