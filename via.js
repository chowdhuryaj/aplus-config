// A+ config: keycode tables, name <-> code, macro text <-> bytes, VIA protocol calls.
// No DOM here, so test.mjs can run it in node. Keycode values are QMK's (VIA protocol 12+).

export const VID = 0x5043, PID = 0x81DB, LAYERS = 8, COLS = 8, CUSTOM_ROWS = 2;

// Buttons in matrix column order, positions from Ploopy's info.json (units).
export const BUTTONS = [
  { label: 'Bottom left', x: 0, y: 2.25, w: 1.75, h: 2 },
  { label: 'Top left outer', x: 0, y: 0, w: 1, h: 2 },
  { label: 'Top left', x: 1.25, y: 0, w: 1, h: 1.25 },
  { label: 'Top right', x: 2.5, y: 0, w: 1, h: 1.25 },
  { label: 'Top right outer', x: 3.75, y: 0, w: 1, h: 2 },
  { label: 'Bottom right', x: 3, y: 2.25, w: 1.75, h: 2 },
  { label: 'Knob left', x: 0.5, y: 4.5, w: 1.75, h: 1.5 },
  { label: 'Knob right', x: 2.5, y: 4.5, w: 1.75, h: 1.5 },
];

// Stock: layer 1 is the left-hand layout (Hand toggle turns it on). Custom v11: 1 flat layer mirrored by left-hand mode.
export const layerNames = custom => custom ? ['Base'] : ['Right-hand', 'Left-hand', 'Control', 'Layer 3', 'Layer 4', 'Layer 5', 'Layer 6', 'Layer 7'];
export const LAYER_NAMES = layerNames(false);

// [code, QMK name, label, group, tip?]
export const KEYS = [];
const add = (group, code, name, label, tip) => KEYS.push({ code, name, label, group, tip });

'ABCDEFGHIJKLMNOPQRSTUVWXYZ'.split('').forEach((c, i) => add('Letters', 4 + i, 'KC_' + c, c));
'1234567890'.split('').forEach((c, i) => add('Numbers', 0x1E + i, 'KC_' + c, c));
[[0x28, 'ENT', 'Enter'], [0x29, 'ESC', 'Esc'], [0x2A, 'BSPC', 'Bksp'], [0x2B, 'TAB', 'Tab'], [0x2C, 'SPC', 'Space'],
 [0x4C, 'DEL', 'Del'], [0x49, 'INS', 'Ins'], [0x39, 'CAPS', 'Caps'], [0x65, 'APP', 'Menu']]
  .forEach(([c, n, l]) => add('Editing', c, 'KC_' + n, l));
[[0x2D, 'MINS', '-'], [0x2E, 'EQL', '='], [0x2F, 'LBRC', '['], [0x30, 'RBRC', ']'], [0x31, 'BSLS', '\\'], [0x33, 'SCLN', ';'],
 [0x34, 'QUOT', "'"], [0x35, 'GRV', '`'], [0x36, 'COMM', ','], [0x37, 'DOT', '.'], [0x38, 'SLSH', '/']]
  .forEach(([c, n, l]) => add('Punctuation', c, 'KC_' + n, l));
for (let i = 1; i <= 24; i++) add('F-keys', i <= 12 ? 0x39 + i : 0x67 + i - 12, 'KC_F' + i, 'F' + i);
[[0x50, 'LEFT', '←'], [0x52, 'UP', '↑'], [0x51, 'DOWN', '↓'], [0x4F, 'RGHT', '→'], [0x4A, 'HOME', 'Home'], [0x4D, 'END', 'End'],
 [0x4B, 'PGUP', 'PgUp'], [0x4E, 'PGDN', 'PgDn'], [0x46, 'PSCR', 'PrtSc'], [0x47, 'SCRL', 'ScrLk'], [0x48, 'PAUS', 'Pause']]
  .forEach(([c, n, l]) => add('Navigation', c, 'KC_' + n, l));
[[0x53, 'NUM', 'NumLk'], [0x54, 'PSLS', 'P/'], [0x55, 'PAST', 'P*'], [0x56, 'PMNS', 'P-'], [0x57, 'PPLS', 'P+'], [0x58, 'PENT', 'PEnt'],
 ...'123456789'.split('').map((d, i) => [0x59 + i, 'P' + d, 'P' + d]), [0x62, 'P0', 'P0'], [0x63, 'PDOT', 'P.'], [0x67, 'PEQL', 'P=']]
  .forEach(([c, n, l]) => add('Numpad', c, 'KC_' + n, l));
['CTL', 'SFT', 'ALT', 'GUI'].forEach((m, i) => {
  const l = ['Ctrl', 'Shift', 'Alt/Opt', 'Cmd/Win'][i];
  add('Modifiers', 0xE0 + i, 'KC_L' + m, 'L ' + l);
  add('Modifiers', 0xE4 + i, 'KC_R' + m, 'R ' + l);
});
[[0xA8, 'MUTE', 'Mute'], [0xA9, 'VOLU', 'Vol +'], [0xAA, 'VOLD', 'Vol −'], [0xAE, 'MPLY', 'Play/Pause'], [0xAB, 'MNXT', 'Next'],
 [0xAC, 'MPRV', 'Prev'], [0xAD, 'MSTP', 'Stop'], [0xBB, 'MFFD', 'FFwd'], [0xBC, 'MRWD', 'Rewind'], [0xB0, 'EJCT', 'Eject'],
 [0xBD, 'BRIU', 'Bright +'], [0xBE, 'BRID', 'Bright −'], [0xC1, 'MCTL', 'Mission Ctl'], [0xC2, 'LPAD', 'Launchpad'],
 [0xB6, 'WBAK', 'Web back'], [0xB7, 'WFWD', 'Web fwd'], [0xB9, 'WREF', 'Web reload'], [0xB5, 'WHOM', 'Web home'],
 [0xB4, 'WSCH', 'Web search'], [0xBA, 'WFAV', 'Favorites'], [0xB1, 'MAIL', 'Mail'], [0xB2, 'CALC', 'Calculator'],
 [0xB3, 'MYCM', 'My computer'], [0xBF, 'CPNL', 'Control panel'], [0xC0, 'ASST', 'Assistant'], [0xA5, 'PWR', 'Power'],
 [0xA6, 'SLEP', 'Sleep'], [0xA7, 'WAKE', 'Wake']]
  .forEach(([c, n, l]) => add('Media', c, 'KC_' + n, l));
[[0xD1, 'BTN1', 'Left click'], [0xD2, 'BTN2', 'Right click'], [0xD3, 'BTN3', 'Middle click'], [0xD4, 'BTN4', 'Back'],
 [0xD5, 'BTN5', 'Forward'], [0xD6, 'BTN6', 'Button 6'], [0xD7, 'BTN7', 'Button 7'], [0xD8, 'BTN8', 'Button 8'],
 [0xD9, 'WHLU', 'Wheel ↑'], [0xDA, 'WHLD', 'Wheel ↓'], [0xDB, 'WHLL', 'Wheel ←'], [0xDC, 'WHLR', 'Wheel →'],
 [0xCD, 'UP', 'Move ↑'], [0xCE, 'DOWN', 'Move ↓'], [0xCF, 'LEFT', 'Move ←'], [0xD0, 'RGHT', 'Move →'],
 [0xDD, 'ACL0', 'Speed 0'], [0xDE, 'ACL1', 'Speed 1'], [0xDF, 'ACL2', 'Speed 2']]
  .forEach(([c, n, l]) => add('Mouse', c, 'MS_' + n, l));
// Stock A+ keys. 0x7E40+ are the keymap's own keys (SAFE_RANGE); 0x7E00+ are Ploopy's shared ones.
const STOCK_PLOOPY = [[0x7E44, 'PKC_GESTURE', 'Flick gesture', 'Hold and flick the ball: 8 fixed commands (copy, paste, undo, desktops...)'],
 [0x7E45, 'PKC_DRAG_SCROLL', 'Drag scroll', 'Ball scrolls while held (or toggles, see Drag mode toggle)'],
 [0x7E47, 'PKC_BLINKY_DPI_CONFIG', 'DPI cycle', 'Cycles 600/900/1200/1600/2400, LEDs blink the step. Saved on the A+'],
 [0x7E40, 'PKC_TGL_MIRROR', 'Hand toggle', 'Switches right/left-hand mode (turns the left-hand layer 1 on or off). Saved on the A+'],
 [0x7E41, 'PKC_TGL_VERT_SCRL', 'V-knob arrows', 'Vertical knob: scroll or Up/Down arrows. Saved on the A+'],
 [0x7E42, 'PKC_TGL_HORIZ_SCRL', 'H-knob arrows', 'Horizontal knob: scroll or Left/Right arrows. Saved on the A+'],
 [0x7E43, 'PKC_TGL_DRAG_SCRL', 'Drag mode', 'Drag scroll key: hold or toggle. Saved on the A+'],
 [0x7E46, 'PKC_ADJUST_LED_BRIGHTNESS', 'LED bright', 'Steps LED brightness 1-4. Saved on the A+'],
 [0x7E00, 'DPI_CONFIG', 'DPI (no blink)', 'Ploopy common DPI cycle'],
 [0x7E01, 'DRAG_SCROLL', 'Drag (basic)', 'Ploopy common drag scroll, ignores Drag mode']];
[[0x00, 'KC_NO', 'None', 'Does nothing'], [0x01, 'KC_TRNS', '▽', 'Transparent: uses the key from the layer below'],
 [0x7C00, 'QK_BOOT', 'Bootloader', 'Puts the A+ in flashing mode'], [0x7C01, 'QK_REBOOT', 'Reboot', ''],
 [0x7C03, 'QK_CLEAR_EEPROM', 'Clear EEPROM', 'Wipes keymap, macros and settings on next boot']]
  .forEach(([c, n, l, t]) => add('Special', c, n, l, t));
const BASE = KEYS.splice(0), SPECIAL = BASE.filter(k => k.group === 'Special');
BASE.splice(BASE.length - SPECIAL.length);

