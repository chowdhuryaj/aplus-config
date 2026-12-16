"""Build firmware/aplus-viam.json (VIA v3 definition) from plodah's Adept menus plus the A+ parts.
Usage:
  python3 firmware/make_json.py <plodah ploopy_viamenus checkout>
  python3 firmware/make_json.py --update-existing"""
import json, sys, pathlib

here = pathlib.Path(__file__).parent
update_existing = len(sys.argv) > 1 and sys.argv[1] == '--update-existing'


def r(label, name, vid, lo, hi, *extra):
    return {'label': label, 'type': 'range', 'options': [lo, hi], 'content': [name, 0, vid, *extra]}
def t(label, name, vid):
    return {'label': label, 'type': 'toggle', 'content': [name, 0, vid]}
def v7(item):
    return dict(item, showIf='{id_ap_version} >= 7')
def v10(item):
    return dict(item, showIf='{id_ap_version} >= 10')
def k(label, name, vid, *extra):
    return {'label': label, 'type': 'keycode', 'content': [name, 0, vid, *extra]}


if update_existing:
    existing = json.load(open(here / 'aplus-viam.json'))
    REPLACE = {'A+', 'Tap dance', 'Combos', 'Lighting', 'Tap-Hold (QMK)', 'Key overrides', 'Mouse button overrides', 'Hold-Chords'}
    menus = [m for m in existing['menus'] if m.get('label') not in REPLACE]
    custom = existing['customKeycodes']
    keymap = existing['layouts']['keymap']
else:
    src = json.load(open(pathlib.Path(sys.argv[1]) / 'via_json' / 'trackball_madromys_8.json'))

    def keep(item):
        if not isinstance(item, dict):
            return True
        cond = item.get('showIf', '')
        if '{id_firmware_version} < 2' in cond and '>=' not in cond:
            return False  # old-firmware variants
        if 'msjiggler' in json.dumps(item.get('content', ''))[:60] or 'Jiggler' in item.get('label', ''):
            return False  # jiggler is not built in
        return True

    def prune(items):
        out = []
        for it in items:
            if not keep(it):
                continue
            if isinstance(it, dict) and 'type' not in it and isinstance(it.get('content'), list):
                it = dict(it, content=prune(it['content']))
            out.append(it)
        return out

    menus = prune(src['menus'])

    # Jiggler is not built: drop its wiggle action (option value 2).
    def drop_jiggler(x):
        if isinstance(x, dict):
            if 'options' in x:
                x['options'] = [o for o in x['options'] if not (isinstance(o, list) and 'Jiggler' in str(o[0]))]
            for v in x.values():
                drop_jiggler(v)
        elif isinstance(x, list):
            for v in x:
                drop_jiggler(v)
    drop_jiggler(menus)

    # Drag scroll divisors: add the A+'s fast steps (stored in quarters).
    for m in menus:
        for sec in m['content']:
            for it in sec['content']:
                if isinstance(it, dict) and it.get('content', [''])[0] in ('id_dragscroll_divisor_h', 'id_dragscroll_divisor_v'):
                    it['options'] = [o for o in it['options'] if o[1] >= 4 or o[1] == 0]
                    it['options'][1:1] = [['0.25', 1], ['0.5', 2], ['0.75', 3]]

    # FW v7 removed wiggle gestures (11-13) and drag actions (61-68): drop their rows and any emptied section.
    # v9 replaces the old task switch menu with one OS-aware delay using the same VIA id.
    RETIRED = {11, 12, 13, *range(61, 69), *range(70, 82), *range(85, 89), 239, 243, 244, 246}
    for m in menus:
        for sec in m['content']:
            sec['content'] = [it for it in sec['content'] if not (it.get('content', [0, 0, 0])[2:3] and it['content'][2] in RETIRED)]
        m['content'] = [sec for sec in m['content'] if sec['content']]

    # Rotation: software orientation in 45 degree steps first, then the sensor's fine tilt (PMW_ROTATION_LIMIT 30).
    for m in menus:
        for sec in m['content']:
            if sec.get('label') == 'Rotation':
                for it in sec['content']:
                    if it['content'][0] == 'id_pointer_rotation_val':
                        it.update(label='Fine tilt (0–30°)', type='range', options=[0, 30])
                sec['content'].insert(0, {'label': 'Orientation', 'type': 'dropdown', 'content': ['id_ap_orientation', 0, 132],
                    'options': [['0° (Normal)', 0], ['45° CW', 1], ['90° CW', 2], ['135° CW', 3], ['180° (Flipped)', 4],
                                ['225° CW', 5], ['270° CW (90° CCW)', 6], ['315° CW (45° CCW)', 7]],
                    'showIf': '{id_ap_version} >= 3'})

    # Reserve retired slots so saved assignments keep their numbers.
    unused = {*range(1, 7), 11, 12, *range(16, 27)}
    custom = [dict(name=f'Unused {i}', title='(unused)', shortName='-') if i in unused
              else c for i, c in enumerate(src['customKeycodes'])] + [
        {'name': 'AP_FLICK', 'title': 'Hold, then flick the ball', 'shortName': 'Flick'},
        {'name': 'AP_HAND', 'title': 'Swap right/left-hand mode (mirrors every layer)', 'shortName': 'Hand'},
        {'name': 'AP_LED', 'title': 'LED brightness step', 'shortName': 'LED'},
        {'name': 'OS_DESK_NEXT', 'title': 'Next desktop (OS aware)', 'shortName': 'Desk>'},
        {'name': 'OS_DESK_PREV', 'title': 'Previous desktop (OS aware)', 'shortName': '<Desk'},
    ]
    assert len(custom) == 32

    # KLE rows: physical buttons as in Ploopy's VIA file, then the virtual keys (row 1 flicks, row 2 knobs, row 3 primary ball gestures).
    keymap = [
        [{'h': 2}, '0,1', {'x': 0.25, 'h': 1.25}, '0,2', {'x': 0.25, 'h': 1.25}, '0,3', {'x': 0.25, 'h': 2}, '0,4',
         {'x': 1}, '1,5', '1,6', '1,7', {'x': 1}, '3,5', '3,6', '3,7'],
        [{'y': 1.25, 'w': 1.75, 'h': 2}, '0,0', {'x': 1.25, 'w': 1.75, 'h': 2}, '0,5',
         {'x': 1}, '1,4', {'x': 1}, '1,0', {'x': 1}, '3,4', {'x': 1}, '3,0'],
        [{'x': 0.5, 'y': 1.25, 'w': 1.5, 'h': 1.5}, '0,6', {'x': 0.75, 'w': 1.5, 'h': 1.5}, '0,7',
         {'x': 1.25}, '1,3', '1,2', '1,1', {'x': 1}, '3,3', '3,2', '3,1'],
        [{'y': 0.5}, '2,0', '2,1', {'x': 0.5}, '2,2', '2,3'],
    ]

