#!/bin/sh
# v24 free-ball gestures. Runs the real detector against simulated hands, then the real firmware code around it:
# guards (each one removed once), actions, practice mode, circle to scroll, the pointer against v23, and storage
# against v22. Needs git history for the old sources.
# Usage: firmware/test_gestures.sh [aplus-qmk checkout]
set -eu
cd "$(dirname "$0")"
qmk=$(cd "${1:-../../aplus-qmk}" && pwd)
new=keyboards/ploopyco/aplus_viam/keymaps/viam
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
V22=2ba12d3 V23=f8b1f22
for v in $V22 $V23; do mkdir "$work/$v" && git archive "$v" keyboards users | tar -x -C "$work/$v"; done

detector() { # source, program, extra flags
    ${CC:-cc} -O2 -std=c11 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=undefined ${3:-} -I"$new" test_gestures.c "$1" -lm -o "$2"
}
firmware() { # source folder, users folder, test file, program
    src=$1 users=$2 tmp=$(mktemp -d "$work/build.XXXX")
    . ./test_model.sh
    cp "$3" "$tmp/test.c"
    model_build "$tmp/test.c" "$4"
}
must_fail() { # name, program, argument: the test has to stop on an assertion
    if ("$2" "$3"; exit $?) > "$work/out" 2>&1; then echo "guard '$1' removed, and no test noticed"; exit 1; fi
    grep -q "Assertion" "$work/out" || { echo "guard '$1' removed: unexpected failure"; cat "$work/out"; exit 1; }
    echo "  without $1: $(sed -n 's/^Assertion failed: \(.*\), function \(.*\), file.*line \(.*\)\./\2:\3 \1/p' "$work/out" | cut -c1-90)"
}

echo "== Detector"
detector "$new/aplus_gesture.c" "$work/detector"
"$work/detector"
while read -r name flag; do
    detector "$new/aplus_gesture.c" "$work/mutant" "$flag"
    must_fail "$name" "$work/mutant" "$name"
done <<'LIST'
cooldown -DBG_COOLDOWN_MS=0
limit -DBG_LIMIT_MS=60000
speed -DBG_SPEED=0
size -DBG_CIRCLE_MIL=0
stroke-size -DBG_STROKE_MIL=0
stroke-time -DBG_STROKE_MS=60000
stroke-long -DBG_LONG_MIL=60000
LIST
sed 's/if (g.state == READY) {/if (g.state == READY || g.state == MOVING) {/' "$new/aplus_gesture.c" > "$work/no_pause.c"
detector "$work/no_pause.c" "$work/mutant" && must_fail pause "$work/mutant" pause

echo "== Firmware"
firmware "$new" users/viam test_gestures_fw.c "$work/fw"
"$work/fw"
replace() { # file, text, replacement: a changed copy of the sources in $work/mut
    mkdir -p "$work/mut" && cp -R "$new/." "$work/mut/"
    python3 - "$work/mut/$1" "$2" "$3" <<'PY'
import sys
path, what, new = sys.argv[1:]
text = open(path).read()
assert text.count(what) == 1, (text.count(what), what)
open(path, 'w').write(text.replace(what, new))
PY
}
mutant() { # name (= the test to run), file, text to replace, replacement, label
    replace "$2" "$3" "$4"
    firmware "$work/mut" users/viam test_gestures_fw.c "$work/mutant"
    must_fail "$1${5:+ ($5)}" "$work/mutant" "$1"
}
mutant button keymap.c 'return matrix_get_row(0) || pointing' 'return pointing'
mutant locked keymap.c '(0) || pointing_device_get_report().buttons //' '(0) //'
mutant busy keymap.c '|| ap_hc_busy() ' ''
mutant drag keymap.c '|| ds_state.enabled_bypress      ' ''
mutant sniper keymap.c '|| ds_state.sniper_a_enabled || cruise_on' '|| cruise_on'
mutant cruise keymap.c '|| ds_state.sniper_a_enabled || cruise_on' '|| ds_state.sniper_a_enabled'
mutant knob keymap.c '|| !wheels[0].resting || !wheels[1].resting' '|| !wheels[1].resting' left
mutant knob keymap.c '|| !wheels[0].resting || !wheels[1].resting' '|| !wheels[0].resting' right
mutant release keymap.c '#define GESTURE_RELEASE_MS 250' '#define GESTURE_RELEASE_MS 1'
line='hc_held || hc_pend || hc_sub_mask || hc_out || hc_tap_kc || hc_pend_up_mask || cb_new < AP_HOST_COUNT || cb_temp || cl_lock || mc_n) return true;'
for term in hc_held hc_pend hc_sub_mask hc_out hc_tap_kc hc_pend_up_mask 'cb_new < AP_HOST_COUNT' cb_temp cl_lock mc_n; do
    mutant busy aplus_dynamic.c "$line" "$(echo "$line" | sed "s/^$term ||/0 ||/; s/|| $term ||/||/; s/|| $term)/)/")" "$term"