// Custom firmware: OS group = OS_* keys; Ploopy group = the other customKeycodes (0x7E00+i) and the tap dances.
const OS_KEYS = [[0x7E40, 'OS_COPY', 'Copy', 'Copy (Cmd/Ctrl)'], [0x7E41, 'OS_PASTE', 'Paste', 'Paste (Cmd/Ctrl)'],
  [0x7E42, 'OS_CUT', 'Cut', 'Cut (Cmd/Ctrl)'], [0x7E43, 'OS_UNDO', 'Undo', 'Undo (Cmd/Ctrl)'],
  [0x7E44, 'OS_REDO', 'Redo', 'Redo (Cmd/Ctrl)'],
  [0x7E45, 'OS_APP_NEXT', 'Next app', 'Next app (OS): Cmd+Tab on macOS, Alt+Tab elsewhere. Repeat to cycle. Adjust the release delay in Settings → A+ → App switching'],
  [0x7E46, 'OS_APP_PREV', 'Prev app', 'Previous app (OS): Cmd+Shift+Tab on macOS, Alt+Shift+Tab elsewhere. Uses the same release delay as Next app'],
  [0x7E47, 'OS_ZOOM_IN', 'Zoom in', 'Zoom in (OS): Cmd+= on macOS, Ctrl+= elsewhere'],
  [0x7E48, 'OS_ZOOM_OUT', 'Zoom out', 'Zoom out (OS): Cmd+- on macOS, Ctrl+- elsewhere'],
  [0x7E49, 'OS_ZOOM_RST', 'Zoom reset', 'Actual size (OS): Cmd+0 on macOS, Ctrl+0 elsewhere'],
  [0x7E4A, 'OS_TAB_NEW', 'New tab', 'New tab (OS): Cmd+T on macOS, Ctrl+T elsewhere'],
  [0x7E4B, 'OS_TAB_NEXT', 'Next tab', 'Next tab: Ctrl+Tab'],
  [0x7E4C, 'OS_TAB_PREV', 'Prev tab', 'Previous tab: Ctrl+Shift+Tab'],
  [0x7E4D, 'OS_TAB_CLOSE', 'Close tab', 'Close tab (OS): Cmd+W on macOS, Ctrl+W elsewhere'],
  [0x7E4E, 'OS_WIN_CLOSE', 'Close window', 'Close/quit window (OS): Cmd+Q on macOS, Alt+F4 elsewhere'],
  [0x7E4F, 'OS_SEL_ALL', 'Select all', 'Select all (OS): Cmd+A on macOS, Ctrl+A elsewhere'],
  [0x7E50, 'OS_DEL_WORD', 'Del word', 'Delete word forward (OS): Opt+Del on macOS, Ctrl+Del elsewhere'],
  [0x7E51, 'OS_BSPC_WORD', 'Bspc word', 'Delete word backward (OS): Opt+Bksp on macOS, Ctrl+Bksp elsewhere'],
  [0x7E52, 'OS_SEL_WORD', 'Select word', 'Select whole word (OS): Opt+← then Opt+Shift+→ on macOS, Ctrl+← then Ctrl+Shift+→ elsewhere'],
  [0x7E53, 'OS_WORD_LEFT', 'Word ←', 'Move word left (OS): Opt+← on macOS, Ctrl+← elsewhere'],
  [0x7E54, 'OS_WORD_RIGHT', 'Word →', 'Move word right (OS): Opt+→ on macOS, Ctrl+→ elsewhere'],
  [0x7E55, 'OS_SEL_WORD_L', 'Sel word ←', 'Select word left (OS): Opt+Shift+← on macOS, Ctrl+Shift+← elsewhere'],
  [0x7E56, 'OS_SEL_WORD_R', 'Sel word →', 'Select word right (OS): Opt+Shift+→ on macOS, Ctrl+Shift+→ elsewhere'],
  [0x7E57, 'OS_DEL_LINE', 'Del line →', 'Delete to end of line (OS): Cmd+Shift+→ then Del on macOS, Shift+End then Del elsewhere'],
  [0x7E58, 'OS_BSPC_LINE', 'Bspc line ←', 'Delete to start of line (OS): Cmd+Bksp on macOS, Shift+Home then Bksp elsewhere'],
  [0x7E59, 'OS_SEL_LINE', 'Select line', 'Select whole line (OS): Cmd+← then Cmd+Shift+→ on macOS, Home then Shift+End elsewhere'],
  [0x7E5A, 'OS_LINE_START', 'Line start', 'Jump to line start (OS): Cmd+← on macOS, Home elsewhere'],
  [0x7E5B, 'OS_LINE_END', 'Line end', 'Jump to line end (OS): Cmd+→ on macOS, End elsewhere'],
  [0x7E5C, 'OS_SEL_LINE_L', 'Sel line ←', 'Select to line start (OS): Cmd+Shift+← on macOS, Shift+Home elsewhere'],
  [0x7E5D, 'OS_SEL_LINE_R', 'Sel line →', 'Select to line end (OS): Cmd+Shift+→ on macOS, Shift+End elsewhere'],];
const DRAG_TD_KEY = [0x5700, 'TD(0)', 'Drag scroll', 'Drag scroll: tap to toggle (any click exits and passes through), hold for momentary'];
const SCROLL_MODE_KEY = [0x7E5E, 'AP_SCROLL_MODE', 'Scroll mode', 'Toggle smooth hi-res vs discrete notch scrolling on Windows/Linux (1 blink = discrete, 2 blinks = smooth)'];

export const CLICK_LOCK = 0x7E5F, CRUISE = 0x7E60, DBL_CLICK = 0x7E61, TPL_CLICK = 0x7E62; // firmware v22+
const CLICK_LOCK_KEY = [CLICK_LOCK, 'AP_CLICK_LOCK', 'Click lock', 'Hold a mouse button (left, right, middle, back or forward) and press this: the button stays down after you let go. Press that button again to release it, or press Click lock with nothing held to release every lock. The LEDs stay lit in the Hold-Chord color while locked'];
const CRUISE_KEY = [CRUISE, 'AP_CRUISE', 'Cruise scroll', 'Press this, then turn either knob to set a steady scroll speed: further is faster, back through zero reverses. Every step is a whole notch, so image viewers move one image at a time. Any A+ button stops it without clicking. The LEDs use the drag scroll color: blinking at zero, steady while scrolling. Time limit: Settings → A+ → Cruise scroll'];
const CLICK_KEYS = [[DBL_CLICK, 'AP_DBLCLK', 'Double click', 'Double left click: two clicks 60 ms apart. If left is held or locked, it is let go first'],
  [TPL_CLICK, 'AP_TPLCLK', 'Triple click', 'Triple left click: three clicks 60 ms apart. If left is held or locked, it is let go first']];

