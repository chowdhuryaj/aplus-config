"""Build firmware/aplus-viam.json (VIA v3 definition) for A+ firmware v17+ (v24 adds the ball gestures).
Self-contained: no external plodah checkout required.
Usage:
  python3 firmware/make_json.py
  python3 firmware/make_json.py --update-existing  (same output, kept for compatibility)"""
import json
import pathlib

here = pathlib.Path(__file__).parent


def r(label, name, vid, lo, hi, *extra):
    return {'label': label, 'type': 'range', 'options': [lo, hi], 'content': [name, 0, vid, *extra]}


def t(label, name, vid, *extra):
    return {'label': label, 'type': 'toggle', 'content': [name, 0, vid, *extra]}


def k(label, name, vid, *extra):
    return {'label': label, 'type': 'keycode', 'content': [name, 0, vid, *extra]}


def dd(label, name, vid, options, *extra):
    return {'label': label, 'type': 'dropdown', 'options': options, 'content': [name, 0, vid, *extra]}


DIVISOR_OPTIONS = [
    ['Off', 0], ['0.25', 1], ['0.5', 2], ['0.75', 3], ['1', 4], ['1.5', 6],
    ['2', 8], ['2.5', 10], ['3', 12], ['3.5', 14], ['4', 16], ['4.5', 18],
    ['5', 20], ['6', 24], ['7', 28], ['8', 32], ['10', 40], ['12', 48],
    ['16', 64], ['20', 80], ['24', 96], ['32', 128], ['48', 192], ['64', 255],
]

ACTIVE_CUSTOM = {
    0: {'name': 'DPI Config', 'title': 'DPI Config', 'shortName': 'DPI'},
    7: {'name': 'Sniper Mo', 'title': 'Sniper Momentary', 'shortName': 'Snp Mo'},
    8: {'name': 'Sniper Tg', 'title': 'Sniper Toggle', 'shortName': 'Snp Tg'},
    28: {'name': 'AP_HAND', 'title': 'Swap right/left-hand mode (mirrors buttons and knobs)', 'shortName': 'Hand'},
    29: {'name': 'AP_LED', 'title': 'LED brightness step', 'shortName': 'LED'},
    30: {'name': 'OS_DESK_NEXT', 'title': 'Next desktop (OS aware)', 'shortName': 'Desk>'},
    31: {'name': 'OS_DESK_PREV', 'title': 'Previous desktop (OS aware)', 'shortName': '<Desk'},
}
custom = [
    ACTIVE_CUSTOM.get(i, {'name': f'Unused {i}', 'title': '(unused)', 'shortName': '-'})
    for i in range(32)
]

# KLE rows: row 0 physical buttons, row 1 knob ticks (1,0..1,3).
keymap = [
    [{'h': 2}, '0,1', {'x': 0.25, 'h': 1.25}, '0,2', {'x': 0.25, 'h': 1.25}, '0,3', {'x': 0.25, 'h': 2}, '0,4'],
    [{'y': 1.25, 'w': 1.75, 'h': 2}, '0,0', {'x': 1.25, 'w': 1.75, 'h': 2}, '0,5'],
    [{'x': 0.5, 'y': 1.25, 'w': 1.5, 'h': 1.5}, '0,6', {'x': 0.75, 'w': 1.5, 'h': 1.5}, '0,7'],
    [{'y': 0.5}, '1,0', '1,1', {'x': 0.5}, '1,2', '1,3'],
]

button_names = ['BL', 'TLL', 'TL', 'TR', 'TRR', 'BR', 'Knob L', 'Knob R']
colour_names = [
    'Base', 'Confirm blink', 'Right-hand mode', 'Left-hand mode',
    'Drag scroll', 'Sniper DPI', 'Hold-Chord flash', 'Sensor recovery alert',
]

