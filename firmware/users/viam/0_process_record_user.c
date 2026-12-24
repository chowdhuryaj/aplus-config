#include QMK_KEYBOARD_H
bool ap_hc_pre_process(uint16_t keycode, keyrecord_t *record);
bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
    return ap_hc_pre_process(keycode, record);
}
bool process_record_aplus(uint16_t keycode, keyrecord_t *record);
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    // The shared Ploopy driver toggles its own scroll mode before this hook.
    // Ignore retired raw codes even if an older keymap sends one.
    if (keycode == QK_KB_1) is_drag_scroll = false;
    if ((keycode >= QK_KB_1 && keycode <= QK_KB_6) || (keycode >= QK_KB_9 && keycode <= QK_KB_27)) return false;
    if (record->event.pressed && !IS_QK_TAP_DANCE(keycode)) better_dragscroll_end_on_keypress();
    if (!process_record_aplus(keycode, record)) return false;
    process_record_dpi(keycode, record);
    return true;
}