let byCode, byName;
export const TD_COUNT = 16;
export const COMBO_COUNT = 28; // every pair of the 8 buttons
// Free-ball gestures (firmware v24+), in the order of BG_* in aplus_gesture.h. Sizes are ball surface, not pixels.
export const BALL_GESTURES = [
  { name: 'Double circle, clockwise', short: '2× circle ↻', how: 'Roll two quick circles in a row, clockwise. About a second for both.', size: 'Rest, then 2 circles of ¼ to ½ inch, each under ¾ s' },
  { name: 'Double circle, counterclockwise', short: '2× circle ↺', how: 'The same, the other way round.', size: 'Rest, then 2 circles of ¼ to ½ inch, each under ¾ s' },
  { name: 'Up-down wiggle', short: 'Wiggle ↕', how: 'Shake the ball up and down, 4 or 5 quick strokes.', size: 'Rest, then 5 strokes of ¼ to 1½ inch, each under 0.3 s' },
  { name: 'Side-to-side wiggle', short: 'Wiggle ↔', how: 'Shake the ball left and right, 4 or 5 quick strokes. Shaking the pointer to find it looks the same, so expect that to fire it too.', size: 'Rest, then 5 strokes of ¼ to 1½ inch, each under 0.3 s' },
  { name: 'Up and back, twice', short: '2× ↑ and back', how: 'Flick up and back to where you started, twice, then stop.', size: 'Rest, 4 strokes of ¼ to 1½ inch, each under 0.3 s, then rest' },
  { name: 'Down and back, twice', short: '2× ↓ and back', how: 'Flick down and back to where you started, twice, then stop.', size: 'Rest, 4 strokes of ¼ to 1½ inch, each under 0.3 s, then rest' },
  { name: 'Left and back, twice', short: '2× ← and back', how: 'Flick left and back to where you started, twice, then stop.', size: 'Rest, 4 strokes of ¼ to 1½ inch, each under 0.3 s, then rest' },
  { name: 'Right and back, twice', short: '2× → and back', how: 'Flick right and back to where you started, twice, then stop.', size: 'Rest, 4 strokes of ¼ to 1½ inch, each under 0.3 s, then rest' },
];
export const HC_COUNT = 128, HOST_COUNT = 8, COLOUR_COUNT = 8, HC_UNUSED = 255;
// Direct RMB waits for release or motion. A Tap Dance still owns its own timing.
export const rightClickOnRelease = (version, code) => version >= 19 && code === 0xD2;
// Resolve a dance like remember_drag_host. The editor reserves all five mouse
// buttons for clicks, but firmware drag handling only applies to buttons 2–5.
export function heldMouseButton(code, readDance) {
  const i = tdIndex(code);
  if (i >= 0) code = readDance(i, 'hold') || readDance(i, 'tap');
  return code >= 0xD1 && code <= 0xD5 ? code : 0;
}
export function workstationDrag(version, code, readDance) {
  return version >= 18 && heldMouseButton(code, readDance) >= 0xD2;
}
export const HC_MODES = [
  { id: 1, name: 'Smart', label: 'Smart (Move-Unblock)', tip: 'Buffers click briefly; unblocks on ball roll (staying armed for mid-drag chords) or skips click if a chord fires.' },
  { id: 0, name: 'Live', label: 'Live (Pass-Through)', tip: 'Sends press immediately (0 ms lag). Best for rapid clicking/dragging; stays armed for mid-drag chords.' },
  { id: 2, name: 'Deferred', label: 'Deferred (Tap-on-Release)', tip: 'Holds press until release; skips click if a chord or drag fires. Blocks normal dragging on this button.' },
];
export const HC_BALL_ACTIONS = [[0, 'Normal cursor'], [1, 'Drag scroll']];
export const HC_KNOB_NAMES = ['Knob L ↑', 'Knob L ↓', 'Knob R ↑', 'Knob R ↓'];
export const HC_BALL_DIRS = [
  { dir: 0, bit: 12, mask: 0x1000, name: 'Ball ↑', label: 'Roll Up', arrow: '↑' },
  { dir: 1, bit: 13, mask: 0x2000, name: 'Ball ↓', label: 'Roll Down', arrow: '↓' },
  { dir: 2, bit: 14, mask: 0x4000, name: 'Ball ←', label: 'Roll Left', arrow: '←' },
  { dir: 3, bit: 15, mask: 0x8000, name: 'Ball →', label: 'Roll Right', arrow: '→' },
];
export const HC_BALL_NAMES = HC_BALL_DIRS.map(d => d.name);
export const BALL_RATE_PRESETS = [
  { id: 'linear', name: 'Linear (Fixed)', rateMin: 0, rateMax: 0, speedLow: 200, speedHigh: 2000, curve: 10 },
  { id: 'precision', name: 'Precision → Fast', rateMin: 3, rateMax: 40, speedLow: 200, speedHigh: 2000, curve: 18 },
  { id: 'ramp', name: 'Smooth Ramp', rateMin: 4, rateMax: 30, speedLow: 200, speedHigh: 2000, curve: 10 },
  { id: 'gentle', name: 'Gentle / Tabs', rateMin: 2, rateMax: 10, speedLow: 200, speedHigh: 1500, curve: 7 },
];
// Matches hc_curve_q16() in aplus_dynamic.c: piecewise linear across [u^0.5, u^1, u^1.5, u^2, u^2.5, u^3].
export function ballCurve(u, curveTenths = 10) {
  if (u <= 0) return 0;
  if (u >= 1) return 1;
  const s = Math.sqrt(u), u2 = u * u;
  const p = [s, u, u * s, u2, u2 * s, u2 * u];
  const c = Math.min(Math.max(Math.round(curveTenths), 5), 30);
  const idx = Math.floor((c - 5) / 5), frac = (c - 5) % 5;
  return frac ? (p[idx] * (5 - frac) + p[idx + 1] * frac) / 5 : p[idx];
}
// Matches hc_ball_gain_q16() / Fixed-distance behavior in aplus_dynamic.c (repeats/sec for speedCps).
export function ballRepeatRate(speedCps, { thresh = 40, rateMin = 0, rateMax = 0, speedLow = 200, speedHigh = 2000, curve = 10 } = {}) {
  const v = Math.max(0, speedCps);
  if (rateMin <= 0) {
    const raw = v / Math.max(10, thresh);
    return rateMax > 0 ? Math.min(raw, rateMax) : raw;
  }
  const rMin = Math.min(Math.max(rateMin, 1), 60);
  const rMax = Math.max(rMin, Math.min(rateMax, 100));
  const vLo = Math.min(Math.max(speedLow, 50), 4000);
  const vHi = Math.max(vLo + 1, Math.min(speedHigh, 8000));
  if (v <= vLo) return rMin * (v / vLo);
  if (v >= vHi || rMax === rMin) return rMax;
  return rMin + (rMax - rMin) * ballCurve((v - vLo) / (vHi - vLo), curve);
}
export const packHostCfg = ({ mode = 0, liveRelease = false, ballAction = 0, ballOneshot = false } = {}) =>
  (mode & 3) | (liveRelease ? 4 : 0) | ((ballAction & 3) << 3) | (ballOneshot ? 32 : 0);
export const unpackHostCfg = v => ({
  mode: (v & 3) === 3 ? 0 : (v & 3),
  liveRelease: !!(v & 4),
  ballAction: ((v >> 3) & 3) > 1 ? 0 : ((v >> 3) & 3),
  ballOneshot: !!(v & 32),
});
// Left-hand mirror of row 0 (keymap.c hand_swap_config) and knob dirs (bits 8..11). Screen-space ball dirs (bits 12..15) stay unmirrored. An involution.
export const mirrorCol = c => [5, 4, 3, 2, 1, 0, 7, 6][c];
export const mirrorMask = m => [0, 1, 2, 3, 4, 5, 6, 7].reduce((out, c) => m >> c & 1 ? out | 1 << mirrorCol(c) : out, 0);
export const mirrorTriggerMask = m => mirrorMask(m & 0xFF) | [0, 1, 2, 3].reduce((out, k) => m >> (8 + k) & 1 ? out | 1 << (8 + (k ^ 2)) : out, 0) | (m & 0xF000);

// Tap dance slot bookkeeping. `vals` is a Map or plain object of setting values by id.
export const TD_FIELD_KEYS = ['tap', 'hold', 'dtap', 'taphold'];
export const tdIndex = code => code >= 0x5701 && code <= 0x5700 + TD_COUNT ? code - 0x5701 : -1;
// OS-aware keys: OS_DESK_NEXT/PREV (0x7E1E/F) and the keymap's OS_* user keycodes.
export const OS_USER_FIRST = 0x7E40, OS_USER_LAST = 0x7E5D;
export const isOsKeycode = code => code === 0x7E1E || code === 0x7E1F || (code >= OS_USER_FIRST && code <= OS_USER_LAST);
// Match td_event in aplus_dynamic.c. TD(0) resolves directly to drag scroll.
// v11 removes AP_FLICK, Sniper B, PMW_* rotation keys, LT/MT, and layer keys from tap dances.
export function tdSupports(code, version = 16) {
  if (!Number.isInteger(code) || code < 2 || code > 0xFFFF) return false;
  if (version >= 11) {
    if (code < 0x2000 || isOsKeycode(code)) return true;
    return (code >= 0x52A0 && code <= 0x52BF) ||
      (code >= 0x5600 && code <= 0x5700) ||
      (code >= 0x7700 && code <= 0x770F) ||
      [0x7C00, 0x7C01, 0x7C03].includes(code) ||
      code === 0x7E00 || code === 0x7E07 || code === 0x7E08 ||
      code === 0x7E1C || code === 0x7E1D ||
      code === 0x7E5E || (version >= 22 && code >= CLICK_LOCK && code <= TPL_CLICK);
  }
  if (code < 0x2000 || [0x5200, 0x5220, 0x5260].includes(code & ~0x1F) || code === 0x7E1B || isOsKeycode(code)) return true;
  if (version < 8) return false;
  return code <= 0x52FF || (code >= 0x5600 && code <= 0x5700) ||
    (code >= 0x7700 && code <= 0x770F) || [0x7C00, 0x7C01, 0x7C03].includes(code) ||
    code === 0x7E00 || (code >= 0x7E07 && code <= 0x7E0A) ||
    (code >= 0x7E0D && code <= 0x7E0F) || (code >= 0x7E1B && code <= 0x7E1D) ||
    (version >= 10 && code === 0x7E5E);
}
const getter = vals => k => vals instanceof Map ? vals.get(k) : vals[k];
export function tdRefCount(keymap, vals, i) {
  const code = 0x5701 + i;
  let n = (keymap ? keymap.flat() : []).filter(c => c === code).length;
  if (vals) {
    const get = getter(vals);
    for (let j = 0; j < HC_COUNT; j++) if (get(`id_ap_hc${j}_out`) === code) n++;
    for (let j = 0; j < COMBO_COUNT; j++) if (get(`id_ap_pair${j}_out`) === code) n++;
    for (let j = 0; j < BALL_GESTURES.length; j++) if (get(`id_ap_bg${j}_key`) === code) n++;
  }
  return n;
}
// Slot of a Hold-Chord that starts when two buttons go down one after the other, in either order. -1 = none.
// The firmware never runs a combo on such a pair (hc_pair in aplus_dynamic.c), so the editor refuses both.
export function chordOnPair(vals, a, b) {
  const get = getter(vals);
  for (let i = 0; i < HC_COUNT; i++) {
    const hold = get(`id_ap_hc${i}_hold`), trig = get(`id_ap_hc${i}_triggers`), sub = get(`id_ap_hc${i}_sub`) || 0;
    if (!trig || !(get(`id_ap_hc${i}_out`) > 1) || (hold !== a && hold !== b)) continue;
    if ((sub || (trig < 0x100 ? trig : 0)) >> (hold === a ? b : a) & 1) return i;
  }
  return -1;
}
export function tdHasData(vals, i) {
  if (!vals) return false;
  const get = getter(vals);
  return TD_FIELD_KEYS.some(f => get(`id_ap_td${i}_${f}`));
}
const tdTaken = (keymap, vals, i) => tdRefCount(keymap, vals, i) > 0 || tdHasData(vals, i);
export function tdUsedCount(keymap, vals) {
  let n = 0;
  for (let i = 0; i < TD_COUNT; i++) if (tdTaken(keymap, vals, i)) n++;
  return n;
}
export function tdNextFree(keymap, vals) {
  for (let i = 0; i < TD_COUNT; i++) if (!tdTaken(keymap, vals, i)) return i;
  return -1;
}

