USER_NAME := viam
SRC += aplus_dynamic.c aplus_motion.c aplus_gesture.c
SWAP_HANDS_ENABLE = yes # left-hand mode mirrors every layer
NO_USB_STARTUP_CHECK = yes # avoid RP2040/ChibiOS USB_SUSPENDED lockup on macOS idle
NO_SUSPEND_POWER_DOWN = yes # keep trackball + LEDs awake across macOS USB suspend/resume
