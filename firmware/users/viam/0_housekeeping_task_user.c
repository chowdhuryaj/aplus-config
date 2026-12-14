#include QMK_KEYBOARD_H

void ap_combo_task(void);
void ap_housekeeping(void);
void housekeeping_task_user(void) {
    ap_combo_task();
    ap_housekeeping(); // keymap.c: action LEDs, USB remote wakeup, sensor health check
}