// Switch the key tables between stock and custom firmware. Call again after reading the definition's customKeycodes.
export function useFirmware(custom = false, defs = []) {
  const entries = (group, list) => list.map(([code, name, label, tip]) => ({ code, name, label, tip, group }));
  const own = custom ? defs.map((d, i) => /Jiggler/.test(d.name) || d.title === '(unused)' ? null // jiggler and retired slots: skip, keep the index
    : [0x7E00 + i, d.name, d.shortName || d.name, d.title || d.name]).filter(Boolean) : [];
  const isOs = k => k[1].startsWith('OS_');
  const tds = Array.from({ length: TD_COUNT }, (_, i) => [0x5701 + i, `TD(${i + 1})`, `Tap dance ${i + 1}`, `Tap dance ${i + 1}: set tap, hold, double tap and tap+hold`]);
  const extra = custom
    ? [...entries('OS', [...own.filter(isOs), ...OS_KEYS]), ...entries('Ploopy', [...own.filter(k => !isOs(k)), DRAG_TD_KEY, SCROLL_MODE_KEY, CLICK_LOCK_KEY, CRUISE_KEY, ...CLICK_KEYS, ...tds])]
    : entries('Ploopy', STOCK_PLOOPY);
  KEYS.splice(0, KEYS.length, ...BASE, ...extra, ...SPECIAL);
  byCode = new Map(KEYS.map(k => [k.code, k]));
  byName = new Map();
  for (const k of KEYS) {
    byName.set(k.name, k.code);
    const short = k.name.replace(/^(KC|MS|QK|PKC)_/, '');
    if (!byName.has(short)) byName.set(short, k.code); // KC_LEFT keeps LEFT, not MS_LEFT
  }
  addAliases();
}
function addAliases() { for (const [a, b] of Object.entries({
  KC_TRANSPARENT: 'KC_TRNS', _______: 'KC_TRNS', XXXXXXX: 'KC_NO', KC_ENTER: 'KC_ENT', KC_ESCAPE: 'KC_ESC',
  KC_BACKSPACE: 'KC_BSPC', KC_SPACE: 'KC_SPC', KC_DELETE: 'KC_DEL', KC_RIGHT: 'KC_RGHT', KC_PGDOWN: 'KC_PGDN',
  KC_LCMD: 'KC_LGUI', KC_RCMD: 'KC_RGUI', KC_LWIN: 'KC_LGUI', KC_LOPT: 'KC_LALT', KC_MEDIA_PLAY_PAUSE: 'KC_MPLY',
  KC_BTN1: 'MS_BTN1', KC_BTN2: 'MS_BTN2', KC_BTN3: 'MS_BTN3', KC_BTN4: 'MS_BTN4', KC_BTN5: 'MS_BTN5',
  KC_WH_U: 'MS_WHLU', KC_WH_D: 'MS_WHLD', KC_WH_L: 'MS_WHLL', KC_WH_R: 'MS_WHLR', QK_BOOTLOADER: 'QK_BOOT', RESET: 'QK_BOOT',
  KC_MS_UP: 'MS_UP', KC_MS_DOWN: 'MS_DOWN', KC_MS_LEFT: 'MS_LEFT', KC_MS_RIGHT: 'MS_RGHT',
  KC_MS_WH_UP: 'MS_WHLU', KC_MS_WH_DOWN: 'MS_WHLD', KC_MS_WH_LEFT: 'MS_WHLL', KC_MS_WH_RIGHT: 'MS_WHLR',
  ...Object.fromEntries([...Array(8)].map((_, i) => ['KC_MS_BTN' + (i + 1), 'MS_BTN' + (i + 1)])),
  ...Object.fromEntries([0, 1, 2].map(i => ['KC_MS_ACCEL' + i, 'MS_ACL' + i])), // VIA's names
})) byName.set(a, byName.get(b)); }
useFirmware(false);

// Modifier masks: 5 bits, 0x10 = right-hand side.
const MODS = { LCTL: 1, C: 1, LSFT: 2, S: 2, LALT: 4, A: 4, LOPT: 4, LGUI: 8, G: 8, LCMD: 8, LWIN: 8,
  RCTL: 0x11, RSFT: 0x12, RALT: 0x14, ALGR: 0x14, ROPT: 0x14, RGUI: 0x18, RCMD: 0x18, RWIN: 0x18,
  LCS: 3, C_S: 3, LCA: 5, LCG: 9, LSA: 6, LSG: 0xA, SGUI: 0xA, LAG: 0xC, MEH: 7, HYPR: 0xF,
  RCS: 0x13, RCA: 0x15, RSA: 0x16, RSG: 0x1A, RAG: 0x1C };
const LAYER_OPS = { TO: 0x5200, MO: 0x5220, DF: 0x5240, TG: 0x5260, OSL: 0x5280, TT: 0x52C0, PDF: 0x52E0 };
const LAYER_TIPS = { TO: 'Switch to', MO: 'Hold', DF: 'Default', TG: 'Toggle', OSL: 'Next key on', TT: 'Tap-toggle', PDF: 'Default (saved)' };

const modBits = m => ['CTL', 'SFT', 'ALT', 'GUI'].filter((_, i) => m & (1 << i));
const modName = m => modBits(m).map(b => 'MOD_' + (m & 0x10 ? 'R' : 'L') + b).join('|') || '0';
const modLabel = m => modBits(m).map(b => ({ CTL: 'Ctrl', SFT: 'Shift', ALT: 'Alt', GUI: 'Cmd' })[b]).join('+');
const hex = c => '0x' + c.toString(16).toUpperCase().padStart(4, '0');

export function nameOf(code) {
  if (byCode.has(code)) return byCode.get(code).name;
  const lo = code & 0xFF, l = code & 0x1F;
  if (code >= 0x100 && code < 0x2000) {
    const m = code >> 8, side = m & 0x10 ? 'R' : 'L';
    return modBits(m).reduceRight((s, b) => `${side}${b}(${s})`, nameOf(lo));
  }
  if (code >= 0x2000 && code < 0x4000) return `MT(${modName((code >> 8) & 0x1F)},${nameOf(lo)})`;
  if (code >= 0x4000 && code < 0x5000) return `LT(${(code >> 8) & 0xF},${nameOf(lo)})`;
  for (const [op, base] of Object.entries(LAYER_OPS)) if ((code & ~0x1F) === base) return `${op}(${l})`;
  if ((code & ~0x1F) === 0x52A0) return `OSM(${modName(l)})`;
  if (code >= 0x7700 && code < 0x7720) return 'M' + (code - 0x7700);
  if (code >= 0x5700 && code < 0x5800) return `TD(${code - 0x5700})`;
  return hex(code);
}

export function labelOf(code) {
  const k = byCode.get(code), lo = code & 0xFF, l = code & 0x1F;
  if (k) return k.label;
  if (code >= 0x100 && code < 0x2000) return (code >> 8 & 0x10 ? 'R ' : '') + modLabel(code >> 8) + '+' + labelOf(lo);
  if (code >= 0x2000 && code < 0x4000) return `${labelOf(lo)} / hold ${modLabel((code >> 8) & 0x1F)}`;
  if (code >= 0x4000 && code < 0x5000) return `${labelOf(lo)} / hold L${(code >> 8) & 0xF}`;
  for (const [op, base] of Object.entries(LAYER_OPS)) if ((code & ~0x1F) === base) return `${LAYER_TIPS[op]} L${l}`;
  if ((code & ~0x1F) === 0x52A0) return 'One-shot ' + modLabel(l);
  if (code >= 0x7700 && code < 0x7720) return 'Macro ' + (code - 0x7700);
  if (code >= 0x5701 && code < 0x5800) return 'Tap dance ' + (code - 0x5700);
  return hex(code);
}

export const tipOf = code => byCode.get(code)?.tip || nameOf(code) + ' · ' + hex(code);

// Split "a,b(c,d)" on top-level commas.
function args(s) {
  const out = []; let depth = 0, cur = '';
  for (const ch of s) {
    if (ch === ',' && !depth) { out.push(cur.trim()); cur = ''; continue; }
    if (ch === '(') depth++; if (ch === ')') depth--;
    cur += ch;
  }
  out.push(cur.trim());
  return out;
}

function parseMods(s) {
  return s.split('|').reduce((m, t) => {
    t = t.trim().toUpperCase().replace(/^MOD_/, '');
    if (!(t in MODS)) throw new Error('Unknown modifier ' + t);
    return m | MODS[t];
  }, 0);
}

const num = (s, max) => {
  const n = Number(s);
  if (!Number.isInteger(n) || n < 0 || n > max) throw new Error(`${s} must be 0-${max}`);
  return n;
};
const basic = s => {
  const c = parseKeycode(s);
  if (c > 0xFF) throw new Error(s + ' is not a basic key');
  return c;
};

// "KC_A", "A", "0x7E44", "LCTL(KC_C)", "LT(1,KC_A)", "MT(MOD_LSFT,KC_A)", "MO(2)", "M3"
export function parseKeycode(s) {
  s = String(s).trim();
  if (/^0x[0-9a-f]{1,4}$/i.test(s)) return parseInt(s, 16);
  const up = s.toUpperCase();
  if (byName.has(up) || byName.has(s)) return byName.get(up) ?? byName.get(s);
  let m = up.match(/^(?:M|MACRO)(\d+)$|^MACRO\((\d+)\)$/);
  if (m) return 0x7700 + num(m[1] ?? m[2], 15);
  m = up.match(/^(\w+)\((.*)\)$/);
  if (!m) throw new Error('Unknown key ' + s);
  const [, fn, rest] = m, a = args(rest);
  if (fn in LAYER_OPS) return LAYER_OPS[fn] | num(a[0], 15);
  if (fn === 'TD') return 0x5700 + num(a[0], 255);
  if (fn === 'CUSTOM') return 0x7E00 + num(a[0], 255);
  if (fn === 'LT') return 0x4000 | num(a[0], 15) << 8 | basic(a[1]);
  if (fn === 'MT') return 0x2000 | parseMods(a[0]) << 8 | basic(a[1]);
  if (fn === 'OSM') return 0x52A0 | parseMods(a[0]);
  if (fn in MODS) {
    const inner = parseKeycode(a[0]);
    if (inner >= 0x2000) throw new Error(fn + '() needs a basic key');
    return ((inner >> 8) | MODS[fn]) << 8 | (inner & 0xFF);
  }
  throw new Error('Unknown function ' + fn);
}

// Build a keycode from a basic key plus modifier mask: together (combo) or hold-mod/tap-key.
export const withMods = (code, mods, holdTap) => !mods ? code : (holdTap ? 0x2000 : 0) | mods << 8 | code;

// ---- Macros: VIA text <-> QMK send_string bytes ----
// Text is typed as-is; {{ and }} type a literal { and }. {KC_A} tap, {KC_LCTL,KC_C} chord, {+KC_X} press, {-KC_X} release, {250} wait ms.
const PRE = 1, TAP = 1, DOWN = 2, UP = 3, DELAY = 4;

