// node test.mjs : checks keycode names, macro bytes, v19 menus, repeat curves, migration, and protocol round trip against FakeAPlus.
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import * as v from './via.js';

for (const code of [0xD2, 0xD3, 0xD4, 0xD5]) {
  assert.equal(v.workstationDrag(19, code), true);
  assert.equal(v.rightClickOnRelease(19, code), code === 0xD2);
  assert.equal(v.rightClickOnRelease(18, code), false);
  assert.equal(v.workstationDrag(18, code), true);
  assert.equal(v.workstationDrag(17, code), false);
  assert.equal(v.workstationDrag(18, 0x5703, (i, f) => i === 2 && f === 'tap' ? code : 0), true);
}
assert.equal(v.rightClickOnRelease(19, 0x5703), false);
for (const code of [0xD1, 0xD6, 0x5700]) assert.equal(v.workstationDrag(18, code), false);
assert.equal(v.workstationDrag(18, 0x5704, (_, f) => f === 'hold' ? 4 : 0xD4), false);

// The editor also reserves left click. Keep firmware drag behavior separate.
for (const code of [0xD1, 0xD2, 0xD3, 0xD4, 0xD5]) {
  assert.equal(v.heldMouseButton(code), code);
  assert.equal(v.heldMouseButton(0x5703, (i, f) => i === 2 && f === 'tap' ? code : 0), code);
  assert.equal(v.heldMouseButton(0x5701, (_, f) => f === 'hold' ? code : 4), code);
}
assert.equal(v.heldMouseButton(0x5701, (_, f) => f === 'hold' ? 4 : 0xD1), 0);
for (const code of [0xD0, 0xD6, 0x5700, undefined]) assert.equal(v.heldMouseButton(code), 0);

const def = JSON.parse(await fs.readFile(new URL('./firmware/aplus-viam.json', import.meta.url), 'utf8'));
const html = await fs.readFile(new URL('./index.html', import.meta.url), 'utf8');
const keymapC = await fs.readFile(new URL('./firmware/keyboards/ploopyco/aplus_viam/keymaps/viam/keymap.c', import.meta.url), 'utf8');

const round = s => v.nameOf(v.parseKeycode(s));
for (const [s, code] of [['KC_A', 4], ['a', 4], ['LEFT', 0x50], ['MS_LEFT', 0xCF], ['MS_BTN1', 0xD1], ['_______', 1],
  ['LCTL(KC_C)', 0x0106], ['C(KC_V)', 0x0119], ['LCTL(LSFT(KC_C))', 0x0306], ['RCTL(RSFT(KC_C))', 0x1306], ['LCG(KC_RIGHT)', 0x094F],
  ['MO(2)', 0x5222], ['TG(2)', 0x5262], ['LT(1,KC_A)', 0x4104], ['MT(MOD_LSFT|MOD_LCTL,KC_A)', 0x2304],
  ['OSM(MOD_LSFT)', 0x52A2], ['M3', 0x7703], ['PKC_GESTURE', 0x7E44], ['0x7E45', 0x7E45], ['QK_BOOT', 0x7C00]])
  assert.equal(v.parseKeycode(s), code, s);
for (const s of ['LCTL(LSFT(KC_C))', 'MT(MOD_LCTL|MOD_LSFT,KC_A)', 'LT(1,KC_A)', 'TG(2)', 'M3', 'PKC_DRAG_SCROLL', 'MS_LEFT'])
  assert.equal(round(round(s)), round(s), s);
assert.equal(v.labelOf(0x0306), 'Ctrl+Shift+C');
assert.equal(v.labelOf(0x5262), 'Toggle L2');
assert.throws(() => v.parseKeycode('LT(1,LCTL(KC_A))'));
assert.throws(() => v.parseKeycode('NOPE'));
assert.equal(v.withMods(6, 1, false), 0x0106);
assert.equal(v.withMods(4, 2, true), 0x2204);

const m = 'hi{KC_LCTL,KC_C}{250}{+KC_LSFT}x{-KC_LSFT}{KC_ENT}';
assert.deepEqual(v.macroToBytes('a{KC_B}{12}'), [0x61, 1, 1, 5, 1, 4, 0x31, 0x32, 0x7C]);
assert.equal(v.bytesToMacro(v.macroToBytes('{KC_LCTL,KC_C}')), '{+KC_LCTL}{+KC_C}{-KC_C}{-KC_LCTL}');
assert.equal(v.bytesToMacro(v.macroToBytes(m)).replace(/\{\+KC_LCTL\}\{\+KC_C\}\{-KC_C\}\{-KC_LCTL\}/, '{KC_LCTL,KC_C}'), m);
assert.throws(() => v.macroToBytes('{MO(1)}'));
assert.throws(() => v.macroToBytes('{KC_A'));

// Recorded and hand-written actions share the same lossless editor and wire format.
for (const source of [m, '{{a}}\n\t{0005}{KC_F24}{MS_BTN1}', '{+KC_A}{-KC_A}',
  '{+KC_LCTL}{KC_LSFT,KC_Z}{KC_1}{-KC_LCTL}', '{+KC_A}{+KC_B}{-KC_A}{-KC_B}',
  '{KC_LGUI,KC_LALT,KC_F12}{KC_RGUI,KC_TAB}', '{0xFE}{{{KC_MUTE}}}']) {
  const bytes = v.macroToBytes(source);
  const rebuilt = v.macroText(v.macroSteps(v.bytesToMacro(bytes)));
  assert.deepEqual(v.macroToBytes(rebuilt), bytes, source);
}
assert.deepEqual(v.macroSteps('{+KC_LGUI}{+KC_C}{-KC_C}{-KC_LGUI}'), [{ kind: 'key', codes: [227, 6] }]);
assert.equal(v.macroSteps('{+KC_A}{-KC_A}').length, 2);
assert.throws(() => v.macroText([{ kind: 'wait', ms: '' }]));
assert.throws(() => v.macroToBytes('é'));
const take = new v.MacroRecording('pauses');
take.add(v.recordedKey({ code: 'ShiftLeft', shiftKey: true }), 0);
take.add(v.recordedKey({ code: 'KeyH', key: 'H', shiftKey: true }), 300);
take.add(v.recordedKey({ code: 'KeyH', key: 'H', repeat: true }), 320);
take.add(v.recordedKey({ code: 'BracketLeft', key: '{', shiftKey: true }), 549);
take.add(v.recordedKey({ code: 'KeyV', key: 'v', metaKey: true }), 803);
take.add(v.recordedKey({ code: 'ArrowRight', ctrlKey: true, shiftKey: true }, false, new Set([0])), 1129);
take.add(v.recordedKey({ code: 'Numpad2', key: '2' }), 12000);
take.add(v.recordedChord({ altKey: true }, 0xd1, new Set()), 12001);
const recorded = 'H{{{250}{KC_LGUI,KC_V}{350}{KC_RCTL,KC_LSFT,KC_RGHT}{10000}{KC_P2}{KC_LALT,MS_BTN1}';
assert.equal(v.macroText(take.steps), recorded);
assert.equal(take.steps.length, 8);
assert.throws(() => v.recordedKey({ code: 'Unidentified' }));
assert.throws(() => v.recordedKey({ code: 'KeyA', isComposing: true }));
const exact = new v.MacroRecording('every');
exact.add(v.recordedKey({ code: 'KeyA', key: 'a' }), 123.2);
exact.add(v.recordedKey({ code: 'KeyA', key: 'a', repeat: true }), 140);
exact.add(v.recordedKey({ code: 'KeyB', key: 'b' }), 165.9);
exact.add(v.recordedKey({ code: 'MetaLeft', metaKey: true }), 190);
exact.add(v.recordedKey({ code: 'KeyC', metaKey: true }), 302);
exact.add(v.recordedChord({}, 0xd1, new Set()), 643);
assert.equal(v.macroText(exact.steps), 'a{43}b{136}{KC_LGUI,KC_C}{341}{MS_BTN1}');
const fast = new v.MacroRecording('none');
fast.add(v.recordedKey({ code: 'KeyA', key: 'a' }, true), 0);
fast.add(v.recordedKey({ code: 'Tab' }), 500);
fast.add(v.recordedKey({ code: 'Enter' }), 900);
assert.equal(v.macroText(fast.steps), '{KC_A}{KC_TAB}{KC_ENT}');
for (const custom of [false, true]) {
  const fake = new v.FakeAPlus({ custom }), before = await v.readDevice(fake);
  const macros = before.macros.slice();
  macros[0] = recorded;
  macros[15] = m;
  await v.writeMacros(fake, macros, before.macroSize);
  const after = await v.readDevice(fake);
  assert.deepEqual(after.macros.map(text => v.macroText(v.macroSteps(text))), macros);
}

