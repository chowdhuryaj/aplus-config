// A+ config: keycode tables, name <-> code, macro text <-> bytes, VIA protocol calls.
// No DOM here, so test.mjs can run it in node. Keycode values are QMK's (VIA protocol 12+).

export const VID = 0x5043, PID = 0x81DB, LAYERS = 8, COLS = 8, CUSTOM_ROWS = 4;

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

// Stock: layer 1 is the left-hand layout (Hand toggle turns it on). Custom: left-hand mode mirrors every layer, layer 1 is free.
export const layerNames = custom => [custom ? 'Base' : 'Right-hand', custom ? 'Layer 1' : 'Left-hand', 'Control', 'Layer 3', 'Layer 4', 'Layer 5', 'Layer 6', 'Layer 7'];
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

// One-click flick sets (custom firmware): matrix row 1, columns in this order. Unlisted directions get KC_NO.
export const FLICK_DIRS = ['E', 'SE', 'S', 'SW', 'W', 'NW', 'N', 'NE'];
export const FLICK_PRESETS = {
  '4-way arrows': { N: 'KC_UP', S: 'KC_DOWN', W: 'KC_LEFT', E: 'KC_RGHT' },
  'Zoom (Auto OS)': { N: 'OS_ZOOM_IN', S: 'OS_ZOOM_OUT', W: 'OS_ZOOM_RST' },
  'App switch (OS)': { W: 'OS_APP_PREV', E: 'OS_APP_NEXT' },
  'Browser (Windows)': { W: 'A(KC_LEFT)', E: 'A(KC_RGHT)', N: 'C(KC_T)', S: 'C(KC_W)' }, // back, forward, new tab, close tab
  'Media': { N: 'KC_VOLU', S: 'KC_VOLD', W: 'KC_MPRV', E: 'KC_MNXT' },
};
export const flickPreset = name => FLICK_DIRS.map(d => parseKeycode(FLICK_PRESETS[name][d] ?? 'KC_NO'));

let byCode, byName;
export const TD_COUNT = 16, COMBO_COUNT = 16, COMBO_GLOBAL = 255;
export const HC_COUNT = 24, HOST_COUNT = 8, COLOUR_COUNT = 16, HC_UNUSED = 255;
export const HC_MODES = [
  { id: 1, name: 'Smart', label: 'Smart (Move-Unblock)', tip: 'Buffers click briefly; unblocks on ball roll (staying armed for mid-drag chords) or skips click if a chord fires.' },
  { id: 0, name: 'Live', label: 'Live (Pass-Through)', tip: 'Sends press immediately (0 ms lag). Best for rapid clicking/dragging; stays armed for mid-drag chords.' },
  { id: 2, name: 'Deferred', label: 'Deferred (Tap-on-Release)', tip: 'Holds press until release; skips click if a chord or ball action fires. Blocks dragging on this button.' },
];
export const HC_BALL_ACTIONS = [[0, 'Normal cursor'], [1, 'Drag scroll'], [2, 'Flick gestures']];
export const HC_KNOB_NAMES = ['Knob L ↑', 'Knob L ↓', 'Knob R ↑', 'Knob R ↓'];
export const packHostCfg = ({ mode = 0, liveRelease = false, ballAction = 0 } = {}) =>
  (mode & 3) | (liveRelease ? 4 : 0) | ((ballAction & 3) << 3);
export const unpackHostCfg = v => ({
  mode: (v & 3) === 3 ? 0 : (v & 3),
  liveRelease: !!(v & 4),
  ballAction: ((v >> 3) & 3) === 3 ? 0 : ((v >> 3) & 3),
});
// Left-hand mirror of row 0 (keymap.c hand_swap_config) and knob dirs (bits 8..11). An involution.
export const mirrorCol = c => [5, 4, 3, 2, 1, 0, 7, 6][c];
export const mirrorMask = m => [0, 1, 2, 3, 4, 5, 6, 7].reduce((out, c) => m >> c & 1 ? out | 1 << mirrorCol(c) : out, 0);
export const mirrorTriggerMask = m => mirrorMask(m & 0xFF) | [0, 1, 2, 3].reduce((out, k) => m >> (8 + k) & 1 ? out | 1 << (8 + (k ^ 2)) : out, 0);