// Use the same parser for the step editor, imported VIA text and the device writer.
export function macroSteps(text) {
  const steps = [];
  for (let i = 0; i < text.length; i++) {
    const ch = text[i];
    if ((ch === '{' || ch === '}') && text[i + 1] === ch) i++;
    else if (ch === '{') {
      const end = text.indexOf('}', i);
      if (end < 0) throw new Error('Missing }');
      const body = text.slice(i + 1, end).trim();
      i = end;
      if (/^\d+$/.test(body)) { steps.push({ kind: 'wait', ms: body }); continue; }
      const keys = args(body);
      if (keys.length === 1 && /^[+-]/.test(keys[0])) {
        steps.push({ kind: keys[0][0] === '+' ? 'down' : 'up', codes: [macroKey(keys[0].slice(1))] });
      } else steps.push({ kind: 'key', codes: keys.map(macroKey) });
      continue;
    }
    if (!/[\x20-\x7e\n\t]/.test(ch)) throw new Error(`Can't type "${ch}" in a macro`);
    if (steps.at(-1)?.kind === 'text') steps.at(-1).text += ch;
    else steps.push({ kind: 'text', text: ch });
  }
  // Firmware expands shortcuts into downs and reversed ups. Fold only byte-identical pairs.
  const result = [];
  for (let i = 0; i < steps.length; i++) {
    if (steps[i].kind !== 'up') { result.push(steps[i]); continue; }
    let count = 0;
    while (result.at(-1 - count)?.kind === 'down' && steps[i + count]?.kind === 'up' &&
           result.at(-1 - count).codes[0] === steps[i + count].codes[0]) count++;
    if (count < 2) { result.push(steps[i]); continue; }
    const codes = result.splice(-count).map(s => s.codes[0]);
    result.push({ kind: 'key', codes });
    i += count - 1;
  }
  return result;
}

export function macroText(steps) {
  return steps.map(s => {
    if (s.kind === 'text') return s.text.replace(/[{}]/g, '$&$&');
    if (s.kind === 'wait') {
      if (!/^\d+$/.test(s.ms)) throw new Error('Enter a whole number of milliseconds.');
      return `{${s.ms}}`;
    }
    const prefix = s.kind === 'down' ? '+' : s.kind === 'up' ? '-' : '';
    return '{' + prefix + s.codes.map(nameOf).join(',') + '}';
  }).join('');
}

export function macroToBytes(text) {
  const out = [];
  for (const s of macroSteps(text)) {
    if (s.kind === 'text') { for (const ch of s.text) out.push(ch.charCodeAt(0)); }
    else if (s.kind === 'wait') {
      out.push(PRE, DELAY);
      for (const digit of s.ms) out.push(digit.charCodeAt(0));
      out.push(0x7C);
    }
    else if (s.kind === 'key' && s.codes.length > 1) {
      for (const c of s.codes) out.push(PRE, DOWN, c);
      for (const c of [...s.codes].reverse()) out.push(PRE, UP, c);
    } else out.push(PRE, s.kind === 'down' ? DOWN : s.kind === 'up' ? UP : TAP, s.codes[0]);
  }
  return out;
}

// KeyboardEvent.code follows the physical key. Match QMK's USB usages, including the keypad.
const physicalKeys = new Map();
function mapCodes(first, names) {
  names.split(' ').forEach((name, i) => physicalKeys.set(name, first + i));
}
mapCodes(0x28, 'Enter Escape Backspace Tab Space Minus Equal BracketLeft BracketRight Backslash IntlHash Semicolon Quote Backquote Comma Period Slash CapsLock');
mapCodes(0x46, 'PrintScreen ScrollLock Pause Insert Home PageUp Delete End PageDown ArrowRight ArrowLeft ArrowDown ArrowUp');
mapCodes(0x53, 'NumLock NumpadDivide NumpadMultiply NumpadSubtract NumpadAdd NumpadEnter Numpad1 Numpad2 Numpad3 Numpad4 Numpad5 Numpad6 Numpad7 Numpad8 Numpad9 Numpad0 NumpadDecimal IntlBackslash ContextMenu Power NumpadEqual');
mapCodes(0xA8, 'AudioVolumeMute AudioVolumeUp AudioVolumeDown MediaTrackNext MediaTrackPrevious MediaStop MediaPlayPause');
for (const k of KEYS) {
  if (k.group === 'Letters') physicalKeys.set('Key' + k.label, k.code);
  if (k.group === 'Numbers') physicalKeys.set('Digit' + k.label, k.code);
  if (k.group === 'F-keys') physicalKeys.set(k.label, k.code);
}

export function recordedKey(e, shortcut = false, right = new Set()) {
  if (e.repeat || /^(Control|Alt|Shift|Meta)(Left|Right)$/.test(e.code)) return null;
  if (e.isComposing || (e.key === 'Dead' && !shortcut && !e.altKey)) throw new Error('Composition keys cannot be recorded.');
  const code = physicalKeys.get(e.code);
  if (!code) throw new Error(`Unsupported key: ${e.code || e.key}`);
  // Group ordinary typing into editable text. Keep explicit shortcuts and keypad taps physical.
  if (!shortcut && !e.ctrlKey && !e.altKey && !e.metaKey && /^[ -~]$/.test(e.key) &&
      (code < 0x28 || (code >= 0x2c && code <= 0x38))) return { kind: 'text', text: e.key };
  return recordedChord(e, code, right);
}

export function recordedChord(e, code, right) {
  const codes = [];
  for (const [i, flag] of ['ctrlKey', 'shiftKey', 'altKey', 'metaKey'].entries()) {
    if (e[flag]) codes.push((right.has(i) ? 0xe4 : 0xe0) + i);
  }
  return { kind: 'key', codes: [...codes, code] };
}

export class MacroRecording {
  steps = [];
  last = null;
  constructor(timing = 'none') { this.timing = timing; }
  add(step, now) {
    if (!step) return;
    const pause = now - this.last;
    if (this.last !== null) {
      const ms = this.timing === 'every' ? Math.round(pause)
        : this.timing === 'pauses' && pause >= 250 ? Math.min(10000, Math.round(pause / 50) * 50) : 0;
      if (ms > 0) this.steps.push({ kind: 'wait', ms: String(ms) });
    }
    this.last = now;
    if (step.kind === 'text' && this.steps.at(-1)?.kind === 'text') this.steps.at(-1).text += step.text;
    else this.steps.push(step);
  }
}

function macroKey(s) {
  const c = parseKeycode(s);
  if (c < 2 || c > 0xFF) throw new Error(s + ' can\'t go in a macro (basic keys, media and mouse only)');
  return c;
}

export function bytesToMacro(b) {
  let s = '';
  for (let i = 0; i < b.length; i++) {
    if (b[i] !== PRE) { const c = String.fromCharCode(b[i]); s += c === '{' || c === '}' ? c + c : c; continue; }
    const kind = b[++i];
    if (kind === DELAY) {
      let ms = '';
      while (++i < b.length && b[i] !== 0x7C) ms += String.fromCharCode(b[i]);
      s += `{${ms}}`;
    } else {
      const n = nameOf(b[++i]);
      s += `{${kind === DOWN ? '+' : kind === UP ? '-' : ''}${n}}`;
    }
  }
  return s;
}

export const encodeMacros = texts => texts.flatMap(t => [...macroToBytes(t), 0]);

export function decodeMacros(bytes, count) {
  const out = []; let cur = [];
  for (const b of bytes) {
    if (out.length === count) break;
    if (b === 0) { out.push(bytesToMacro(cur)); cur = []; } else cur.push(b);
  }
  while (out.length < count) out.push('');
  return out;
}

// ---- VIA protocol over any dev with cmd(bytes) -> Promise<Uint8Array(32)> ----
const CHUNK = 28;

// WebHID device: one command at a time, 32-byte reports. A reply counts only if byte 0 is the command id or 0xFF,
// so a late reply to an earlier (timed out) command is dropped. Reset and macro clear get 5 s, the rest 1 s.
export class HidDev {
  constructor(hid) {
    this.hid = hid; this.q = Promise.resolve();
    hid.oninputreport = e => { // assignment, not addEventListener: reconnecting must not stack listeners
      const r = new Uint8Array(e.data.buffer, e.data.byteOffset, e.data.byteLength);
      if (this.res && (r[0] === this.id || r[0] === 0xFF)) this.res(r);
    };
  }
  cmd(bytes) {
    const p = this.q.then(() => new Promise((ok, bad) => {
      const t = setTimeout(() => { this.res = null; bad(new Error('No reply from the A+. Replug it and connect again.')); }, bytes[0] === 0x06 || bytes[0] === 0x10 ? 5000 : 1000);
      this.id = bytes[0];
      this.res = r => { clearTimeout(t); this.res = null; ok(r); };
      const b = new Uint8Array(32); b.set(bytes);
      this.hid.sendReport(0, b).catch(e => { clearTimeout(t); this.res = null; bad(e); });
    }));
    this.q = p.catch(() => {});
    return p;
  }
}

export async function check(dev, bytes) {
  const r = await dev.cmd(bytes);
  if (r[0] === 0xFF) throw Object.assign(new Error('A+ refused command ' + hex(bytes[0])), { refused: true });
  return r;
}

// Custom firmware answers custom-get 0x08 with an echo; stock answers 0xFF. Returns config size or 0.
export async function detectCustom(dev) {
  const r = await dev.cmd([0x08, 0x00, 232]);
  return r[0] === 0x08 ? (r[3] << 8 | r[4]) || 1 : 0;
}
export async function detectVersion(dev) {
  const r = await dev.cmd([0x08, 0x00, 130]);
  return r[0] === 0x08 ? r[3] : 0;
}