done
rule() { # detector shape rule: text to replace, replacement, label
    replace aplus_gesture.c "$1" "$2"
    detector "$work/mut/aplus_gesture.c" "$work/mutant"
    must_fail "$3" "$work/mutant" shape
}
rule 'turn * 245 >=' 'turn * 245 >= 0 * ' 'roundness'
rule '* 5 > wide * 2) return false;' '* 5 > wide * 2000) return false;' 'loop two over loop one'
rule 'two * 3 < g.one * 2 ||' '0 ||' 'loops of one size'
rule '#define BG_DOUBLE 470' '#define BG_DOUBLE 435' 'two full loops'
rule 'if (across * 100 > along * 58) return false;' '' 'stroke angle'
rule 'if ((g.epath - g.tpath) * 5 >' 'if (0 && (g.epath - g.tpath) * 5 >' 'straight strokes'
rule '&& low * 5 >= high * 2' '' 'even strokes'
echo "Every guard and shape rule was removed once, and its test failed each time"

echo "== Every report and key against v23"
firmware "$work/$V23/keyboards/ploopyco/aplus_viam/keymaps/viam" "$work/$V23/users/viam" test_gestures_trace.c "$work/trace23"
firmware "$new" users/viam test_gestures_trace.c "$work/trace24"
"$work/trace23" 0 > "$work/old.txt"
"$work/trace24" 0 > "$work/off.txt"
"$work/trace24" 1 > "$work/on.txt"
"$work/trace24" 2 > "$work/practice.txt"
cmp "$work/old.txt" "$work/off.txt"
cmp "$work/old.txt" "$work/practice.txt"
fired=$(grep -c '^key [0-9]* 1[01][0-9] 1' "$work/on.txt")
[ "$fired" -gt 100 ] || { echo "only $fired gestures fired in the trace: it proves nothing"; exit 1; }
grep -v '^key' "$work/old.txt" > "$work/a.txt"
grep -v '^key' "$work/on.txt" > "$work/b.txt"
cmp "$work/a.txt" "$work/b.txt"
echo "$(wc -l < "$work/old.txt" | tr -d ' ') lines identical with everything off and in practice mode. Pointer and scrolling identical while $fired gestures fired"