// stock firmware: 8 layers, 1 row, 3907 B macros
const dev = new v.FakeAPlus();
let d = await v.readDevice(dev);
assert.equal(d.protocol, 13);
assert.equal(d.custom, false);
assert.equal(d.layers, 8);
assert.equal(d.rows, 1);
assert.equal(d.keymap[0].length, 8);
assert.equal(d.macroSize, 3907);
assert.equal(d.keymap[0][6], 0x7E44);
assert.equal(d.macros.length, 16);
await v.writeKey(dev, 3, 0, 2, 0x0106);
const texts = Array.from({ length: 16 }, (_, i) => i === 1 ? m : i === 15 ? 'x'.repeat(60) : '');
await v.writeMacros(dev, texts, d.macroSize);
d = await v.readDevice(dev);
assert.equal(d.keymap[3][2], 0x0106);
assert.equal(d.macros[15], 'x'.repeat(60));
assert.equal(v.encodeMacros(d.macros).length, v.encodeMacros(texts).length);
await assert.rejects(v.writeMacros(dev, ['y'.repeat(4000)], d.macroSize));
await assert.rejects(v.check(dev, [0x14, 0, 0, 0]));

// custom v24 firmware: detection, 1 flat layer, 2 rows (row 0 buttons, row 1 knobs), 2569 B macros
const cdev = new v.FakeAPlus({ custom: true });
assert.equal(await v.detectCustom(cdev), 24);
assert.equal(await v.detectVersion(cdev), 24);
assert.equal(await v.detectCustom(dev), 0);
let c = await v.readDevice(cdev);
assert.equal(c.custom, true);
assert.equal(c.layers, 1);
assert.equal(c.rows, 2);
assert.equal(c.macroSize, 2569);
assert.deepEqual(c.keymap, [[0xD1, 0xD4, 0xD5, 0x5700, 0xD2, 0xD3, 0xA8, 0x7E00, 0xD9, 0xDA, 0xDB, 0xDC, 0, 0, 0, 0]]);
await v.writeKey(cdev, 0, 1, 2, 0x0106);
await v.writeKey(cdev, 0, 0, 3, 0x0107);
c = await v.readDevice(cdev);
assert.equal(c.keymap[0][10], 0x0106);
assert.equal(c.keymap[0][3], 0x0107);
assert.equal((await v.readDevice(cdev, 1)).keymap[0].length, 8);
assert.equal(v.clampSel(11, 2), 11);
assert.equal(v.clampSel(11, 1), 0);