// rows omitted: detect custom firmware (2 rows in v11+, 4 in v6-v10, 3 in v1-v5) vs stock (1 row).
export async function readDevice(dev, rows) {
  const p = await check(dev, [0x01]);
  const protocol = p[1] << 8 | p[2];
  const custom = rows ? rows > 1 : !!(await detectCustom(dev));
  if (rows == null) {
    const ver = custom ? await detectVersion(dev) : 0;
    rows = !custom ? 1 : ver >= 11 ? CUSTOM_ROWS : ver >= 6 ? 4 : 3;
  }
  const layers = Math.min((await check(dev, [0x11]))[1], LAYERS);
  const keymap = await readKeymap(dev, layers, rows);
  const macroCount = (await check(dev, [0x0C]))[1];
  const s = await check(dev, [0x0D]);
  const macroSize = s[1] << 8 | s[2];
  const buf = []; let zeros = 0;
  for (let off = 0; off < macroSize; off += CHUNK) {
    const n = Math.min(CHUNK, macroSize - off);
    const r = await check(dev, [0x0E, off >> 8, off & 0xFF, n]);
    const part = r.slice(4, 4 + n);
    buf.push(...part); zeros += part.filter(b => b === 0).length;
    if (zeros >= macroCount) break;
  }
  return { protocol, layers, rows, custom, keymap, macroCount, macroSize, macros: decodeMacros(buf, macroCount) };
}

// Whole keymap in 28-byte reports (0x12 / 0x13). Byte offset = ((layer*rows + row)*8 + col)*2, codes big-endian.
export async function readKeymap(dev, layers, rows) {
  const size = layers * rows * COLS * 2, b = [];
  for (let off = 0; off < size; off += CHUNK) {
    const n = Math.min(CHUNK, size - off);
    b.push(...(await check(dev, [0x12, off >> 8, off & 0xFF, n])).slice(4, 4 + n));
  }
  return Array.from({ length: layers }, (_, l) => Array.from({ length: rows * COLS }, (_, i) => b[(l * rows * COLS + i) * 2] << 8 | b[(l * rows * COLS + i) * 2 + 1]));
}
export async function writeKeymap(dev, keymap) {
  const b = keymap.flat().flatMap(c => [c >> 8, c & 0xFF]);
  for (let off = 0; off < b.length; off += CHUNK) {
    const part = b.slice(off, off + CHUNK);
    await check(dev, [0x13, off >> 8, off & 0xFF, part.length, ...part]);
  }
}

// A selection (row*8+col) from a bigger device does not exist on a smaller one.
export const clampSel = (sel, rows) => sel >= rows * COLS ? 0 : sel;

export const writeKey = (dev, layer, row, col, code) => check(dev, [0x05, layer, row, col, code >> 8, code & 0xFF]);

export async function writeMacros(dev, texts, size) {
  const bytes = encodeMacros(texts);
  if (bytes.length > size) throw new Error(`Macros use ${bytes.length} bytes, the A+ holds ${size}`);
  for (let off = 0; off < bytes.length; off += CHUNK) {
    const part = bytes.slice(off, off + CHUNK);
    await check(dev, [0x0F, off >> 8, off & 0xFF, part.length, ...part]);
  }
  return bytes.length;
}

// Pressed buttons as a bit mask (bit n = column n).
export const readMatrix = async dev => (await check(dev, [0x02, 0x03]))[3];

// ---- VIA menu definition (custom firmware): values, showIf, backup restore ----
// Bytes a menu item's value takes on the wire.
export const valueSize = it => it.type === 'keycode' || it.type === 'color' ? 2
  : it.type === 'range' ? (it.options[1] > 255 ? 2 : 1)
  : it.type === 'dropdown' ? (it.options.some(o => o[1] > 255) ? 2 : 1) : 1;
export const encodeValue = (it, n) => valueSize(it) === 2 ? [n >> 8 & 0xFF, n & 0xFF] : [n & 0xFF];
export const decodeValue = (it, b) => valueSize(it) === 2 ? b[0] << 8 | b[1] : b[0];

// Every item of every menu, flattened. Item id = content[0].
export const menuItems = menus => menus.flatMap(m => m.content.flatMap(s => s.content));
export const menuEntries = menus => menus.flatMap(m => m.content.flatMap(s => s.content.map(it => ({
  it, showIf: [m.showIf, s.showIf, it.showIf].filter(Boolean).map(e => `(${e})`).join(' && '),
}))));

export async function readItem(dev, it) {
  const [, ch, id, ...extra] = it.content; // [name, channel, value id, ...index bytes]
  const r = await check(dev, [0x08, ch, id, ...extra]);
  return decodeValue(it, r.slice(3 + extra.length));
}
export async function writeItem(dev, it, n) {
  const [, ch, id, ...extra] = it.content; // [name, channel, value id, ...index bytes]
  await check(dev, [0x07, ch, id, ...extra, ...encodeValue(it, n)]);
  await check(dev, [0x09, ch, id]);
}

// ---- Chord counter (firmware v22+): how often each Hold-Chord slot was used. Not a setting, so never in backups. ----
const u32 = n => [n >>> 24, n >>> 16 & 255, n >>> 8 & 255, n & 255];
const nowSec = () => Math.floor(Date.now() / 1000);
// {since: Date or null, uses: [count per slot], changed: [slot added or edited after since]}
export async function readChordUse(dev) {
  const h = await check(dev, [8, 0, 168, 255]), since = (h[4] << 24 | h[5] << 16 | h[6] << 8 | h[7]) >>> 0;
  const uses = [], changed = [];
  for (let s = 0; s < HC_COUNT; s += 12) {
    const r = await check(dev, [8, 0, 168, s]);
    for (let k = 0; k < 12 && s + k < HC_COUNT; k++) {
      uses.push(r[4 + 2 * k] << 8 | r[5 + 2 * k]);
      changed.push(!!(r[28 + (k >> 3)] >> (k & 7) & 1));
    }
  }
  return { since: since ? new Date(since * 1000) : null, uses, changed };
}
// The A+ has no clock, so the app supplies the start date: once after an update (keeps the counts), and on every reset.
export const stampChordUse = dev => check(dev, [7, 0, 168, 1, ...u32(nowSec())]);
export const resetChordUse = dev => check(dev, [7, 0, 168, 0, ...u32(nowSec())]);

// ---- Ball gesture practice counts (firmware v24+): in the A+'s memory until it is unplugged. Not a setting, not in backups. ----
// {counts: [per gesture], last: gesture or -1, seconds: since counting began, ago: seconds since the last one}
export async function readPractice(dev) {
  const d = (await check(dev, [8, 0, 174])).slice(3), n = (i, len) => d.slice(i, i + len).reduce((a, b) => a * 256 + b, 0);
  return { counts: BALL_GESTURES.map((_, i) => n(2 * i, 2)), last: d[16] < BALL_GESTURES.length ? d[16] : -1, seconds: n(17, 4), ago: n(21, 4) };
}
export const resetPractice = dev => check(dev, [7, 0, 174, 0]);

// ---- Full backup: keymap, macros and every custom setting in one JSON file ----
export const BACKUP_FORMAT = 'aplus-config-backup', BACKUP_VERSION = 1;
// Info-only rows are never saved or written.
export const isInfoOnly = it => /info only/i.test(it.label) || /^id_ap_version$/.test(it.content[0]);

// vals: Map of setting id -> value. Returns a plain object of the writable ones.
export function settingsSnapshot(menus, vals) {
  const out = {};
  for (const it of menuItems(menus)) if (!isInfoOnly(it) && vals.has(it.content[0])) out[it.content[0]] = vals.get(it.content[0]);
  return out;
}

// Throws a readable error unless f looks like an A+ or VIA backup. Returns f.
export function validateBackup(f) {
  if (!f || typeof f !== 'object' || Array.isArray(f)) throw new Error('Not a backup file (not a JSON object).');
  if (f.format !== undefined && f.format !== BACKUP_FORMAT) throw new Error(`Unknown backup format "${f.format}".`);
  if (f.version > BACKUP_VERSION) throw new Error(`Backup version ${f.version} is newer than this page (${BACKUP_VERSION}). Reload the page.`);
  const layers = f.codes ?? f.layers;
  if (!Array.isArray(layers) || !layers.every(Array.isArray)) throw new Error('Not an A+ or VIA backup file (no layers).');
  if (f.macros !== undefined && !(Array.isArray(f.macros) && f.macros.every(m => typeof m === 'string'))) throw new Error('Bad macros in backup (must be a list of text).');
  if (f.settings !== undefined) {
    if (!f.settings || typeof f.settings !== 'object' || Array.isArray(f.settings)) throw new Error('Bad settings in backup (must be an object).');
    for (const [id, n] of Object.entries(f.settings))
      if (!Number.isInteger(n) || n < 0 || n > 0xFFFF) throw new Error(`Bad setting in backup: ${id} = ${JSON.stringify(n)}`);
  }
  return f;
}

// v8 and earlier used separate drag actions and a second app switcher; v11 drops flick, Sniper B, rotation keys and layer keys.
const legacyNames = new Map([['Ploopy Drag Scroll', 0x7E01], ['Better DragSc Moment', 0x7E02], ['Better DragSc Toggle', 0x7E03],
  ['Task Switch Next', 0x7E05], ['Task Switch Prev', 0x7E06]]);
const RETIRED_V11 = new Set([0x7E09, 0x7E0A, 0x7E0D, 0x7E0E, 0x7E0F, 0x7E1B]);
const isLayerKey = c => (c >= 0x4000 && c < 0x5000) || (c >= 0x5200 && c < 0x52A0) || (c >= 0x52C0 && c < 0x5300);
const migrateAction = (c, v11 = false) => c >= 0x7E01 && c <= 0x7E03 ? 0x5700
  : c === 0x7E05 || c === 0x7E06 ? c + 0x40
  : c >= 0x7E10 && c <= 0x7E1A ? null
  : v11 && RETIRED_V11.has(c) ? null
  : c;