aplus_menu = {'label': 'A+', 'content': [
    {'label': 'Hand and lights', 'content': [
        t('Left-hand mode (mirror every layer)', 'id_ap_left_handed', 120),
        r('LED brightness', 'id_ap_led_brightness', 121, 0, 4),
    ]},
    {'label': 'App switching', 'showIf': '{id_ap_version} >= 9', 'content': [
        r('Hold Command (Mac) or Alt (Windows) after Next/Prev app (ms)', 'id_taskswitch_delay', 88, 0, 10000),
    ]},
    {'label': 'Knobs', 'content': [
        {'label': 'Smooth scrolling', 'type': 'dropdown', 'content': ['id_ap_hires', 0, 122],
         'options': [['Auto (Windows, Linux)', 0], ['Always', 1], ['Never (discrete notches)', 2]]},
        r('Smooth speed, vertical (higher = slower)', 'id_ap_div_v', 123, 1, 32),
        r('Smooth speed, horizontal (higher = slower)', 'id_ap_div_h', 124, 1, 32),
        r('Notch size when discrete (5760 = 1 turn; 240 = 24/turn)', 'id_ap_lowres_tick', 125, 60, 2880),
        v10(r('macOS scroll pace (ms between ticks, 0 = off)', 'id_ap_mac_pace', 139, 0, 120)),
        r('Key repeat step for non-scroll keys (5760 = 1 turn)', 'id_ap_key_tick', 126, 60, 2880),
        t('Reverse left knob', 'id_ap_invert_l', 127),
        t('Reverse right knob', 'id_ap_invert_r', 128),
    ]},
    {'label': 'Drag scroll', 'content': [
        dict(t('Line by line (off = smooth on Windows, Linux)', 'id_ap_drag_lines', 131), showIf='{id_ap_version} >= 2'),
        dict(r('Toggled drag scroll ends after idle seconds (0 = never)', 'id_ap_ds_timeout', 133, 0, 120), showIf='{id_ap_version} >= 4'),
    ]},
    {'label': 'Flick gestures', 'content': [
        r('Flick distance (higher = longer flick)', 'id_ap_flick_threshold', 129, 10, 1000),
        {'label': 'Directions', 'type': 'dropdown', 'content': ['id_ap_flick_ways', 0, 135], 'showIf': '{id_ap_version} >= 4',
         'options': [['8 (with diagonals)', 0], ['4 (diagonals snap to the nearer axis)', 1]]},
        dict(r('Armed flick window, tenths of a second (Flick tapped in a tap dance)', 'id_ap_flick_window', 134, 5, 50), showIf='{id_ap_version} >= 4'),
    ]},
    {'label': 'Layers', 'content': [
        dict(r('Toggled layers return to base after idle seconds (0 = never)', 'id_ap_layer_timeout', 136, 0, 120), showIf='{id_ap_version} >= 4'),
    ]},
    {'label': 'About', 'content': [
        r('A+ firmware version (info only)', 'id_ap_version', 130, 0, 255),
    ]},
]}
menus.insert(0, aplus_menu)