// Tap dance slot bookkeeping. `vals` is a Map or plain object of setting values by id.
export const TD_FIELD_KEYS = ['tap', 'hold', 'dtap', 'taphold'];
export const tdIndex = code => code >= 0x5701 && code <= 0x5700 + TD_COUNT ? code - 0x5701 : -1;
// OS-aware keys: OS_DESK_NEXT/PREV (0x7E1E/F) and the keymap's OS_* user keycodes.
export const OS_USER_FIRST = 0x7E40, OS_USER_LAST = 0x7E5D;
export const isOsKeycode = code => code === 0x7E1E || code === 0x7E1F || (code >= OS_USER_FIRST && code <= OS_USER_LAST);
// Match td_event in aplus_dynamic.c. TD(0) resolves directly to drag scroll.
// Retired Ploopy slots, transparent keys and nested configurable dances have no action.
export function tdSupports(code, version = 10) {
  if (!Number.isInteger(code) || code < 2 || code > 0xFFFF) return false;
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
    for (let j = 0; j < COMBO_COUNT; j++) if (get(`id_ap_combo${j}_out`) === code) n++;
    for (let j = 0; j < HC_COUNT; j++) if (get(`id_ap_hc${j}_out`) === code) n++;
  }
  return n;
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
    ? [...entries('OS', [...own.filter(isOs), ...OS_KEYS]), ...entries('Ploopy', [...own.filter(k => !isOs(k)), DRAG_TD_KEY, SCROLL_MODE_KEY, ...tds])]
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