// Saved settings -> [item, value] writes for this definition, skipping unchanged, unknown and version-gated ids (plan.skipped).
// Ids with several items (value width set by another setting) go last, through the item that shows once the rest is set.
export function settingsPlan(menus, saved, vals) {
  const hasVer = vals instanceof Map ? vals.has('id_ap_version') : 'id_ap_version' in vals;
  const v11 = !hasVer || (vals instanceof Map ? vals.get('id_ap_version') : vals.id_ap_version) >= 11;
  const items = menuEntries(menus)
    .filter(({ it, showIf: cond }) => !isInfoOnly(it) && (!hasVer || !/id_ap_version/.test(cond) || showIf(cond, vals)))
    .map(({ it }) => it), plan = [];
  const of = id => items.filter(it => it.content[0] === id);
  const origCount = Object.keys(saved).length;
  saved = { ...saved };
  if (v11 && [8, 9, 10, 11, 12, 13, 14, 15].some(i => `id_ap_col${i}` in saved)) {
    const src = { ...saved };
    for (let i = 1; i <= 15; i++) delete saved[`id_ap_col${i}`];
    for (let i = 9; i <= 15; i++) if (`id_ap_col${i}` in src) saved[`id_ap_col${i - 8}`] = src[`id_ap_col${i}`];
  }
  if (v11 && 'id_ap_led_flags' in saved) saved.id_ap_led_flags &= 0x1F;
  for (const id of Object.keys(saved)) {
    if (of(id)[0]?.type === 'keycode') {
      const m = migrateAction(saved[id], v11);
      saved[id] = v11 && m != null && (isLayerKey(m) || (m >= 0x2000 && m < 0x4000)) ? null : m;
    } else if (v11 && /^id_ap_hc_host\d+$/.test(id) && ((saved[id] >> 3) & 3) > 1) {
      saved[id] &= ~0x18; // clear retired Flick ball action
    }
  }
  const known = Object.keys(saved).filter(id => of(id).length && saved[id] != null);
  plan.skipped = origCount - known.length;
  const merged = new Map([...vals, ...known.map(id => [id, saved[id]])]);
  const ids = known.filter(id => vals.get(id) !== saved[id]);
  for (const id of [...ids.filter(id => of(id).length === 1), ...ids.filter(id => of(id).length > 1)])
    plan.push([of(id).find(it => showIf(it.showIf, merged)) ?? of(id)[0], saved[id]]);
  return plan;
}

// showIf like "{id_a} == 1 && {id_b} < 2". vals: Map or object of id -> number. Unsafe/odd expressions count as shown.
export function showIf(expr, vals) {
  if (!expr) return true;
  const get = k => (vals instanceof Map ? vals.get(k) : vals[k]) ?? 0;
  const e = expr.replace(/\{([^}]+)\}/g, (_, k) => get(k.trim()));
  if (!/^[\d\s=!<>&|()]+$/.test(e)) return true;
  try { return !!new Function('return (' + e + ')')(); } catch { return true; }
}

// Backup (codes, or VIA-style key names) -> writes [layer,row,col,code] that fit this device.
// Skipped, counted in plan.skipped: names this firmware does not know (PKC_* on custom, AP_*/OS_* on stock),
// retired v11 keys (flick, Sniper B, PMW_*, layer keys), and user/TD codes across firmware kinds.
// When restoring a 3/4-row v1-v10 custom backup onto v11 (2 rows), row 2 (knobs) maps to row 1.
export function restorePlan(b, rows, layers) {
  const plan = []; plan.skipped = 0;
  const code = k => {
    if (typeof k === 'number') return k;
    if (rows > 1 && legacyNames.has(k)) return legacyNames.get(k);
    try { return parseKeycode(k); } catch { return null; }
  };
  const flat = b.codes ?? b.layers.map(l => l.map(code));
  const v11 = rows === 2 && layers === 1;
  flat.slice(0, layers).forEach((l, li) => {
    const src = rows === 2 && b.custom !== false && l.length >= 24
      ? [...l.slice(0, 8), ...l.slice(16, 24)]
      : l;
    src.slice(0, rows * COLS).forEach((c, i) => {
      const foreign = b.custom !== undefined && b.custom !== (rows > 1) && (c >= 0x7E00 && c < 0x7F00 || c >= 0x5700 && c < 0x5800);
      if (rows > 1) c = migrateAction(c, v11);
      if (v11 && c != null && isLayerKey(c)) c = null;
      if (c == null || foreign) return plan.skipped++;
      plan.push([li, i >> 3, i & 7, c]);
    });
  });
  return plan;
}

// In-memory A+ that answers like the firmware does. Used by the demo and by test.mjs.
export class FakeAPlus {
  constructor({ custom = false } = {}) {
    this.custom = custom;
    this.values = new Map(); // custom settings by "channel,id,index bytes", as the firmware keys them
    if (custom) { // v24 defaults (keymap.c, aplus_dynamic.c, ploopy_via.h)
      const set = (key, ...b) => this.values.set(key, b);
      set('0,1', 0); // active DPI preset
      set('0,28', 1); // drag scroll ends on click
      set('0,41', 1); // Sniper A DPI (x100)
      set('0,88', 3, 132); // 900 ms app switching delay
      set('0,120', 0); // right-hand mode
      set('0,121', 4); // LED brightness
      set('0,122', 0); // smooth scroll auto
      set('0,123', 2); set('0,124', 1); // div_v=2, div_h=1
      set('0,125', 0, 240); set('0,126', 0, 240); // lowres_tick=240, key_tick=240
      set('0,127', 0); set('0,128', 0); // invert_l/r
      set('0,130', 24);
      set('0,162', 0);
      set('0,166', 0); // Host OS auto
      set('0,167', 60); // cruise scroll stops after 60 s
      set('0,170', 40); // combo window
      set('0,172', 0); set('0,173', 0); // circle to scroll, practice mode
      this.practice = { counts: BALL_GESTURES.map(() => 0), last: 255, since: Date.now(), at: 0 };
      this.chordUse = { since: 0, uses: Array(HC_COUNT).fill(0), changed: Array(HC_COUNT).fill(false) };
      for (const slot of [0,1]) motionPresets.Linear.forEach((n,i) => set(`0,163,${slot},${i}`, n));
      set('0,131', 0); // drag_lines
      set('0,132', 0); // orientation 0°
      set('0,133', 30); // drag scroll idle exit 30 s
      set('0,139', 45); // macOS discrete scroll pace (ms)
      set('0,144', 0x1F); // 5 LED action flags
      set('0,145', 1); // hc_mirror
      set('0,153', 6); set('0,154', 0, 0); set('0,155', 0, 0); set('0,156', 0, 40); // hc_move_thresh = 6, hc_unblock_ms = 0, hc_hold_term = 0 ms, ball_thresh = 40
      set('0,157', 0); set('0,158', 0); set('0,159', 0, 200); set('0,160', 7, 208); set('0,161', 10); // ball_rate_min=0, max=0, speed_low=200, speed_high=2000, curve=10
      set('0,152,0', 1); // BL defaults to Smart
      for (let c = 1; c < HOST_COUNT; c++) set(`0,152,${c}`, 2); // others default to Deferred
      for (let i = 0; i < HC_COUNT; i++) {
        set(`0,151,${i},0`, HC_UNUSED);
        set(`0,151,${i},4`, 0);
      }
      for (let i = 0; i < TD_COUNT; i++) set(`0,140,${i},4`, 0, 200);
      [[180, 220], [240, 250], [135, 240], [220, 240], [85, 240], [30, 250], [195, 240], [0, 255]]
        .forEach(([h, s], i) => set(`0,143,${i}`, h, s)); // stock colours (aplus_dynamic.c dyn_defaults)
      [6, 9, 12, 16, 24].forEach((d, i) => set(`0,31,${i}`, d)); // DPI presets x100
      set('0,23', 32); set('0,24', 32); set('0,22', 1); // dragscroll divisors & invert_v
    }
    this.keymap = this.defaults();
    this.macro = new Uint8Array(custom ? 2569 : 3907); // matches v24 ELF nvm_dynamic_keymap_macro_size (0x0A09)
    this.pressed = 0;
  }
  defaults() {
    if (this.custom) {
      return [[0xD1, 0xD4, 0xD5, 0x5700, 0xD2, 0xD3, 0xA8, 0x7E00, 0xD9, 0xDA, 0xDB, 0xDC, 0, 0, 0, 0]];
    }
    return [
      [0xD1, 0xD4, 0xD5, 0x7E45, 0xD2, 0xD3, 0x7E44, 0x5262],
      [0xD3, 0xD2, 0x7E45, 0xD4, 0xD5, 0xD1, 0x5262, 0x7E44],
      [0x7E40, 0x7E47, 0x7E46, 0x7E41, 0x7E42, 0x7E43, 0x5262, 0x5262],
      ...Array.from({ length: 5 }, () => Array(8).fill(1)),
    ];
  }
  // Index bytes after the value id: tap dance / hold-chord fields [slot, field], host / colour / DPI [slot].
  static indexBytes(id) { return id === 140 || id === 151 || id === 163 || id === 169 || id === 171 ? 2 : id === 143 || id === 152 || id === 31 ? 1 : 0; }
  // keymap byte n (as in 0x12/0x13): which layer, key index and half of the code
  at(n) { const per = this.keymap[0].length * 2; return [this.keymap[n / per | 0], n % per >> 1, !(n & 1)]; }
  async cmd(req) {
    const r = new Uint8Array(32); r.set(req);
    const [id, a, b, c] = req;
    switch (id) {
      case 0x01: r[1] = 0; r[2] = 13; break;
      case 0x02: if (a === 3) { r[2] = 0; r[3] = this.pressed; } break;
      case 0x04: r[4] = this.keymap[a][b * 8 + c] >> 8; r[5] = this.keymap[a][b * 8 + c] & 0xFF; break;
      case 0x05: this.keymap[a][b * 8 + c] = req[4] << 8 | req[5]; break;
      case 0x06: this.keymap = this.defaults(); break;
      case 0x0B: if (!this.custom) r[0] = 0xFF; break; // stock QMK has no bootloader command; custom firmware replies, then jumps
      case 0x0C: r[1] = 16; break;
      case 0x0D: r[1] = this.macro.length >> 8; r[2] = this.macro.length & 0xFF; break;
      case 0x0E: r.set(this.macro.slice(a << 8 | b, (a << 8 | b) + c), 4); break;
      case 0x0F: this.macro.set(req.slice(4, 4 + c), a << 8 | b); break;
      case 0x10: this.macro.fill(0); break;
      case 0x11: r[1] = this.custom ? 1 : LAYERS; break;
      case 0x12: for (let k = 0; k < c; k++) { const [l, i, hi] = this.at((a << 8 | b) + k); r[4 + k] = hi ? l[i] >> 8 : l[i] & 0xFF; } break;
      case 0x13: for (let k = 0; k < c; k++) { const [l, i, hi] = this.at((a << 8 | b) + k); l[i] = hi ? req[4 + k] << 8 | l[i] & 0xFF : l[i] & 0xFF00 | req[4 + k]; } break;
      case 0x07: case 0x08: case 0x09: {
        if (!this.custom) { r[0] = 0xFF; break; }
        if (a === 0 && b === 164) {
          if (id === 7) {
            this.trial = null;
            if (c === 1) this.trial = {end:Date.now()+60000, profile:req.slice(5,19)};
            if (c === 2) {
              this.values.set('0,162',[req[4]]);
              req.slice(5,19).forEach((n,i) => this.values.set(`0,163,${req[4]},${i}`,[n]));
            }
          } else if (id === 8) {
            if (this.trial?.end <= Date.now()) this.trial = null;
            const slot = this.values.get('0,162')[0];
            r.set([+!!this.trial,this.trial ? Math.ceil((this.trial.end-Date.now())/1000) : 0,slot,
              ...(this.trial?.profile ?? motionFields.map((_,i) => this.values.get(`0,163,${slot},${i}`)[0]))],3);
          }
          break;
        }
        if (a === 0 && b === 165) {
          if (id === 7) this.sampling = c;
          if (id === 8) r[3] = this.sampling || 0;
          break;
        }
        if (a === 0 && b === 168) {
          const cu = this.chordUse;
          if (id === 7 && (c === 0 || (c === 1 && !cu.since))) {
            if (!c) { cu.uses.fill(0); cu.changed.fill(false); }
            cu.since = (req[4] << 24 | req[5] << 16 | req[6] << 8 | req[7]) >>> 0;
          }
          if (id === 8 && c === 255) r.set(u32(cu.since), 4);
          else if (id === 8) for (let k = 0; k < 12 && c + k < HC_COUNT; k++) {
            r[4 + 2 * k] = cu.uses[c + k] >> 8; r[5 + 2 * k] = cu.uses[c + k] & 255;
            if (cu.changed[c + k]) r[28 + (k >> 3)] |= 1 << (k & 7);
          }
          break;
        }
        if (a === 0 && b === 174) {
          const p = this.practice, s = ms => Math.floor((Date.now() - ms) / 1000);
          if (id === 7) Object.assign(p, { counts: BALL_GESTURES.map(() => 0), last: 255, since: Date.now() });
          if (id === 8) r.set([...p.counts.flatMap(n => [n >> 8, n & 255]), p.last, ...u32(s(p.since)), ...u32(p.last < 255 ? s(p.at) : 0)], 3);
          break;
        }
        const n = FakeAPlus.indexBytes(b), key = [...req.slice(1, 3 + n)].join(','); // [channel, id, ...index bytes]
        if (id === 0x08 && a === 0 && b === 232) { r[3] = 0; r[4] = 24; break; }
        if (id === 0x07 && b === 151) { // an edited chord starts counting from zero
          const w = req[4] === 1 || req[4] === 3 ? 2 : 1, old = this.values.get(key) ?? [0, 0];
          if ([...req.slice(5, 5 + w)].some((x, i) => x !== old[i])) { this.chordUse.uses[c] = 0; this.chordUse.changed[c] = true; }
        }
        if (id === 0x07 && b === 173 && c && !this.values.get(key)[0]) await this.cmd([7, 0, 174]); // practice starts from zero
        if (id === 0x07) this.values.set(key, [...req.slice(3 + n)]);
        if (id === 0x08 && b === 145 && this.values.get('0,130')[0] >= 24) { r[3] = 1; break; } // always mirrored
        if (id === 0x08) r.set(this.values.get(key) ?? [], 3 + n); // get: value follows the index bytes
        break;
      }
      default: r[0] = 0xFF;
    }
    return r;
  }
}

