#if defined(BETTER_DRAGSCROLL) // any condition requiring a pointing_device_task_user
    #include "better_dragscroll.h"

  report_mouse_t pointing_device_task_aplus(report_mouse_t mouse_report);
  void ap_orient_report(report_mouse_t *r);
  void ap_motion_task(report_mouse_t *r);
  report_mouse_t pointing_device_task_user(report_mouse_t mouse_report) {
        // First, so the cursor, flicks and better_dragscroll all see the rotated ball.
        ap_orient_report(&mouse_report);
        ap_motion_task(&mouse_report); // flick capture eats the ball while a flick is held or armed
        mouse_report = pointing_device_task_better_dragscroll(mouse_report);
        // A+ last: drag scroll assigns h/v, the knobs and wheel keys add to them.
        return pointing_device_task_aplus(mouse_report);
  }
#endif // BETTER_DRAGSCROLL (all)