echo "== Storage, v22 -> v24 -> v22"
store() { # keymaps/viam folder, users folder, program
    d=$(mktemp -d "$work/store.XXXX") k=$1/keymap.c
    grep -E '^#define (AP_(GESTURE|COMBO|COUNT)_ADDR|DYNAMIC_KEYMAP_EEPROM_MAX_ADDR|APLUS_(EE|DYN)_OFFSET|EECONFIG_USER_DATA_SIZE)' "$1/config.h" > "$d/addresses.h"
    cp test_store_shim.h "$d/store_shim.h"
    for h in compiler_support keycodes eeprom dynamic_keymap nvm_dynamic_keymap nvm_eeprom_eeconfig_internal nvm_eeprom_via_internal via; do : > "$d/$h.h"; done
    {
        echo '#include "aplus_dynamic.h"'
        echo '#include "aplus_motion.h"'
        [ ! -f "$1/aplus_gesture.h" ] || echo '#include "aplus_gesture.h"'
        echo 'ap_dyn_t dyn; void leds_refresh(void) {} static tap_dance_action_t td_actions[AP_TD_COUNT];'
        echo 'static void td_finished(tap_dance_state_t *s, void *u) {} static void td_reset(tap_dance_state_t *s, void *u) {}'
        sed -n '/^enum {$/,/^};/p' "$1/aplus_dynamic.c" | sed '/^};/q'
        sed -n '/^#define CB_MAGIC/p; /^#define CB_TERM_DEFAULT/p; /^static ap_combo_t combo;/p; /^static ap_count_t hc_count;/p; /^static bool *hc_count_dirty;/p' "$1/aplus_dynamic.c"
        sed -n '/^\/\* ---- Storage and Via ---- \*\//,$p' "$1/aplus_dynamic.c" | sed '/^\/\/ For the free-ball gestures/,$d'
        sed -n '/^#define APLUS_MAGIC/,/^} aplus_config_t;/p; /^#define CRUISE_LIMIT_DEFAULT/p; /^static aplus_config_t ap;/p; /^#define APLUS_CFG_REV/p' "$k"
        sed -n '/^static void ap_save/,/^}/p; /^static void ap_upgrade/,/^}/p; /^static uint16_t u16/p; /^static void put16/p' "$k"
        echo 'enum {'
        sed -n '/^    id_ap_left_handed = 120/,/^};/p' "$k"
        sed -n '/^\/\* ---------- Free-ball gestures/,/^\/\/ Whatever uses the ball/p' "$k"
    } > "$d/store.inc"
    cc="${CC:-cc} -std=c11 -g -w -fsanitize=undefined,address -fno-sanitize-recover=undefined -I$d -I$1 -I$2"
    cp "$qmk/quantum/nvm/eeprom/nvm_dynamic_keymap.c" "$d/"
    $cc -include store_shim.h -c "$d/nvm_dynamic_keymap.c" -o "$d/nvm.o"
    $cc -DQMK_KEYBOARD_H='"store_shim.h"' -c "$1/aplus_motion.c" -o "$d/motion.o"
    [ ! -f "$1/aplus_gesture.c" ] || $cc -c "$1/aplus_gesture.c" -o "$d/gesture.o"
    $cc test_gestures_store.c "$d"/*.o -o "$3"
}
store "$work/$V22/keyboards/ploopyco/aplus_viam/keymaps/viam" "$work/$V22/users/viam" "$work/s22"
store "$new" users/viam "$work/s24"
e=$work/ee.bin
size24=$("$work/s24" "$work/none.bin" size)
echo "Macro space: v22 $("$work/s22" "$work/none.bin" size) bytes, v24 $size24 bytes"
step() { # program, commands: runs, and everything still reads as before
    "$@" > "$work/now.txt" 2>&1 && cmp -s "$work/before.txt" "$work/now.txt" && return
    diff "$work/before.txt" "$work/now.txt" | cut -c1-200
    exit 1
}
round_trips() ( # v24 program. The brackets make a subshell: step can stop it
    for bytes in 16 111 1500 $((size24 - 1)) "$size24"; do for flash in "" new-date; do for on in "" gestures-on; do
        : > "$e"
        "$work/s22" "$e" fill "$bytes" boot dump > "$work/before.txt"
        ! grep -q ignored "$work/before.txt" || exit 1
        step "$1" "$e" $flash boot dump gestures-are 0 $on            # up: all kept, gestures off
        step "$1" "$e" boot dump gestures-are "${on:+1}"                   # a replug keeps them as they were
        step "$work/s22" "$e" $flash boot dump                        # back to v22
        step "$1" "$e" $flash boot dump                               # and up again
    done; done; done
    # Macros too long for v24 (AJ's are far shorter) do not play there, but they are left alone, so v22 has them back.
    : > "$e"
    "$work/s22" "$e" fill 2591 boot dump > "$work/before.txt"
    "$1" "$e" boot gestures-are 0 || exit 1
    step "$work/s22" "$e" boot dump
)
round_trips "$work/s24"
broken() { # what is broken, text to replace, replacement
    replace keymap.c "$2" "$3"
    store "$work/mut" users/viam "$work/s24x"
    if round_trips "$work/s24x" > "$work/out" 2>&1; then echo "$1, and no test noticed"; exit 1; fi
    echo "  caught: $1"
}
broken "last byte not 0 for v22" "gest.check = gesture_check();" "gest.check = gesture_check(); gest.zero = 1;"
broken "last byte of v24's macro space not repaired" "b && i < last; i++" "0 && i < last; i++"
broken "settings written at the first start" "    practice_reset();
    // QMK ignores" "    gesture_save();
    // QMK ignores"
broken "old macro bytes taken for settings" "gest.magic != GESTURE_MAGIC || gest.check != gesture_check() || gest.zero" "0"
echo "Settings, dances, 56 Hold-Chords, combos, counts, motion profiles, keymap and macros survive both ways"
echo "free-ball gesture checks passed"