# Order of the BG_* values in aplus_gesture.h.
ball_gestures = [
    'Double circle, clockwise', 'Double circle, counterclockwise', 'Up-down wiggle', 'Side-to-side wiggle',
    'Up and back, twice', 'Down and back, twice', 'Left and back, twice', 'Right and back, twice',
]
# One byte per field in aplus_motion.c. Settings use wire units so restore is lossless.
motion_fields = [
    ('fine', 'Precision (5% steps)', 5, 60),
    ('cruise', 'Cruise (5% steps)', 5, 60),
    ('flick', 'Flick (5% steps)', 5, 60),
    ('slow', 'Cruise threshold (25 counts/s steps)', 2, 100),
    ('fast', 'Flick threshold (100 counts/s steps)', 5, 200),
    ('stability', 'Stability (%)', 0, 100),
    ('radius', 'Jitter radius (counts)', 1, 8),
    ('window', 'Speed window (ms)', 4, 40),
    ('axis', 'Adaptive axis (%)', 0, 95),
    ('reverse', 'Ball reversal guard (counts)', 0, 12),
    ('ballBoost', 'Ball scroll boost (%)', 0, 150),
    ('knobBoost', 'Knob scroll boost (%)', 0, 150),
    ('ballSpeed', 'Ball scroll speed (%)', 25, 200),
    ('knobSpeed', 'Knob scroll speed (%)', 25, 200),
]

