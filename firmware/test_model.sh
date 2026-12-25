# Sourced by the host tests: cuts the real Hold-Chord, tap dance, drag scroll, knob, pointer and storage code out of the
# sources so that test_model.h can compile it. Usage: src=<keymaps/viam folder>; users=<users/viam folder>; tmp=<work folder>
sed -n '/^static int16_t hc_sat16/,/^}/p; /^static uint16_t td_active/,/^static tap_dance_action_t td_actions/p; /^uint16_t combo_count/,/^\/\* ---- Storage/p' "$src/aplus_dynamic.c" |
    sed '/^static tap_dance_action_t td_actions/d' > "$tmp/hosts.inc"
{
    sed -n '/^enum {$/,/^};/p' "$src/aplus_dynamic.c" | sed '/^};/q'
    sed -n '/^\/\* Chord counter storage/,/^static void dyn_save/p; /^static void dyn_sanitize/,/^}/p; /^static int8_t hc_field/,/^}/p; /^bool dyn_via_set/,/^}/p; /^bool dyn_via_get/,/^}/p' "$src/aplus_dynamic.c" |
        sed '/^static void dyn_save/d'
} > "$tmp/store.inc"
k=$src/keymap.c
sed -n '/^const keypos_t PROGMEM hand_swap_config/,/^};/p' "$k" > "$tmp/hands.inc"
{
    sed -n '/^enum { AP_OS_AUTO/p; /^#define APLUS_MAGIC/,/^} aplus_config_t;/p; /^#define CRUISE_LIMIT_DEFAULT/p; /^#define LEDF_/p; /^#define APLUS_FW_VERSION/p' "$k"
} > "$tmp/config.inc"
{
    sed -n '/^static os_variant_t host_os/,/^static int16_t notch/p' "$k"
    sed -n '/^#define WHEEL_POLL_MS/,/^static uint32_t last_read/p; /^static bool is_wheel_kc/p; /^static void add_scroll(.*{$/,/^}/p' "$k"
    sed -n '/^\/\* ---------- Cruise scroll/,/^static void wheel_task/p' "$k" | sed '$d'
    sed -n '/^static void tap_virtual/,/^}/p; /^static uint8_t knob_side/p; /^static uint16_t virtual_keycode/,/^}/p; /^static void wheel_task/,/^}/p; /^static int32_t acc_v, acc_h;/p; /^void ap_clear_drag_lines/,/^}/p; /^static void drag_to_lines/,/^}/p; /^report_mouse_t pointing_device_task_aplus/,/^}/p' "$k"
    sed -n '/^static void click_lock_usb_task/,/^}/p; /^bool shutdown_user/,/^}/p' "$k"
    echo 'enum {'; sed -n '/^    id_ap_left_handed = 120/,/^};/p' "$k"
    sed -n '/^static uint16_t u16/p; /^static void put16/p; /^void ap_orient_report/,/^}/p; /^void ap_motion_changed/,/^}/p' "$k"
    sed -n '/^bool ap_hc_busy/,/^}/p' "$src/aplus_dynamic.c"
    sed -n '/^\/\* ---------- Free-ball gestures/,/^\/\/ Drag scroll output in whole/p' "$k"
    sed -n '/^void ap_motion_task/,/^}/p; /^void aplus_via_set/,/^}/p; /^void aplus_via_get/,/^}/p' "$k"
} > "$tmp/keymap.inc"
cp "$users"/better_dragscroll.[ch] "$users/aplus_motion.h" "$src/aplus_motion.c" "$tmp/"
[ ! -f "$src/aplus_gesture.c" ] || cp "$src"/aplus_gesture.[ch] "$tmp/"
sed -n '/static bool dragscrolltd_was_on/,/#endif/p' "$users/tapdance.c" | sed '$d' > "$tmp/td0.inc"
: > "$tmp/shim.h"
echo 'static struct {int pointer_invert_h,pointer_invert_v,dragscroll_enable_end_on_keypress,dragscroll_divisor_h,dragscroll_divisor_v,dragscroll_invert_h,dragscroll_invert_v,task_switch_delay;} ploopyvia_config={0,0,1,32,32,0,0,900};' > "$tmp/ploopy_via.h"
# aplus_motion.c and aplus_gesture.c stay files of their own, as in the firmware.
cat > "$tmp/motion_shim.h" <<'H'
#include <stdbool.h>
#include <stdint.h>
typedef struct {int16_t x,y,h,v; uint8_t buttons;} report_mouse_t;
extern uint32_t ms;
#define timer_read32() ms
#define timer_elapsed32(t) (ms-(t))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define EECONFIG_USER_DATA_SIZE 1056
#define eeconfig_read_user_datablock(d,at,n) ((void)0)
#define eeconfig_update_user_datablock(d,at,n) ((void)0)
H
check="${CC:-cc} -std=c11 -g -Wall -Wno-unused-function -fsanitize=undefined,address -fno-sanitize-recover=undefined -I. -I$tmp -I$src"
model_build() { # test.c -> program
    $check -DQMK_KEYBOARD_H='"motion_shim.h"' -c "$tmp/aplus_motion.c" -o "$tmp/motion.o"
    [ ! -f "$tmp/aplus_gesture.c" ] || $check -c "$tmp/aplus_gesture.c" -o "$tmp/gesture.o"
    $check "$1" "$tmp"/*.o -lm -o "$2"
}