// key names switch with firmware
v.useFirmware(true, def.customKeycodes);
assert.equal(v.nameOf(0x7E00), 'DPI Config');
assert.equal(v.labelOf(0x7E00), 'DPI');
assert.equal(v.nameOf(0x7E41), 'OS_PASTE');
assert.equal(v.parseKeycode('OS_COPY'), 0x7E40);
assert.equal(v.labelOf(0x5700), 'Drag scroll');
assert.equal(v.KEYS.filter(k => k.group === 'OS').length, 2 + 30); // OS_DESK_NEXT/PREV + OS_*
assert.equal(v.KEYS.filter(k => k.group === 'Ploopy').length, 5 + 1 + 1 + 1 + 1 + 2 + 16); // DPI, SnpA Mo/Tg, AP_HAND, AP_LED, TD(0), AP_SCROLL_MODE, AP_CLICK_LOCK, AP_CRUISE, AP_DBLCLK, AP_TPLCLK, TD(1..16)
assert.ok(v.KEYS.filter(k => k.group === 'Ploopy').every(k => !k.name.startsWith('OS_')));
for (const n of [...Array.from({ length: 6 }, (_, i) => i + 1), ...Array.from({ length: 19 }, (_, i) => i + 9)]) {
  assert.ok(!v.KEYS.some(k => k.code === 0x7E00 + n), `retired slot ${n} hidden`);
}
assert.equal(v.parseKeycode('AP_SCROLL_MODE'), 0x7E5E);
assert.equal(v.nameOf(0x7E5E), 'AP_SCROLL_MODE');
assert.equal(v.labelOf(0x7E5E), 'Scroll mode');
assert.equal(v.KEYS.find(k => k.code === 0x7E5E)?.group, 'Ploopy');
assert.equal(v.parseKeycode('AP_CLICK_LOCK'), v.CLICK_LOCK);
assert.equal(v.nameOf(v.CLICK_LOCK), 'AP_CLICK_LOCK');
assert.equal(v.isOsKeycode(v.CLICK_LOCK), false);
assert.equal(v.parseKeycode('AP_CRUISE'), v.CRUISE);
assert.equal(v.tdSupports(v.CRUISE, 21), false);
assert.equal(v.tdSupports(v.CRUISE, 22), true);
for (const [name, code] of [['AP_DBLCLK', v.DBL_CLICK], ['AP_TPLCLK', v.TPL_CLICK]]) {
  assert.equal(v.parseKeycode(name), code);
  assert.deepEqual([v.tdSupports(code, 21), v.tdSupports(code, 22), v.tdSupports(v.TPL_CLICK + 1, 22)], [false, true, false]);
}
assert.match(await fs.readFile(new URL('./firmware/keyboards/ploopyco/aplus_viam/keymaps/viam/aplus_dynamic.h', import.meta.url), 'utf8'), /#define AP_CLICK_LOCK +0x7E5F/);
assert.deepEqual(['OS_ZOOM_IN', 'OS_ZOOM_OUT', 'OS_ZOOM_RST'].map(v.parseKeycode), [0x7E47, 0x7E48, 0x7E49]);
assert.deepEqual(['OS_APP_NEXT', 'OS_APP_PREV'].map(v.parseKeycode), [0x7E45, 0x7E46]);
const osNames = keymapC.match(/OS_COPY = QK_USER_0,[\s\S]*?OS_SEL_LINE_R,/)[0].replace(' = QK_USER_0', '').match(/OS_\w+/g);
assert.equal(osNames.length, v.OS_USER_LAST - v.OS_USER_FIRST + 1);
osNames.forEach((n, i) => assert.equal(v.parseKeycode(n), v.OS_USER_FIRST + i, n));
for (const code of [0x7E1D, 0x7E3F, 0x7E5E, 4]) assert.equal(v.isOsKeycode(code), false, String(code));

// tdSupports: v11 drops AP_FLICK, Sniper B, PMW_*, LT/MT, and layer keys; keeps plain/mods/OSM/TD(0)/macros/Special/OS_*/Sniper A/AP_SCROLL_MODE
for (const code of [4, 0x0106, 0xD1, 0xA9, 0xD9, 0x52A2, 0x56F0, 0x5700, 0x7700, 0x770F, 0x7C00, 0x7C01, 0x7C03,
  0x7E00, 0x7E07, 0x7E08, 0x7E1C, 0x7E1D, 0x7E1E, 0x7E40, 0x7E5D, 0x7E5E]) {
  assert.equal(v.tdSupports(code), true, `v11 allows 0x${code.toString(16)}`);
}
for (const code of [0, 1, 0x2204, 0x4104, 0x5201, 0x5222, 0x5242, 0x5262, 0x5282, 0x52C2, 0x52E2,
  0x5701, 0x5710, 0x7710, 0x7E04, 0x7E09, 0x7E0A, 0x7E0B, 0x7E0C, 0x7E0D, 0x7E0E, 0x7E0F, 0x7E1B, 0x7E20, 0xFFFF]) {
  assert.equal(v.tdSupports(code), false, `v11 rejects 0x${code.toString(16)}`);
}
// historical version gating still works
assert.equal(v.tdSupports(0x7E1B, 11), false);
assert.equal(v.tdSupports(0x7E5E, 11), true);
assert.equal(v.tdSupports(0x7E1B, 10), true);
assert.equal(v.tdSupports(0x5222, 10), true);
assert.equal(v.tdSupports(0x7E5E, 10), true);
assert.equal(v.tdSupports(0x7E5E, 9), false);
assert.equal(v.tdSupports(0x7700, 7), false);
assert.equal(v.tdSupports(v.CLICK_LOCK, 21), false);
assert.equal(v.tdSupports(v.CLICK_LOCK, 22), true);

// stock key names unaffected
v.useFirmware(false);
assert.equal(v.nameOf(0x7E41), 'PKC_TGL_VERT_SCRL');
assert.deepEqual(v.layerNames(true), ['Base']);
assert.deepEqual(v.layerNames(false).slice(0, 3), ['Right-hand', 'Left-hand', 'Control']);
assert.deepEqual(v.LAYER_NAMES, v.layerNames(false));

// menu values: 1 vs 2 bytes
const tog = { type: 'toggle', content: ['id_t', 0, 3] };
const rng1 = { type: 'range', options: [0, 100], content: ['id_r1', 0, 4] };
const rng2 = { type: 'range', options: [0, 1000], content: ['id_r2', 0, 5] };
const dd2 = { type: 'dropdown', options: [['a', 1], ['b', 300]], content: ['id_d', 0, 6] };
const dd1 = { type: 'dropdown', options: [['a', 1], ['b', 20]], content: ['id_d1', 0, 7, 2] };
const kc = { type: 'keycode', content: ['id_k', 0, 8] };
assert.deepEqual(v.encodeValue(tog, 1), [1]);
assert.deepEqual(v.encodeValue(rng1, 77), [77]);
assert.deepEqual(v.encodeValue(rng2, 513), [2, 1]);
assert.deepEqual(v.encodeValue(dd2, 300), [1, 44]);
assert.deepEqual(v.encodeValue(dd1, 20), [20]);
assert.deepEqual(v.encodeValue(kc, 0x7E44), [0x7E, 0x44]);
assert.equal(v.decodeValue(rng2, [2, 1]), 513);
assert.equal(v.decodeValue(dd1, [20]), 20);
for (const [it, n] of [[tog, 1], [rng1, 77], [rng2, 513], [dd2, 300], [dd1, 20], [kc, 0x7E44]]) {
  await v.writeItem(cdev, it, n);
  assert.equal(await v.readItem(cdev, it), n, it.content[0]);
}
await assert.rejects(v.readItem(dev, tog));

// showIf
const vals = { id_dpi_as_slider: 1, id_feature_sniper: 1, id_firmware_version: 2 };
assert.equal(v.showIf('{id_dpi_as_slider} == 1 && {id_feature_sniper} == 1', vals), true);
assert.equal(v.showIf('{id_dpi_as_slider} == 0 && {id_firmware_version} < 2', vals), false);
assert.equal(v.showIf('alert(1)', vals), true);
assert.equal(v.showIf(undefined, vals), true);

// macro literal braces
assert.deepEqual(v.macroToBytes('{{a}}'), [0x7B, 0x61, 0x7D]);
assert.equal(v.bytesToMacro(v.macroToBytes('{{a}}{KC_B}')), '{{a}}{KC_B}');

// bulk keymap round trip (stock 8x1, custom v11 1x2)
for (const [fake, layers, rows] of [[new v.FakeAPlus(), 8, 1], [new v.FakeAPlus({ custom: true }), 1, 2]]) {
  const km = await v.readKeymap(fake, layers, rows);
  assert.equal(km.length, layers);
  assert.equal(km[0].length, rows * 8);
  km[0][rows * 8 - 1] = 0x1234;
  km[0][1] = 0x0106;
  await v.writeKeymap(fake, km);
  assert.deepEqual(await v.readKeymap(fake, layers, rows), km);
}

// HidDev reply matching
const hid = { sent: [], sendReport: async (_, b) => { hid.sent.push(b[0]); }, oninputreport: null };
const hd = new v.HidDev(hid);
const report = (...b) => hid.oninputreport({ data: new DataView(Uint8Array.from([...b, ...Array(32 - b.length).fill(0)]).buffer) });
let p = hd.cmd([0x04, 0, 0, 0]);
await new Promise(r => setTimeout(r, 0));
report(0x10, 1, 2); report(0x06, 3); report(0x04, 0, 0, 0, 0xAA);
assert.equal((await p)[4], 0xAA);
p = hd.cmd([0x04, 0, 0, 1]); await new Promise(r => setTimeout(r, 0));
report(0xFF);
assert.equal((await p)[0], 0xFF);
p = hd.cmd([0x0B]); await new Promise(r => setTimeout(r, 0));
report(0x0B);
assert.equal((await p)[0], 0x0B);

// bootloader command: stock refuses, custom accepts
await assert.rejects(v.check(new v.FakeAPlus(), [0x0B]), { refused: true });
assert.equal((await v.check(new v.FakeAPlus({ custom: true }), [0x0B]))[0], 0x0B);

// v19 definition integrity
assert.deepEqual(def.matrix, { rows: 2, cols: 8 });
assert.deepEqual(def.menus.map(m => m.label), ['A+', 'Pointer & Drag', 'Motion', 'Lighting', 'Tap dance', 'Hold-Chords', 'Ball gestures']);
const items = v.menuItems(def.menus), item = id => items.find(it => it.content[0] === id);
const ids = new Set(items.map(it => it.content[2]));
for (const gone of [11, 12, 13, 14, 19, 20, 25, 26, 27, 29, 42, 61, 62, 63, 64, 65, 66, 67, 68, 101, 102, 103, 104, 105,
  129, 134, 135, 136, 137, 138, 141, 142, 146, 147, 148, 149, 150, 230, 231, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 250, 251]) {
  assert.ok(!ids.has(gone), `retired id ${gone}`);
}
for (const kept of [1, 4, 5, 6, 7, 21, 22, 23, 24, 28, 31, 41, 51, 88, 120, 121, 122, 123, 124, 125, 126, 127, 128, 130, 131, 132, 133, 139, 140, 143, 144, 145, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 166, 167, 169, 170]) {
  assert.ok(ids.has(kept), `expected id ${kept}`);
}
assert.ok(!items.some(it => /_layer$/.test(it.content[0])), 'no layer scope items in v15');
assert.equal(items.filter(it => it.content[2] === 143).length, v.COLOUR_COUNT);
assert.equal(v.COLOUR_COUNT, 8);
assert.equal(v.HC_COUNT, 128);
assert.equal(items.filter(it => it.content[2] === 151).length, v.HC_COUNT * 4);    // hold + sub + triggers + out
assert.equal(items.filter(it => it.content[2] === 152).length, v.HOST_COUNT);
assert.equal(item('id_ap_led_flags').options[1], 31);
assert.equal(item('id_ap_hc_host0').options[1], 63);
assert.equal(item('id_ap_hc0_triggers').options[1], 65535);
assert.deepEqual(item('id_ap_hc_ball_thresh').options, [10, 1000]);
assert.equal(item('id_ap_hc_ball_thresh').showIf, '{id_ap_version} >= 15');
assert.deepEqual(item('id_ap_hc_ball_rate_min').options, [0, 60]);
assert.deepEqual(item('id_ap_hc_ball_rate_max').options, [0, 100]);
assert.deepEqual(item('id_ap_hc_ball_speed_low').options, [50, 4000]);
assert.deepEqual(item('id_ap_hc_ball_speed_high').options, [200, 8000]);
assert.deepEqual(item('id_ap_hc_ball_rate_curve').options, [5, 30]);
for (const id of ['id_ap_hc_ball_rate_min', 'id_ap_hc_ball_rate_max', 'id_ap_hc_ball_speed_low', 'id_ap_hc_ball_speed_high', 'id_ap_hc_ball_rate_curve']) {
  assert.equal(item(id).showIf, '{id_ap_version} >= 16', id);
}
assert.deepEqual(item('id_ap_host_os').options.map(o => o[1]), [0, 1, 2]);
assert.equal(v.menuEntries(def.menus).find(e => e.it.content[0] === 'id_ap_host_os').showIf, '({id_ap_version} >= 21)');
assert.equal(v.settingsPlan(def.menus, { id_ap_host_os: 1 }, new Map([['id_ap_version', 20]])).length, 0);
assert.deepEqual(v.HC_BALL_ACTIONS, [[0, 'Normal cursor'], [1, 'Drag scroll']]);
assert.deepEqual(v.HC_BALL_DIRS.map(d => d.mask), [0x1000, 0x2000, 0x4000, 0x8000]);
assert.deepEqual(v.HC_BALL_NAMES, ['Ball ↑', 'Ball ↓', 'Ball ←', 'Ball →']);

// COLLAPSE_SECS in index.html matches real sections
const collapse = eval(html.match(/const COLLAPSE_SECS = new Set\((\[[^\]]*\])\)/)[1]);
const labels = new Set(def.menus.flatMap(m => m.content).map(sec => sec.label));
assert.ok(collapse.length > 0);
for (const name of collapse) assert.ok(labels.has(name), `COLLAPSE_SECS: no section "${name}"`);