menus = [
    {'label': 'A+', 'content': [
        {'label': 'Computer', 'showIf': '{id_ap_version} >= 21', 'content': [
            dd('Host OS (set macOS behind a wireless adapter)', 'id_ap_host_os', 166, [
                ['Auto (detect)', 0], ['macOS', 1], ['Windows / Linux', 2],
            ]),
        ]},
        {'label': 'Hand and lights', 'content': [
            t('Left-hand mode (mirror buttons and knobs)', 'id_ap_left_handed', 120),
            r('LED brightness', 'id_ap_led_brightness', 121, 0, 4),
        ]},
        {'label': 'App switching', 'content': [
            r('Hold Command (Mac) or Alt (Windows) after Next/Prev app (ms)', 'id_taskswitch_delay', 88, 0, 10000),
        ]},
        {'label': 'Knobs', 'content': [
            dd('Smooth scrolling', 'id_ap_hires', 122, [
                ['Auto (Windows, Linux)', 0], ['Always', 1], ['Never (discrete notches)', 2],
            ]),
            r('Smooth speed, vertical (higher = slower)', 'id_ap_div_v', 123, 1, 32),
            r('Smooth speed, horizontal (higher = slower)', 'id_ap_div_h', 124, 1, 32),
            r('Notch size when discrete (5760 = 1 turn; 240 = 24/turn)', 'id_ap_lowres_tick', 125, 60, 2880),
            r('macOS scroll pace (ms between ticks, 0 = off)', 'id_ap_mac_pace', 139, 0, 120),
            r('Key repeat step for non-scroll keys (5760 = 1 turn)', 'id_ap_key_tick', 126, 60, 2880),
            t('Reverse left knob', 'id_ap_invert_l', 127),
            t('Reverse right knob', 'id_ap_invert_r', 128),
        ]},
        {'label': 'Cruise scroll', 'showIf': '{id_ap_version} >= 22', 'content': [
            r('Stops this many seconds after the last speed change (0 = no limit)', 'id_ap_cruise_limit', 167, 0, 240),
        ]},
        {'label': 'About', 'content': [
            r('A+ firmware version (info only)', 'id_ap_version', 130, 0, 255),
        ]},
    ]},
    {'label': 'Pointer & Drag', 'content': [
        {'label': 'Pointer', 'content': [
            dd('DPI preset', 'id_dpi_activepreset', 1, [['1', 0], ['2', 1], ['3', 2], ['4', 3], ['5', 4]]),
            t('Invert X', 'id_pointer_invert_h', 4),
            t('Invert Y', 'id_pointer_invert_v', 5),
        ]},
        {'label': 'DPI presets', 'content': [
            r(f'Preset {i + 1} (x100)', f'id_dpi_presets[{i}]', 31, 1, 120, i)
            for i in range(5)
        ]},
        {'label': 'Sniper DPI', 'content': [
            r('Sniper DPI (x100)', 'id_sniper_a_dpi', 41, 1, 10),
        ]},
        {'label': 'Rotation', 'content': [
            dd('Orientation', 'id_ap_orientation', 132, [
                ['0° (Normal)', 0], ['45° CW', 1], ['90° CW', 2], ['135° CW', 3],
                ['180° (Flipped)', 4], ['225° CW', 5], ['270° CW (90° CCW)', 6], ['315° CW (45° CCW)', 7],
            ]),
            r('Fine tilt (0–30°)', 'id_pointer_rotation_val', 6, 0, 30),
            t('Counter-clockwise', 'id_pointer_rotation_is_ccw', 7),
        ]},
        {'label': 'Drag scroll', 'content': [
            dd('Divisor X', 'id_dragscroll_divisor_h', 23, DIVISOR_OPTIONS),
            dd('Divisor Y', 'id_dragscroll_divisor_v', 24, DIVISOR_OPTIONS),
            t('Invert X', 'id_dragscroll_invert_h', 21),
            t('Invert Y', 'id_dragscroll_invert_v', 22),
            r('Straighten', 'id_dragscroll_straighten_enabled', 51, 0, 100),
            t('End toggled drag scroll on keypress', 'id_dragscroll_enable_end_on_keypress', 28),
            t('Line by line (off = smooth on Windows, Linux)', 'id_ap_drag_lines', 131),
            r('Toggled drag scroll ends after idle seconds (0 = never)', 'id_ap_ds_timeout', 133, 0, 120),
        ]},
    ]},
    {'label': 'Motion', 'showIf': '{id_ap_version} >= 17', 'content': [
        {'label': 'Active profile', 'content': [
            dd('Grip', 'id_ap_motion_active', 162, [['Fingertip', 0], ['PIP joint', 1]]),
        ]},
        *[{'label': name, 'content': [
            r(label, f'id_ap_motion{slot}_{key}', 163, lo, hi, slot, field)
            for field, (key, label, lo, hi) in enumerate(motion_fields)
        ]} for slot, name in enumerate(['Fingertip', 'PIP joint'])],
    ]},
    {'label': 'Lighting', 'content': [
        {'label': 'Action lighting', 'content': [
            r('Light up on', 'id_ap_led_flags', 144, 0, 31),
        ]},
        {'label': 'Colours', 'content': [
            {'label': n, 'type': 'color', 'content': [f'id_ap_col{i}', 0, 143, i]}
            for i, n in enumerate(colour_names)
        ]},
    ]},
    {'label': 'Tap dance', 'content': [
        {'label': f'Tap dance {i + 1}  (key TD({i + 1}))', 'content': [
            k('Tap', f'id_ap_td{i}_tap', 140, i, 0),
            k('Hold', f'id_ap_td{i}_hold', 140, i, 1),
            k('Double tap', f'id_ap_td{i}_dtap', 140, i, 2),
            k('Tap, then hold', f'id_ap_td{i}_taphold', 140, i, 3),
            r('Tapping term (ms)', f'id_ap_td{i}_term', 140, 100, 1000, i, 4),
        ]}
        for i in range(16)
    ]},
    {'label': 'Hold-Chords', 'content': [
        {'label': 'Hold-Chord settings', 'content': [
            {**r('Hold activation time (ms, 0 = instant)', 'id_ap_hc_hold_term', 155, 0, 500), 'showIf': '{id_ap_version} >= 13'},
            {**r('Ball gesture distance (ball counts)', 'id_ap_hc_ball_thresh', 156, 10, 1000), 'showIf': '{id_ap_version} >= 15'},
            {**r('Ball slow repeat rate (repeats/s, 0 = fixed distance)', 'id_ap_hc_ball_rate_min', 157, 0, 60), 'showIf': '{id_ap_version} >= 16'},
            {**r('Ball max repeat rate (repeats/s, 0 = unlimited)', 'id_ap_hc_ball_rate_max', 158, 0, 100), 'showIf': '{id_ap_version} >= 16'},
            {**r('Ball slow speed (counts/s)', 'id_ap_hc_ball_speed_low', 159, 50, 4000), 'showIf': '{id_ap_version} >= 16'},
            {**r('Ball fast speed (counts/s)', 'id_ap_hc_ball_speed_high', 160, 200, 8000), 'showIf': '{id_ap_version} >= 16'},
            {**r('Ball repeat speed curve (tenths, 10 = 1.0 linear)', 'id_ap_hc_ball_rate_curve', 161, 5, 30), 'showIf': '{id_ap_version} >= 16'},
            r('Move-unblock distance for Smart mode (ball counts)', 'id_ap_hc_move_thresh', 153, 1, 60),
            r('Smart auto-unblock delay (ms, 0 = move only)', 'id_ap_hc_unblock_ms', 154, 0, 2000),
            t('Mirror Hold-Chords in left-hand mode (v23 and older, v24 always does)', 'id_ap_combo_mirror', 145),
        ]},
        {'label': 'Host button modes', 'content': [
            r(f'{n} host config', f'id_ap_hc_host{c}', 152, 0, 63, c)
            for c, n in enumerate(button_names)
        ]},
        *[
            {
                'label': f'Hold-Chord {i + 1}',
                **({'showIf': '{id_ap_version} >= ' + ('20' if i >= 32 else '14')} if i >= 24 else {}),
                'content': [
                    dd('Hold button', f'id_ap_hc{i}_hold', 151, [['Unused', 255], *[[n, c] for c, n in enumerate(button_names)]], i, 0),
                    {**r('Nested hold buttons (bitmask)', f'id_ap_hc{i}_sub', 151, 0, 255, i, 4), 'showIf': '{id_ap_version} >= 14'},
                    r('Trigger buttons / knob / ball (bitmask)', f'id_ap_hc{i}_triggers', 151, 0, 65535, i, 1),
                    k('Sends', f'id_ap_hc{i}_out', 151, i, 3),
                ],
            }
            for i in range(128)
        ],
        {'label': 'Combos (two buttons together)', 'showIf': '{id_ap_version} >= 22', 'content': [
            r('Combo window (ms between the two presses)', 'id_ap_pair_term', 170, 15, 120),
            *[item for i in range(28) for item in (
                r(f'Combo {i + 1} buttons (bitmask of two)', f'id_ap_pair{i}_btns', 169, 0, 255, i, 0),
                k(f'Combo {i + 1} sends', f'id_ap_pair{i}_out', 169, i, 1),
            )],
        ]},
    ]},
    # 171: [gesture, field] with field 0 = on, 1 = key. 174 (practice counts) is not a setting: via.js reads it.
    {'label': 'Ball gestures', 'showIf': '{id_ap_version} >= 24', 'content': [
        *[{'label': name, 'content': [
            t('On', f'id_ap_bg{i}_on', 171, i, 0),
            k('Sends', f'id_ap_bg{i}_key', 171, i, 1),
        ]} for i, name in enumerate(ball_gestures)],
        {'label': 'Modes', 'content': [
            t('Circle to scroll', 'id_ap_circle_scroll', 172),
            t('Practice mode (count only)', 'id_ap_practice', 173),
        ]},
    ]},
]

out = {
    'name': 'Ploopy A+ Trackball (viam)',
    'vendorId': '0x5043',
    'productId': '0x81DB',
    'matrix': {'rows': 2, 'cols': 8},
    'customKeycodes': custom,
    'layouts': {'keymap': keymap},
    'menus': menus,
}
dest = here / 'aplus-viam.json'
raw = json.dumps(out, separators=(',', ':'))
dest.write_text(raw)
print('wrote', dest, len(raw), 'bytes')