td = [{'label': f'Tap dance {i + 1}  (key TD({i + 1}); v8 adds Ploopy, macros, Special and layer actions)', 'content': [
    k('Tap', f'id_ap_td{i}_tap', 140, i, 0),
    k('Hold', f'id_ap_td{i}_hold', 140, i, 1),
    k('Double tap', f'id_ap_td{i}_dtap', 140, i, 2),
    k('Tap, then hold', f'id_ap_td{i}_taphold', 140, i, 3),
    {'label': 'Tapping term (ms)', 'type': 'range', 'options': [100, 1000], 'content': [f'id_ap_td{i}_term', 0, 140, i, 4]},
]} for i in range(16)]

combo_layers = [['Global (all layers)', 255], *[[f'Layer {l}', l] for l in range(8)]]
combos = [{'label': 'Combo timing', 'content': [
    {'label': 'Keys must be pressed within (ms)', 'type': 'range', 'options': [10, 500], 'content': ['id_ap_combo_term', 0, 142]},
    v7(t('Mirror combos and hold-chords in left-hand mode', 'id_ap_combo_mirror', 145))]}]
combos += [{'label': f'Combo {i + 1}', 'content': [
    {'label': 'Physical buttons (bitmask)', 'type': 'range', 'options': [0, 255], 'content': [f'id_ap_combo{i}_mask', 0, 141, i, 0]},
    {'label': 'Scope', 'type': 'dropdown', 'options': combo_layers, 'content': [f'id_ap_combo{i}_layer', 0, 141, i, 1]},
    k('Sends', f'id_ap_combo{i}_out', 141, i, 2),
]} for i in range(16)]

colour_names = [*[f'Layer {l}' for l in range(8)], 'Flick held', 'Confirm blink', 'Right-hand mode', 'Left-hand mode',
                'Drag scroll', 'Sniper DPI', 'Combo / hold-chord flash', 'Sensor recovery alert']
colours = [{'label': n, 'type': 'color', 'content': [f'id_ap_col{i}', 0, 143, i]} for i, n in enumerate(colour_names)]
lights = [
    {'label': 'Action lighting', 'content': [v7(r('Light up on', 'id_ap_led_flags', 144, 0, 63))]},
    {'label': 'Colours', 'content': [c if i < 10 else v7(c) for i, c in enumerate(colours)]},
]
taphold = [{'label': 'Tap-hold keys (LT, MT)', 'content': [
    v7(r('Global tapping term (ms)', 'id_ap_tapping_term', 146, 50, 1000)),
    v7(r('Quick tap term (ms)', 'id_ap_quick_tap_term', 147, 0, 500)),
    v7(r('Behaviour', 'id_ap_taphold_flags', 148, 0, 7)),
]}]

button_names = ['BL', 'TLL', 'TL', 'TR', 'TRR', 'BR', 'Knob L', 'Knob R']
hold_chords = [
    {'label': 'Hold-Chord settings', 'content': [
        v10(r('Smart unblock distance (ball counts)', 'id_ap_hc_move_thresh', 153, 1, 60)),
        v10(r('Smart auto-unblock delay (ms, 0 = move only)', 'id_ap_hc_unblock_ms', 154, 0, 2000)),
    ]},
    {'label': 'Host button modes', 'content': [
        v10(r(f'{n} host config', f'id_ap_hc_host{c}', 152, 0, 31, c)) for c, n in enumerate(button_names)
    ]},
]
hold_chords += [{'label': f'Hold-Chord {i + 1}', 'content': [v10(x) for x in (
    {'label': 'Hold button', 'type': 'dropdown', 'options': [['Unused', 255], *[[n, c] for c, n in enumerate(button_names)]],
     'content': [f'id_ap_hc{i}_hold', 0, 151, i, 0]},
    {'label': 'Trigger buttons / knob (bitmask)', 'type': 'range', 'options': [0, 4095], 'content': [f'id_ap_hc{i}_triggers', 0, 151, i, 1]},
    {'label': 'Scope', 'type': 'dropdown', 'options': combo_layers, 'content': [f'id_ap_hc{i}_layer', 0, 151, i, 2]},
    k('Sends', f'id_ap_hc{i}_out', 151, i, 3),
)]} for i in range(24)]

menus[1:1] = [{'label': 'Tap dance', 'content': td}, {'label': 'Combos', 'content': combos}, {'label': 'Lighting', 'content': lights},
              {'label': 'Tap-Hold (QMK)', 'content': taphold}, {'label': 'Hold-Chords', 'content': hold_chords}]

out = {
    'name': 'Ploopy A+ Trackball (viam)', 'vendorId': '0x5043', 'productId': '0x81DB',
    'matrix': {'rows': 4, 'cols': 8}, 'customKeycodes': custom,
    'layouts': {'keymap': keymap}, 'menus': menus,
}
json.dump(out, open(here / 'aplus-viam.json', 'w'), separators=(',', ':'))
print('wrote', here / 'aplus-viam.json', len(json.dumps(out)), 'bytes')
