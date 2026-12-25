#!/bin/sh
# Left-hand mode must be the exact mirror image of right-hand mode: same random session, buttons and knobs on the other
# side, same reports and keys. Then hand switches in the middle, and every mirrored place in the source broken once.
# Usage: firmware/test_hands.sh [sessions per kind, default 3000]
#        SRC=<keymaps/viam folder> USERS=<users/viam folder> REPORT=1 firmware/test_hands.sh   only count the differences
set -eu
cd "$(dirname "$0")"
new=${SRC:-keyboards/ploopyco/aplus_viam/keymaps/viam}
users=${USERS:-users/viam}
runs=${1:-3000}
LIMIT=${LIMIT:-60}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; } # seconds, command: an endless loop is a failure, not a wait
build() { # source folder, program
    src=$1 tmp=$(mktemp -d "$work/build.XXXX")
    . ./test_model.sh
    cp test_hands.c "$tmp/test.c"
    check="$check -O1"
    model_build "$tmp/test.c" "$2"
}
compare() { # file prefix, sessions, command, command: prints how many sessions differ, or "stopped"
    limit "$LIMIT" $3 > "$1.right" 2> "$1.err" &
    limit "$LIMIT" $4 > "$1.left" 2>> "$1.err2" || true
    wait $! || true
    if [ "$(wc -l < "$1.right")" -eq "$2" ] && [ "$(wc -l < "$1.left")" -eq "$2" ]; then diff "$1.right" "$1.left" | grep -c '^<' || true
    else echo stopped; fi
}
differ() { # program, runs, kind, option: how many sessions differ between the hands
    compare "$work/m$3$4${5:-}" "$2" "$1 mirror 0 $4 $3 $2" "$1 mirror 1 $4 $3 $2"
}
differ_switch() { # program, runs, kind: the same for a switch in the middle
    compare "$work/s$3${4:-}" "$2" "$1 switch 0 $3 $2" "$1 switch 1 $3 $2"
}
build "$new" "$work/hands"
i=0
while read -r kind; do # three kinds at a time, one program per hand each
    { printf '%-34s %12s %12s %12s\n' "$kind" "$(differ "$work/hands" "$runs" $i 1)" "$(differ "$work/hands" "$runs" $i 0)" "$(differ_switch "$work/hands" "$runs" $i)" > "$work/row$i"; } &
    i=$((i + 1))
    [ $((i % 3)) != 0 ] || wait
done <<'LIST'
keys and tap dances
knob keys
knob keys, one knob reversed
Hold-Chords
Hold-Chords on knob turns
combos
click lock
cruise scroll
drag scroll
everything, ball gestures too
LIST
wait
printf '%-34s %12s %12s %12s\n' "Sessions that differ, of $runs" "option on" "option off" "switched"
cat "$work"/row?
bad=0
[ "$(awk '{print $(NF-2) $(NF-1) $NF}' "$work"/row? | sort -u)" = 000 ] || bad=1
[ -z "${REPORT:-}" ] || exit 0
[ $bad = 0 ] || { echo "The hands are not mirror images"; exit 1; }

# Every mirrored place broken once: the sessions of that kind must differ.
broken() ( # number, kind, "" or switched, file, text, replacement
    mut=$work/mut$1
    mkdir "$mut" && cp -R "$new/." "$mut/"
    python3 - "$mut/$4" "$5" "$6" <<'PY'
import sys
path, what, new = sys.argv[1:]
text = open(path).read()
assert text.count(what) == 1, (text.count(what), what)
open(path, 'w').write(text.replace(what, new))
PY
    build "$mut" "$mut/hands"
    if [ -n "$3" ]; then n=$(differ_switch "$mut/hands" 400 "$2" "x$1"); else n=$(differ "$mut/hands" 400 "$2" 1 "x$1"); fi
    case $n in 0 | '' | stopped) echo "NOT CAUGHT ($n): $5" ;; *) echo "  $n of 400 sessions differ without: $5" ;; esac
)
{
    broken 1 2 '' keymap.c 'knob_side(w) ? ap.invert_r' 'w ? ap.invert_r' &
    broken 2 4 '' keymap.c 'uint8_t kbase  = knob_side(w) * 2' 'uint8_t kbase  = w * 2' &
    broken 3 4 '' keymap.c 'hc_kcol = knob_side(w) * 2' 'hc_kcol = w * 2' &
    wait
    broken 4 1 '' keymap.c 'wheel_task(knob_side(i)' 'wheel_task(i' &
    broken 5 1 '' keymap.c '    if (is_swap_hands_on()) {' '    if (0) {' &
    broken 6 0 '' keymap.c '{{5, 0}, {4, 0}, {3, 0}, {2, 0}, {1, 0}, {0, 0},' '{{5, 0}, {1, 0}, {3, 0}, {2, 0}, {4, 0}, {0, 0},' &
    wait
    broken 7 1 '' keymap.c '{{2, 1}, {3, 1}, {0, 1}, {1, 1}' '{{3, 1}, {2, 1}, {1, 1}, {0, 1}' &
    broken 8 1 switched aplus_dynamic.c '        ap_hand_changed();' '        ap_cruise_stop();' &
    broken 9 3 '' aplus_dynamic.c 'uint8_t col = record->event.key.col;' 'uint8_t col = is_swap_hands_on() ? hand_swap_config[0][record->event.key.col].col : record->event.key.col;' &
    wait
    broken 10 9 '' aplus_dynamic.c 'return keymap_key_to_keycode(0, (keypos_t){.row = 0, .col = c}) == AP_CLICK_LOCK' 'return keymap_key_to_keycode(0, (keypos_t){.row = 0, .col = is_swap_hands_on() ? hand_swap_config[0][c].col : c}) == AP_CLICK_LOCK' &
    broken 11 7 '' keymap.c 'else cruise_turn(w, raw, inv);' 'else cruise_turn(w, raw, w ? ap.invert_r : ap.invert_l);' &
    wait
} 2>&1 | tee "$work/broken"
if grep -q "NOT CAUGHT\|rror" "$work/broken" || [ "$(grep -c "sessions differ without" "$work/broken")" -ne 11 ]; then exit 1; fi
echo "Left-hand mode is the exact mirror image, hand switches included. Each mirrored place was broken once and caught"