// v19 FakeAPlus answers every menu item and matches firmware defaults
{
  const f = new v.FakeAPlus({ custom: true });
  for (const it of items) await v.readItem(f, it);
  assert.equal(await v.readItem(f, item('id_ap_version')), 24);
  assert.equal(await v.readItem(f, item('id_ap_led_flags')), 0x1F);
  assert.equal(await v.readItem(f, item('id_ap_mac_pace')), 45);
  assert.equal(await v.readItem(f, item('id_ap_host_os')), 0);
  assert.equal(await v.readItem(f, item('id_ap_lowres_tick')), 240);
  assert.equal(await v.readItem(f, item('id_ap_combo_mirror')), 1);
  assert.equal(await v.readItem(f, item('id_ap_ds_timeout')), 30);
  assert.equal(await v.readItem(f, item('id_taskswitch_delay')), 900);
  assert.equal(await v.readItem(f, item('id_ap_hc_move_thresh')), 6);
  assert.equal(await v.readItem(f, item('id_ap_hc_unblock_ms')), 0);
  assert.equal(await v.readItem(f, item('id_ap_hc_hold_term')), 0);
  assert.equal(await v.readItem(f, item('id_ap_hc_ball_thresh')), 40);
  assert.equal(await v.readItem(f, item('id_ap_hc_ball_rate_min')), 0);
  assert.equal(await v.readItem(f, item('id_ap_hc_ball_rate_max')), 0);
  assert.equal(await v.readItem(f, item('id_ap_hc_ball_speed_low')), 200);
  assert.equal(await v.readItem(f, item('id_ap_hc_ball_speed_high')), 2000);
  assert.equal(await v.readItem(f, item('id_ap_hc_ball_rate_curve')), 10);
  assert.equal(await v.readItem(f, item('id_ap_hc_host0')), 1);
  assert.equal(await v.readItem(f, item('id_ap_hc_host1')), 2);
  assert.equal(await v.readItem(f, item('id_ap_hc0_hold')), 255);
  assert.equal(await v.readItem(f, item('id_ap_hc31_hold')), 255);
  assert.equal(await v.readItem(f, item('id_ap_hc31_sub')), 0);
  assert.equal(await v.readItem(f, item('id_ap_hc127_hold')), 255);
  assert.equal(await v.readItem(f, item('id_ap_col0')), 180 << 8 | 220);
  assert.equal(await v.readItem(f, item('id_ap_col7')), 0 << 8 | 255);
  assert.deepEqual(await Promise.all([0, 1, 2, 3, 4].map(i => v.readItem(f, item(`id_dpi_presets[${i}]`)))), [6, 9, 12, 16, 24]);
  // no slot overwrites another across 143..161
  const size = (id, field) => id === 143 || id === 154 || id === 155 || id === 156 || id === 159 || id === 160 || (id === 151 && (field === 1 || field === 3)) ? 2 : 1;
  const wrote = new Map();
  let n = 0;
  for (const it of items.filter(i => i.content[2] >= 143 && i.content[2] <= 161)) {
    const [name, , id, , field] = it.content;
    assert.equal(v.valueSize(it), size(id, field), name);
    const val = size(id, field) === 2 ? 0x0100 + n++ : (n++ & 0x3F) + 1;
    await v.writeItem(f, it, val);
    wrote.set(it, val);
  }
  for (const [it, val] of wrote) assert.equal(await v.readItem(f, it), it.content[2] === 145 ? 1 : val, it.content[0]); // v24 always mirrors: 145 reads 1
}