export function macroToBytes(text) {
  const out = [];
  for (let i = 0; i < text.length; i++) {
    const ch = text[i];
    if ((ch === '{' || ch === '}') && text[i + 1] === ch) { out.push(ch.charCodeAt(0)); i++; continue; }
    if (ch === '{') {
      const end = text.indexOf('}', i);
      if (end < 0) throw new Error('Missing }');
      const body = text.slice(i + 1, end).trim();
      i = end;
      if (/^\d+$/.test(body)) { out.push(PRE, DELAY, ...[...body].map(c => c.charCodeAt(0)), 0x7C); continue; }
      const keys = args(body);
      if (keys.length === 1 && /^[+-]/.test(keys[0])) {
        out.push(PRE, keys[0][0] === '+' ? DOWN : UP, macroKey(keys[0].slice(1)));
        continue;
      }
      const codes = keys.map(macroKey);
      if (codes.length === 1) { out.push(PRE, TAP, codes[0]); continue; }
      codes.forEach(c => out.push(PRE, DOWN, c));
      [...codes].reverse().forEach(c => out.push(PRE, UP, c));
      continue;
    }
    const c = ch.charCodeAt(0);
    if ((c < 0x20 || c > 0x7E) && ch !== '\n' && ch !== '\t') throw new Error(`Can't type "${ch}" in a macro`);
    out.push(c);
  }
  return out;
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

// rows omitted: detect custom firmware (4 rows in v6+, 3 rows in v1-v5) vs stock (1 row). keymap[layer] is flat, index row*8+col.
export async function readDevice(dev, rows) {
  const p = await check(dev, [0x01]);
  const protocol = p[1] << 8 | p[2];
  const custom = rows ? rows > 1 : !!(await detectCustom(dev));
  if (rows == null) rows = custom ? ((await detectVersion(dev)) >= 6 ? CUSTOM_ROWS : 3) : 1;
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

// Last ball stroke from the firmware (value 138): seq counts strokes, dir 0-7 = E..NE or 255 when too short.
export async function readGesture(dev) {
  const r = await check(dev, [0x08, 0, 138]);
  return { seq: r[3], dir: r[4], dist: r[5] | r[6] << 8, armed: !!(r[7] & 1), fourWay: !!(r[7] & 2), primary: !!(r[7] & 4) };
}

// ---- Full backup: keymap, macros and every custom setting in one JSON file ----
export const BACKUP_FORMAT = 'aplus-config-backup', BACKUP_VERSION = 1;
// Rows that only report (versions, features, plodah's usevia.app dummies) are never saved or written.
export const isInfoOnly = it => /info only/i.test(it.label) || /^id_(dummy|feature_\w*|firmware_version|config_size|mcu_type|sensor_type|turbo_fire_keycode_count|ap_version|ap_gesture_test)$/.test(it.content[0]);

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

// v8 and earlier used separate drag actions and a second app switcher.
const legacyNames = new Map([['Ploopy Drag Scroll', 0x7E01], ['Better DragSc Moment', 0x7E02], ['Better DragSc Toggle', 0x7E03],
  ['Task Switch Next', 0x7E05], ['Task Switch Prev', 0x7E06]]);
const migrateAction = c => c >= 0x7E01 && c <= 0x7E03 ? 0x5700
  : c === 0x7E05 || c === 0x7E06 ? c + 0x40 : c >= 0x7E10 && c <= 0x7E1A ? null : c;

// Saved settings -> [item, value] writes for this definition, skipping unchanged, unknown and version-gated ids (plan.skipped).
// Ids with several items (value width set by another setting) go last, through the item that shows once the rest is set.
export function settingsPlan(menus, saved, vals) {
  const hasVer = vals instanceof Map ? vals.has('id_ap_version') : 'id_ap_version' in vals;
  const items = menuEntries(menus)
    .filter(({ it, showIf: cond }) => !isInfoOnly(it) && (!hasVer || !/id_ap_version/.test(cond) || showIf(cond, vals)))
    .map(({ it }) => it), plan = [];
  const of = id => items.filter(it => it.content[0] === id);
  saved = { ...saved };
  for (const id of Object.keys(saved)) {
    if (of(id)[0]?.type === 'keycode') saved[id] = migrateAction(saved[id]);
  }
  const known = Object.keys(saved).filter(id => of(id).length && saved[id] != null);
  plan.skipped = Object.keys(saved).length - known.length;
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
// Skipped, counted in plan.skipped: names this firmware does not know (PKC_* on custom, AP_*/OS_* on stock), and
// custom user codes (0x7E00-0x7EFF) and tap dances (0x57xx) across firmware kinds, since they mean different things there.
export function restorePlan(b, rows, layers) {
  const plan = []; plan.skipped = 0;
  const code = k => {
    if (typeof k === 'number') return k;
    if (rows > 1 && legacyNames.has(k)) return legacyNames.get(k);
    try { return parseKeycode(k); } catch { return null; }
  };
  const flat = b.codes ?? b.layers.map(l => l.map(code));
  flat.slice(0, layers).forEach((l, li) => l.slice(0, rows * COLS).forEach((c, i) => {
    const foreign = b.custom !== undefined && b.custom !== (rows > 1) && (c >= 0x7E00 && c < 0x7F00 || c >= 0x5700 && c < 0x5800);
    if (rows > 1) c = migrateAction(c);
    if (c == null || foreign) return plan.skipped++;
    plan.push([li, i >> 3, i & 7, c]);
  }));
  return plan;
}

// In-memory A+ that answers like the firmware does. Used by the demo and by test.mjs.
export class FakeAPlus {
  constructor({ custom = false } = {}) {
    this.custom = custom;
    this.values = new Map(); // custom settings by "channel,id,index bytes", as the firmware keys them
    if (custom) { // what the firmware reports and its defaults (keymap.c, aplus_dynamic.c, plodah's ploopy_via.h)
      const set = (key, ...b) => this.values.set(key, b);
      set('0,0', 3); // plodah menus version
      set('0,28', 1); // drag scroll ends on click (config.h BETTER_DRAGSCROLL_END_ON_KEYPRESS)
      set('0,88', 3, 132); // 900 ms app switching delay
      set('0,130', 10); // A+ firmware version
      set('0,132', 0); // orientation 0° (keymap.c eeconfig_init_aplus)
      set('0,133', 30); set('0,134', 15); set('0,135', 0); // drag scroll idle exit 30 s, armed flick 1.5 s, 8-way (ap_upgrade)
      set('0,136', 0); // layer idle exit off
      set('0,144', 0x3F); set('0,145', 1); set('0,146', 0, 200); set('0,147', 0, 120); set('0,148', 0); // lights, mirror, tap-hold
      set('0,153', 6); set('0,154', 0, 0); // hc_move_thresh = 6, hc_unblock_ms = 0
      set('0,152,0', 1); // BL defaults to Smart
      for (let c = 1; c < HOST_COUNT; c++) set(`0,152,${c}`, 2); // others default to Deferred
      for (let i = 0; i < HC_COUNT; i++) { set(`0,151,${i},0`, HC_UNUSED); set(`0,151,${i},2`, COMBO_GLOBAL); }
      set('0,138', 0, 255, 0, 0, 0); // gesture tester: no stroke yet
      set('0,139', 45); // macOS discrete scroll pace (ms)
      [235, 236, 237, 238, 239, 240, 242, 243, 244, 245, 246].forEach(id => set('0,' + id, 1)); // every feature built in
      set('0,250', 1); set('0,251', 2); // PMW3360, RP2040
      set('0,121', 4); set('0,123', 2); set('0,124', 1); set('0,125', 240 >> 8, 240 & 0xFF); set('0,126', 0, 240); set('0,129', 0, 40);
      set('0,142', 0, 50);
      for (let i = 0; i < TD_COUNT; i++) set(`0,140,${i},4`, 0, 200);
      for (let i = 0; i < COMBO_COUNT; i++) set(`0,141,${i},1`, COMBO_GLOBAL);
      [[180, 220], [66, 240], [0, 255], [128, 255], [128, 255], [128, 255], [128, 255], [128, 255], [10, 250], [240, 250],
        [135, 240], [220, 240], [85, 240], [30, 250], [195, 240], [0, 255]]
        .forEach(([h, s], i) => set(`0,143,${i}`, h, s)); // stock colours (aplus_dynamic.c dyn_defaults)
      [6, 9, 12, 16, 24].forEach((d, i) => set(`0,31,${i}`, d)); // DPI presets x100
    }
    this.keymap = this.defaults();
    this.macro = new Uint8Array(custom ? 2883 : 3907);
    this.pressed = 0;
  }
  // Demo stroke for the gesture tester, as the firmware records it (keymap.c flick_record).
  flick(dir, dist, armed = false, fourWay = false, primary = false) {
    const seq = (this.values.get('0,138')?.[0] ?? 0) + 1 & 0xFF;
    this.values.set('0,138', [seq, dir, dist & 0xFF, dist >> 8 & 0xFF, +armed | +fourWay << 1 | +primary << 2]);
  }
  // Layer 1 is the left-hand copy on stock only. Custom firmware mirrors every layer itself, so its layer 1 is transparent.
  defaults() {
    const km = [
      this.custom ? [0xD1, 0xD4, 0xD5, 0x5700, 0xD2, 0xD3, 0x7E1B, 0x5262] : [0xD1, 0xD4, 0xD5, 0x7E45, 0xD2, 0xD3, 0x7E44, 0x5262],
      this.custom ? Array(8).fill(1) : [0xD3, 0xD2, 0x7E45, 0xD4, 0xD5, 0xD1, 0x5262, 0x7E44],
      this.custom ? [0x7E1C, 0x7E00, 0x7E1D, 0x7E08, 0xAE, 0x5700, 0x5262, 0x5262] // AP_HAND, KB_DPI_CONFIG, AP_LED, P_SNTGA, KC_MPLY, P_DRGTD
        : [0x7E40, 0x7E47, 0x7E46, 0x7E41, 0x7E42, 0x7E43, 0x5262, 0x5262],
      ...Array.from({ length: 5 }, () => Array(8).fill(1)),
    ];
    const pri = Array(8).fill(0); // row 3: primary ball gestures (KC_NO by default)
    return !this.custom ? km : km.map((l, i) => [...l,
      ...(i === 0 ? [0x7E1E, 0x7E41, 0x7E40, 0x7E42, 0x7E1F, 0x7E43, 0x00AE, 0x7E44, 0xD9, 0xDA, 0xDB, 0xDC, 0, 0, 0, 0]
        : i === 2 ? [...Array(8).fill(1), 0xAA, 0xA9, 0xAA, 0xA9, 0, 0, 0, 0] : Array(16).fill(1)), ...pri]); // control layer knobs: volume
  }
  // Index bytes after the value id: tap dance / combo / hold-chord fields [slot, field], host / colour / DPI [slot].
  static indexBytes(id) { return id === 140 || id === 141 || id === 151 ? 2 : id === 143 || id === 152 || id === 31 ? 1 : 0; }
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
      case 0x11: r[1] = 8; break;
      case 0x12: for (let k = 0; k < c; k++) { const [l, i, hi] = this.at((a << 8 | b) + k); r[4 + k] = hi ? l[i] >> 8 : l[i] & 0xFF; } break;
      case 0x13: for (let k = 0; k < c; k++) { const [l, i, hi] = this.at((a << 8 | b) + k); l[i] = hi ? req[4 + k] << 8 | l[i] & 0xFF : l[i] & 0xFF00 | req[4 + k]; } break;
      case 0x07: case 0x08: case 0x09: {
        if (!this.custom) { r[0] = 0xFF; break; }
        const n = FakeAPlus.indexBytes(b), key = [...req.slice(1, 3 + n)].join(','); // [channel, id, ...index bytes]
        if (id === 0x08 && a === 0 && b === 232) { r[3] = 0; r[4] = 120; break; }
        if (id === 0x07) this.values.set(key, [...req.slice(3 + n)]);
        if (id === 0x08) r.set(this.values.get(key) ?? [], 3 + n); // get: value follows the index bytes
        break;
      }
      default: r[0] = 0xFF;
    }
    return r;
  }
}
