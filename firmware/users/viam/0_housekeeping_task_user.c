#include QMK_KEYBOARD_H

#if defined(PLOOPY_MSGESTURE_ENABLE) && !defined(MSGESTURE_MODE_DE)
    #include "mouse_gesture.h"
#endif

void ap_combo_task(void);
void housekeeping_task_user(void) {
    ap_combo_task();
    #if defined(PLOOPY_MSGESTURE_ENABLE) && !defined(MSGESTURE_MODE_DE)
        housekeeping_task_msgesture();
    #endif
}