// packHostCfg / unpackHostCfg incl. ballOneshot (bit 5) and invalid ballAction clamping
assert.equal(v.packHostCfg({ mode: 2, liveRelease: false, ballAction: 0, ballOneshot: true }), 34);
assert.deepEqual(v.unpackHostCfg(34), { mode: 2, liveRelease: false, ballAction: 0, ballOneshot: true });
assert.deepEqual(v.unpackHostCfg(0b111111), { mode: 0, liveRelease: true, ballAction: 0, ballOneshot: true });
assert.equal(v.packHostCfg({ mode: 1, liveRelease: true, ballAction: 1, ballOneshot: true }), 45);
assert.deepEqual(v.unpackHostCfg(45), { mode: 1, liveRelease: true, ballAction: 1, ballOneshot: true });

// v19 full backup & restore round trip (including nested Hold-Chords, ball gesture triggers, ballOneshot, ball_thresh, and repeat curve settings)
{
  const readAll = async dev => { const m = new Map(); for (const it of items) m.set(it.content[0], await v.readItem(dev, it)); return m; };
  const src = new v.FakeAPlus({ custom: true }), dst = new v.FakeAPlus({ custom: true });
  const want = {
    id_ap_motion_active: 1, id_ap_motion1_stability: 70, id_ap_motion0_knobBoost: 30,
    id_ap_ds_timeout: 45, id_ap_cruise_limit: 0, id_ap_pair_term: 55, id_ap_pair27_btns: 0x82, id_ap_pair27_out: 0x5703, id_ap_led_flags: 0x15, id_ap_combo_mirror: 0, id_ap_col7: 0x1122,
    id_ap_mac_pace: 20, id_ap_lowres_tick: 120, id_ap_hc_move_thresh: 12, id_ap_hc_unblock_ms: 450, id_ap_hc_hold_term: 185,
    id_ap_hc_ball_thresh: 75,
    id_ap_hc_ball_rate_min: 3, id_ap_hc_ball_rate_max: 40,
    id_ap_hc_ball_speed_low: 250, id_ap_hc_ball_speed_high: 2200,
    id_ap_hc_ball_rate_curve: 18,
    id_ap_hc_host0: v.packHostCfg({ mode: 0, liveRelease: true }),
    id_ap_hc_host4: v.packHostCfg({ mode: 2, ballOneshot: true }),
    id_ap_hc_host7: v.packHostCfg({ mode: 2, ballAction: 1 }),
    id_ap_hc28_hold: 4, id_ap_hc28_sub: 0, id_ap_hc28_triggers: 0x1000, id_ap_hc28_out: 0x7E40,
    id_ap_hc29_hold: 4, id_ap_hc29_sub: 0, id_ap_hc29_triggers: 0x2000, id_ap_hc29_out: 0x7E41,
    id_ap_hc30_hold: 4, id_ap_hc30_sub: 0, id_ap_hc30_triggers: 0x4000, id_ap_hc30_out: 0x7E43,
    id_ap_hc31_hold: 5, id_ap_hc31_sub: 0x04, id_ap_hc31_triggers: 0x8000, id_ap_hc31_out: 0x5703,
    id_ap_td2_tap: 0x7E4A, id_ap_td2_hold: 0x7E07, id_ap_td2_dtap: 0x770F, id_ap_td2_taphold: 0x7C01, id_ap_td2_term: 350,
    id_ap_orientation: 4, id_ap_host_os: 1, id_sniper_a_dpi: 3, id_dragscroll_straighten_enabled: 50,
    id_ap_bg0_on: 1, id_ap_bg0_key: 0x7E40, id_ap_bg3_key: 0x5703, id_ap_bg7_on: 1, id_ap_bg7_key: 0x7700, id_ap_circle_scroll: 1, id_ap_practice: 1,
  };
  for (const [id, n] of Object.entries(want)) await v.writeItem(src, item(id), n);
  await v.writeKey(src, 0, 0, 1, 0x7E59);
  await v.writeKey(src, 0, 1, 0, 0xA9);
  const sd = await v.readDevice(src), svals = await readAll(src);
  const file = JSON.parse(JSON.stringify({
    format: v.BACKUP_FORMAT, version: v.BACKUP_VERSION, custom: true,
    macros: ['hi'], layers: sd.keymap.map(l => l.map(v.nameOf)), settings: v.settingsSnapshot(def.menus, svals),
  }));
  assert.equal(v.validateBackup(file), file);
  assert.ok(!('id_ap_version' in file.settings));
  const dvals = await readAll(dst);
  const plan = v.settingsPlan(def.menus, file.settings, dvals);
  assert.equal(plan.skipped, 0);
  for (const [it, n] of plan) await v.writeItem(dst, it, n);
  const rp = v.restorePlan(file, 2, 1);
  assert.equal(rp.skipped, 0);
  for (const [l, r, c, code] of rp) await v.writeKey(dst, l, r, c, code);
  assert.deepEqual(await readAll(dst), svals);
  assert.deepEqual((await v.readDevice(dst)).keymap, sd.keymap);
}