// v17. Byte order matches aplus_motion.c. Only 162 and 163 participate in
// backups. A complete preview or commit fits in a single 32-byte HID report.
export const motionFields = [
  ['fine', 'Precision', 5, 60], ['cruise', 'Cruise', 5, 60], ['flick', 'Flick', 5, 60],
  ['slow', 'Cruise starts', 2, 100], ['fast', 'Full flick', 5, 200],
  ['stability', 'Stability', 0, 100], ['radius', 'Jitter radius', 1, 8], ['window', 'Speed window', 4, 40],
  ['axis', 'Adaptive axis lock', 0, 95], ['reverse', 'Ball reversal guard', 0, 12],
  ['ballBoost', 'Ball acceleration', 0, 150], ['knobBoost', 'Knob acceleration', 0, 150],
  ['ballSpeed', 'Ball speed', 25, 200], ['knobSpeed', 'Knob speed', 25, 200],
];
export const motionPresets = {
  'Steady PIP': [11,20,33,16,30,65,2,16,65,2,35,20,90,100],
  Productivity: [16,20,44,16,30,30,2,12,50,1,65,45,100,100],
  FPS: [17,17,17,16,30,0,1,8,0,0,0,0,100,100],
  Linear: [20,20,20,16,30,0,2,16,0,0,0,0,100,100],
};
export const motionId = (slot, field) => 'id_ap_motion' + slot + '_' + motionFields[field][0];
export const motionFrom = (vals, slot) => motionFields.map((_, i) => vals.get(motionId(slot, i)));
export const validMotion = a => a?.length === motionFields.length && motionFields.every(([, , lo, hi], i) =>
  Number.isInteger(a[i]) && a[i] >= lo && a[i] <= hi);
export function motionGain(p, speed) {
  const lo = p[3]*25, hi = Math.max(p[4]*100, lo*2);
  const ramp = (a, b) => {
    const t = Math.min(1024, Math.max(0, Math.floor((speed-a)*1024/(b-a))));
    return Math.floor(t*t*(3072-2*t)/1048576);
  };
  return Math.floor((p[0]*1024 + (p[1]-p[0])*ramp(Math.floor(lo/2),lo) +
    (p[2]-p[1])*ramp(hi*.6,hi))/20)/1024;
}
export async function motionStatus(dev) {
  const r = await check(dev,[8,0,164]);
  const profile = Array.from(r.slice(6,6+motionFields.length));
  if (r[2] !== 164 || !validMotion(profile) || r[5] > 1) throw Error('Motion readback failed. Reconnect the A+ running v17.');
  return {preview:!!r[3], seconds:r[4], active:r[5], profile};
}
export async function setMotion(dev, mode, slot = 0, profile = []) {
  if (![0,1,2].includes(mode) || ![0,1].includes(slot) || (mode && !validMotion(profile))) throw Error('Invalid motion profile.');
  await check(dev,[7,0,164,mode,slot,...profile]);
  const state = await motionStatus(dev);
  if (state.preview !== (mode === 1) || (mode === 2 && state.active !== slot) ||
      (mode && profile.some((n,i) => n !== state.profile[i]))) throw Error('Profile verification failed. Reconnect and check the active grip.');
  return state;
}
export async function sampleMotion(dev, start) {
  if (start != null) return check(dev,[7,0,165,+start]);
  const r = await check(dev,[8,0,165]);
  if (!r[3]) throw Error('Measurement expired. Start again.');
  const view = new DataView(Uint8Array.from(r).buffer);
  return {travel:view.getUint32(4), peak:view.getUint32(8), radius:view.getUint32(12)};
}

// Suggest small changes from measurements only. Flat presets stay flat.
export function tuneMotion(base, {rest, aim, rolls, scroll = {}}) {
  const p = base.slice(), notes = [];
  const flat = base[0] === base[1] && base[1] === base[2] && !base[5];
  if (!flat && rest) {
    const jitter = Math.max(0, rest.travel - rest.radius);
    p[5] = Math.round(Math.min(90, Math.max(0, base[5]*.6 + Math.min(40,jitter*2))));
    p[6] = Math.min(6,Math.max(1,Math.ceil(rest.radius/2)));
    notes.push('Resting movement set stability to ' + p[5] + '%.');
  }
  if (aim) {
    const adjust = aim.overshoot > .12 || aim.slips/aim.count >= .2 || aim.accuracy < .9 ? -1 :
      aim.ms > 900 && aim.overshoot < .04 ? 1 : 0;
    p[0] = Math.max(5,Math.min(60,p[0]+adjust));
    if (flat) p[2] = p[1] = p[0];
    if (adjust) notes.push((flat ? 'Constant gain' : 'Precision gain') + (adjust < 0 ? ' reduced to limit corrections.' : ' raised for slow, accurate hits.'));
  }
  if (!flat && rolls?.slow && rolls.fast > rolls.slow) {
    p[3] = Math.max(2,Math.min(100,Math.round(rolls.slow/25)));
    p[4] = Math.max(5,Math.ceil(p[3]/2),Math.min(200,Math.round(rolls.fast/100)));
    notes.push('Rolls set the speed transitions to ' + p[3]*25 + ' and ' + p[4]*100 + ' counts/s.');
  }
  for (const [key, index] of [['ball',12],['knob',13]]) {
    const run = scroll[key];
    if (!run) continue;
    if (run.reversals || run.error < -18) {
      p[index] = Math.max(25,p[index]-10);
      if (key === 'ball') p[9] = Math.min(12,p[9]+1);
      notes.push((key === 'ball' ? 'Ball' : 'Knob') + ' speed reduced after passing the stop line.');
    }
    if (key === 'ball' && run.side > 5) {
      p[8] = Math.min(95,Math.max(50,p[8]+10));
      notes.push('Side travel increased the adaptive axis lock.');
    }
  }
  return {profile:p, notes};
}
