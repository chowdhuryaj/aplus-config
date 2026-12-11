#if defined(BETTER_DRAGSCROLL) // any condition requiring a pointing_device_task_user
    #include "better_dragscroll.h"

    #if defined(PLOOPY_MSGESTURE_ENABLE)
        #include "mouse_gesture.h"
    #endif // defined(PLOOPY_MSGESTURE_ENABLE)

  report_mouse_t pointing_device_task_aplus(report_mouse_t mouse_report);
  void ap_orient_report(report_mouse_t *r);
  report_mouse_t pointing_device_task_user(report_mouse_t mouse_report) {
        // First, so the cursor, better_dragscroll and mouse_gesture wiggles all see the rotated ball.
        // drashna's flicks run earlier (module stage) and rotate in pointing_device_gestures_trigger.
        ap_orient_report(&mouse_report);
        #if defined(BETTER_DRAGSCROLL)
            #if defined(PLOOPY_MSGESTURE_ENABLE)
                pointing_device_task_mouse_gesture(mouse_report);
            #endif // defined(PLOOPY_MSGESTURE_ENABLE)
            mouse_report = pointing_device_task_better_dragscroll(mouse_report);
        #endif
        // A+ last: drag scroll assigns h/v, the knobs and wheel keys add to them.
        return pointing_device_task_aplus(mouse_report);
  }
#endif // BETTER_DRAGSCROLL (all)