// v10/v13 -> v14 migration: row 2 (knobs) maps to row 1, retired combo & v10 settings skipped, Flick ballAction cleared
{
  const v10Layer = [
    0xD1, 0x7E1B, 0x5262, 0x5700, 0xD2, 0xD3, 0x7E09, 0x7E0D, // row 0: includes AP_FLICK, TG(2), Sniper B, PMW_CCW
    0x4F, 0x00, 0x51, 0x00, 0x50, 0x00, 0x52, 0x00,           // row 1: flicks (must NOT land on row 1!)
    0xD9, 0xDA, 0xA9, 0xAA, 0, 0, 0, 0,                       // row 2: knobs (must land on row 1!)
    0, 0, 0, 0, 0, 0, 0, 0,                                   // row 3: ball gestures (dropped)
  ];
  const p = v.restorePlan({ custom: true, codes: [v10Layer, Array(32).fill(0xD1)] }, 2, 1);
  assert.equal(p.skipped, 4); // AP_FLICK, TG(2), Sniper B, PMW_CCW
  const byPos = new Map(p.map(([l, r, c, code]) => [`${l},${r},${c}`, code]));
  assert.equal(byPos.get('0,0,0'), 0xD1);
  assert.equal(byPos.get('0,0,3'), 0x5700);
  assert.equal(byPos.get('0,1,0'), 0xD9);
  assert.equal(byPos.get('0,1,1'), 0xDA);
  assert.equal(byPos.get('0,1,2'), 0xA9);
  assert.equal(byPos.get('0,1,3'), 0xAA);
  assert.ok(!byPos.has('0,0,1') && !byPos.has('0,0,2') && !byPos.has('0,0,6') && !byPos.has('0,0,7'));

  const sp = v.settingsPlan(def.menus, {
    id_ap_combo_term: 65,
    id_ap_combo0_mask: 3,
    id_ap_combo0_out: 0x28,
    id_ap_flick_threshold: 40,
    id_ap_layer_timeout: 10,
    id_ap_combo0_layer: 0,
    id_ap_hc0_layer: 255,
    id_ap_tapping_term: 200,
    id_combos_enabled: 0,
    id_maccel_enabled: 0,
    id_sniper_b_dpi: 2,
    id_dpi_as_slider: 0,
    id_dragscroll_enable_caps: 0,
    id_ap_col15: 255,
    id_ap_td0_hold: 0x7E1B, // AP_FLICK -> dropped
    id_ap_td0_tap: 0x5222,  // MO(2) -> dropped
    id_ap_td0_dtap: 0x2204, // MT -> dropped
    id_ap_hc_host3: 2 | (2 << 3), // Deferred + Flick -> Deferred + None (2)
    id_ap_hc_move_thresh: 11,
  }, new Map([['id_ap_version', 14], ['id_ap_hc_move_thresh', 6], ['id_ap_hc_host3', 2]]));
  assert.equal(sp.skipped, 16);
  assert.deepEqual(sp.map(([it, val]) => [it.content[0], val]), [['id_ap_hc_move_thresh', 11], ['id_ap_col7', 255]]);
  const sp2 = v.settingsPlan(def.menus, { id_ap_hc_host3: 2 | (2 << 3) }, new Map([['id_ap_version', 14], ['id_ap_hc_host3', 1]]));
  assert.deepEqual(sp2.map(([it, val]) => [it.content[0], val]), [['id_ap_hc_host3', 2]]);
  // v10 colour remapping (col0, col9..15 -> col0..7; col1..8 skipped) and id_ap_led_flags mask 0x3F -> 0x1F
  const v10Cols = Object.fromEntries(Array.from({ length: 16 }, (_, i) => [`id_ap_col${i}`, 0x100 + i]));
  const spCols = v.settingsPlan(def.menus, { ...v10Cols, id_ap_led_flags: 0x3F }, new Map([['id_ap_version', 14]]));
  assert.equal(spCols.skipped, 8);
  assert.deepEqual(Object.fromEntries(spCols.map(([it, val]) => [it.content[0], val])), {
    id_ap_col0: 0x100, id_ap_col1: 0x109, id_ap_col2: 0x10A, id_ap_col3: 0x10B,
    id_ap_col4: 0x10C, id_ap_col5: 0x10D, id_ap_col6: 0x10E, id_ap_col7: 0x10F,
    id_ap_led_flags: 0x1F,
  });
  // native v14 colour backup (no col8..15) is NOT remapped
  const spV14 = v.settingsPlan(def.menus, { id_ap_col1: 0x2233, id_ap_col7: 0x4455 }, new Map([['id_ap_version', 14]]));
  assert.equal(spV14.skipped, 0);
  assert.deepEqual(spV14.map(([it, val]) => [it.content[0], val]), [['id_ap_col1', 0x2233], ['id_ap_col7', 0x4455]]);
  // v13-only id_ap_hc_hold_term is skipped when restoring onto v12
  const spV12 = v.settingsPlan(def.menus, { id_ap_hc_hold_term: 185, id_ap_hc_move_thresh: 9 }, new Map([['id_ap_version', 12], ['id_ap_hc_move_thresh', 6]]));
  assert.equal(spV12.skipped, 1);
  assert.deepEqual(spV12.map(([it, val]) => [it.content[0], val]), [['id_ap_hc_move_thresh', 9]]);
  // v15-only id_ap_hc_ball_thresh is skipped when restoring onto v14
  const spV14Down = v.settingsPlan(def.menus, { id_ap_hc_ball_thresh: 85, id_ap_hc_hold_term: 90 }, new Map([['id_ap_version', 14], ['id_ap_hc_hold_term', 0]]));
  assert.equal(spV14Down.skipped, 1);
  assert.deepEqual(spV14Down.map(([it, val]) => [it.content[0], val]), [['id_ap_hc_hold_term', 90]]);
  // v16-only ball repeat curve settings are skipped when restoring onto v15
  const spV15Down = v.settingsPlan(def.menus, {
    id_ap_hc_ball_rate_min: 3, id_ap_hc_ball_rate_max: 40, id_ap_hc_ball_speed_low: 250,
    id_ap_hc_ball_speed_high: 2200, id_ap_hc_ball_rate_curve: 18, id_ap_hc_ball_thresh: 65,
  }, new Map([['id_ap_version', 15], ['id_ap_hc_ball_thresh', 40]]));
  assert.equal(spV15Down.skipped, 5);
  assert.deepEqual(spV15Down.map(([it, val]) => [it.content[0], val]), [['id_ap_hc_ball_thresh', 65]]);
  // v20-only slots 32..127 are skipped when restoring onto v19
  const spV19 = v.settingsPlan(def.menus, { id_ap_hc31_out: 4, id_ap_hc32_out: 5, id_ap_hc127_hold: 1 }, new Map([['id_ap_version', 19]]));
  assert.equal(spV19.skipped, 2);
  assert.deepEqual(spV19.map(([it, val]) => [it.content[0], val]), [['id_ap_hc31_out', 4]]);
  // v14-only id_ap_hc*_sub and slots 24..31 are skipped when restoring onto v13
  const spV13 = v.settingsPlan(def.menus, {
    id_ap_hc0_sub: 4, id_ap_hc24_hold: 1, id_ap_hc31_sub: 2, id_ap_hc31_out: 4, id_ap_hc_hold_term: 120,
  }, new Map([['id_ap_version', 13], ['id_ap_hc_hold_term', 175]]));
  assert.equal(spV13.skipped, 4);
  assert.deepEqual(spV13.map(([it, val]) => [it.content[0], val]), [['id_ap_hc_hold_term', 120]]);
}

// cross-firmware restorePlan skips foreign/unknown names
{
  const sb = { layers: [['MS_BTN1', 'PKC_DRAG_SCROLL', 'KC_A', 'PKC_GESTURE', 0, 0, 0, 'TG(2)']], custom: false };
  const p = v.restorePlan(sb, 2, 1);
  assert.equal(p.skipped, 3); // PKC_DRAG_SCROLL, PKC_GESTURE, TG(2)
  assert.deepEqual(p.map(x => x[3]), [0xD1, 4, 0, 0, 0]);
  v.useFirmware(false);
  const cb = { layers: [['MS_BTN1', 'AP_FLICK', 'OS_COPY', 'TD(0)', 'AP_SCROLL_MODE', 'KC_B', 'NOT_A_KEY', 'KC_C']], custom: true };
  const q = v.restorePlan(cb, 1, 8);
  assert.deepEqual(q.map(x => x[3]), [0xD1, 5, 6]);
  assert.equal(q.skipped, 5);
}

// left-hand mirror helpers
assert.deepEqual([0, 1, 2, 3, 4, 5, 6, 7].map(v.mirrorCol), [5, 4, 3, 2, 1, 0, 7, 6]);
for (let n = 0; n < 256; n++) assert.equal(v.mirrorMask(v.mirrorMask(n)), n);
for (let n = 0; n < 65536; n++) {
  const m = v.mirrorTriggerMask(n);
  assert.equal(m & 0xF000, n & 0xF000);
  assert.equal(v.mirrorTriggerMask(m), n);
}
v.BUTTONS.forEach((b, c) => { const o = v.BUTTONS[v.mirrorCol(c)]; assert.deepEqual([o.x, o.y, o.w, o.h], [4.75 - b.x - b.w, b.y, b.w, b.h], b.label); });

// tap dance slot helpers
assert.equal(v.tdIndex(0x5700), -1);
for (let i = 0; i < 16; i++) assert.equal(v.tdIndex(0x5701 + i), i);
{
  const km = [[0, 0]], tv = new Map();
  assert.equal(v.tdUsedCount(km, tv), 0);
  tv.set('id_ap_hc0_out', 0x5701);
  assert.deepEqual([v.tdRefCount(km, tv, 0), v.tdUsedCount(km, tv), v.tdNextFree(km, tv)], [1, 1, 1]);
  tv.set('id_ap_hc31_out', 0x5702);
  assert.equal(v.tdRefCount(km, tv, 1), 1);
}

// schema validation
for (const bad of [null, [], 'x', { layers: 3 }, { layers: [[1]], macros: [1] }, { layers: [[1]], settings: { a: -1 } },
  { layers: [[1]], settings: { a: 1.5 } }, { layers: [[1]], settings: [] }, { layers: [[1]], format: 'other' }, { layers: [[1]], version: 99 }]) {
  assert.throws(() => v.validateBackup(bad), JSON.stringify(bad));
}
assert.ok(v.validateBackup({ layers: [['KC_A']] }));

// ballCurve / ballRepeatRate math helpers (aligned with aplus_dynamic.c)
assert.equal(v.ballCurve(0, 10), 0);
assert.equal(v.ballCurve(1, 30), 1);
assert.equal(v.ballCurve(0.25, 5), 0.5);
assert.equal(v.ballCurve(0.5, 10), 0.5);
assert.equal(v.ballCurve(0.25, 15), 0.125);
assert.equal(v.ballCurve(0.5, 20), 0.25);
assert.equal(v.ballCurve(0.25, 25), 0.03125);
assert.equal(v.ballCurve(0.5, 30), 0.125);
assert.equal(v.ballCurve(0.5, 12), (0.5 * 3 + (0.5 * Math.sqrt(0.5)) * 2) / 5);
assert.equal(v.ballCurve(-1, 10), 0);
assert.equal(v.ballCurve(2, 10), 1);
for (let c = 5; c <= 30; c++) {
  let prev = 0;
  for (let k = 0; k <= 20; k++) {
    const val = v.ballCurve(k / 20, c);
    assert.ok(val >= prev - 1e-12, `monotonic curve c=${c} k=${k}`);
    prev = val;
  }
}
assert.equal(v.ballRepeatRate(400, { thresh: 40, rateMin: 0, rateMax: 0 }), 10);
assert.equal(v.ballRepeatRate(4000, { thresh: 40, rateMin: 0, rateMax: 25 }), 25);
assert.equal(v.ballRepeatRate(100, { rateMin: 3, rateMax: 40, speedLow: 200, speedHigh: 2000, curve: 10 }), 1.5);
assert.equal(v.ballRepeatRate(200, { rateMin: 3, rateMax: 40, speedLow: 200, speedHigh: 2000, curve: 10 }), 3);
assert.equal(v.ballRepeatRate(1100, { rateMin: 3, rateMax: 40, speedLow: 200, speedHigh: 2000, curve: 10 }), 21.5);
assert.equal(v.ballRepeatRate(1100, { rateMin: 3, rateMax: 40, speedLow: 200, speedHigh: 2000, curve: 20 }), 12.25);
assert.equal(v.ballRepeatRate(5000, { rateMin: 3, rateMax: 40, speedLow: 200, speedHigh: 2000, curve: 20 }), 40);
assert.equal(v.ballRepeatRate(1000, { rateMin: 20, rateMax: 5, speedLow: 1000, speedHigh: 500, curve: 10 }), 20);
assert.equal(v.ballRepeatRate(1001, { rateMin: 10, rateMax: 30, speedLow: 1000, speedHigh: 500, curve: 10 }), 30);

// Motion telemetry and trials never enter exports or older firmware.
{
  const f = new v.FakeAPlus({custom:true});
  const pip = v.motionPresets['Steady PIP'];
  const read = async () => {
    const vals = new Map();
    for (const it of items) vals.set(it.content[0], await v.readItem(f,it));
    return v.settingsSnapshot(def.menus,vals);
  };
  const before = await read();
  assert.equal(Object.keys(before).length,756);
  for (const slot of [0,1]) v.motionFields.forEach(([, ,lo,hi],i) => {
    const it=item(v.motionId(slot,i));
    assert.deepEqual(it.options,[lo,hi]);
    assert.equal(before[it.content[0]],v.motionPresets.Linear[i]);
    assert.deepEqual(it.content.slice(1),[0,163,slot,i]);
  });
  const old = new Map([['id_ap_version',16]]);
  assert.equal(v.settingsPlan(def.menus,before,old).skipped,490);
  assert.equal((await v.setMotion(f,1,1,pip)).preview,true);
  assert.deepEqual(await read(),before);
  assert.deepEqual((await v.setMotion(f,0)).profile,v.motionPresets.Linear);
  await v.setMotion(f,1,1,pip);
  f.trial.end = Date.now()-1;
  assert.equal((await v.motionStatus(f)).preview,false);
  await v.setMotion(f,2,1,pip);
  const after = await read();
  assert.equal(after.id_ap_motion_active,1);
  assert.deepEqual(v.motionFrom(new Map(Object.entries(after)),1),pip);
  assert.deepEqual(v.motionFrom(new Map(Object.entries(after)),0),v.motionPresets.Linear);
  await assert.rejects(v.setMotion(f,2,1,[]));
  await assert.rejects(v.setMotion(f,1,2,pip));
  await assert.rejects(v.setMotion(f,1,1,pip.map(()=>255)));
  await v.sampleMotion(f,true);
  assert.deepEqual(await v.sampleMotion(f),{peak:0,travel:0,radius:0});
  await v.sampleMotion(f,false);
  await assert.rejects(v.sampleMotion(f));
  assert.deepEqual([0,400,3000].map(n=>v.motionGain(pip,n)*1024),[563,1024,1689]);
  const measures={rest:{travel:25,radius:4},aim:{accuracy:.75,overshoot:.15,slips:2,count:8,ms:700},
    rolls:{slow:500,fast:4500},scroll:{ball:{error:-32,side:9,reversals:1},knob:{error:0,side:0,reversals:0}}};
  const {profile:tuned}=v.tuneMotion(pip,measures);
  assert.ok(v.validMotion(tuned));
  assert.equal(tuned[0],10);
  assert.deepEqual(tuned.slice(3,5),[20,45]);
  assert.ok(tuned[8]>pip[8] && tuned[9]>pip[9] && tuned[12]<pip[12] && tuned[13]===pip[13]);
  for (const base of [v.motionPresets.FPS,v.motionPresets.Linear]) {
    const p=v.tuneMotion(base,measures).profile;
    assert.equal(p[5],0);
    assert.equal(v.motionGain(p,0),v.motionGain(p,10000));
  }
}
// v22 combos: which pairs a Hold-Chord already owns, and tap dance references
{
  const c = (i, hold, sub, triggers, out = 5) => ({ [`id_ap_hc${i}_hold`]: hold, [`id_ap_hc${i}_sub`]: sub, [`id_ap_hc${i}_triggers`]: triggers, [`id_ap_hc${i}_out`]: out });
  const vals = { ...c(3, 0, 0, 1 << 1), ...c(4, 4, 1 << 2, 1 << 3), ...c(5, 5, 0, 0x100), ...c(6, 5, 0, 1 << 6, 0), ...c(7, 6, 0, 1 << 7 | 1 << 2) };
  for (const [a, b, want] of [[0, 1, 3], [1, 0, 3], [4, 2, 4], [2, 4, 4], [4, 3, -1], [2, 3, -1], [5, 0, -1], [5, 6, -1], [6, 7, 7], [2, 6, 7], [2, 7, -1]])
    assert.equal(v.chordOnPair(vals, a, b), want, `pair ${a}+${b}`);
  assert.equal(v.tdRefCount([], { id_ap_pair27_out: 0x5703 }, 2), 1);
}
// v22 chord counter: read, start date, edit, reset
{
  const f = new v.FakeAPlus({ custom: true });
  let use = await v.readChordUse(f);
  assert.equal(use.since, null);
  assert.equal(use.uses.length, 128);
  f.chordUse.uses[0] = 7; f.chordUse.uses[12] = 300; f.chordUse.uses[127] = 65535;
  await v.stampChordUse(f);
  use = await v.readChordUse(f);
  assert.ok(Math.abs(use.since - Date.now()) < 5000);
  assert.deepEqual([use.uses[0], use.uses[12], use.uses[126], use.uses[127]], [7, 300, 0, 65535]);
  await v.writeItem(f, item('id_ap_hc12_out'), 5);
  use = await v.readChordUse(f);
  assert.deepEqual([use.uses[12], use.changed[12], use.changed[11]], [0, true, false]);
  await v.writeItem(f, item('id_ap_hc12_out'), 5); // same value: nothing changed
  f.chordUse.uses[12] = 4;
  await v.writeItem(f, item('id_ap_hc12_out'), 5);
  assert.equal((await v.readChordUse(f)).uses[12], 4);
  await v.resetChordUse(f);
  use = await v.readChordUse(f);
  assert.ok(use.uses.every(n => !n) && use.changed.every(c => !c));
  assert.ok(!Object.keys(v.settingsSnapshot(def.menus, new Map())).some(k => /count/.test(k)), 'counts stay out of backups');
}
// v24 always mirrors: 145 takes any write and reads 1. v23 keeps the option.
for (const [ver, want] of [[23, 0], [24, 1]]) {
  const f = new v.FakeAPlus({ custom: true });
  f.values.set('0,130', [ver]);
  await v.writeItem(f, item('id_ap_combo_mirror'), 0);
  assert.equal(await v.readItem(f, item('id_ap_combo_mirror')), want);
}
// v24 ball gestures: settings, practice counts, tap dance references, and backups across versions
{
  const readAll = async f => { const m = new Map(); for (const it of items) m.set(it.content[0], await v.readItem(f, it)); return m; };
  const f = new v.FakeAPlus({ custom: true }), before = await readAll(f);
  const ids = [...v.BALL_GESTURES.flatMap((_, i) => [`id_ap_bg${i}_on`, `id_ap_bg${i}_key`]), 'id_ap_circle_scroll', 'id_ap_practice'];
  assert.deepEqual(ids.map(id => before.get(id)), ids.map(() => 0), 'everything off, nothing assigned');
  assert.equal(v.tdRefCount([], { id_ap_bg5_key: 0x5703 }, 2), 1);
  assert.equal(v.tdNextFree([], { id_ap_bg5_key: 0x5701 }), 1);
  f.practice.counts = [0, 1, 300, 0, 0, 0, 0, 65535];
  assert.deepEqual(await v.readPractice(f), { counts: [0, 1, 300, 0, 0, 0, 0, 65535], last: -1, seconds: 0, ago: 0 });
  Object.assign(f.practice, { last: 7, at: Date.now() - 3725000, since: Date.now() - 90000500 });
  assert.deepEqual((({ last, seconds, ago }) => ({ last, seconds, ago }))(await v.readPractice(f)), { last: 7, seconds: 90000, ago: 3725 });
  await v.resetPractice(f);
  assert.deepEqual(await v.readPractice(f), { counts: Array(8).fill(0), last: -1, seconds: 0, ago: 0 });
  assert.ok(!Object.keys(v.settingsSnapshot(def.menus, before)).some(k => /count/.test(k)), 'counts stay out of backups');
  // A v22 backup has none of these settings: a restore leaves them as they are and skips nothing.
  await v.writeItem(f, item('id_ap_bg2_on'), 1);
  const old = v.settingsSnapshot(def.menus, before);
  for (const id of ids) delete old[id];
  const now = await readAll(f), up = v.settingsPlan(def.menus, { ...old, id_ap_mac_pace: 20 }, now);
  assert.deepEqual([up.length, up.skipped], [1, 0]);
  // A v24 backup on v22 or v23: the new settings are skipped, the rest is written.
  for (const ver of [22, 23]) {
    const down = v.settingsPlan(def.menus, { ...v.settingsSnapshot(def.menus, now), id_ap_mac_pace: 20 }, new Map([...before, ['id_ap_version', ver]]));
    assert.deepEqual([down.length, down.skipped], [1, ids.length]);
  }
}
console.log('ok');
