// node test.mjs : checks keycode names, macro bytes and the protocol round trip against FakeAPlus.
import assert from 'node:assert/strict';
import * as v from './via.js';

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

const dev = new v.FakeAPlus();
let d = await v.readDevice(dev);
assert.equal(d.protocol, 13);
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

// stock: no custom firmware, 8 keys per layer
assert.equal(d.custom, false);
assert.equal(d.keymap[0].length, 8);

// custom firmware: detection, 4 rows (v6), round trip, key names switch with firmware
const cdev = new v.FakeAPlus({ custom: true });
assert.equal(await v.detectCustom(cdev), 120);
assert.equal(await v.detectCustom(dev), 0);
let c = await v.readDevice(cdev);
assert.equal(c.custom, true);
assert.equal(c.macroSize, 2883);
assert.equal(c.keymap[0].length, 32);
assert.equal(c.keymap[0][8 + 1], 0x7E41);
assert.equal(c.keymap[0][16], 0xD9);
assert.equal(c.keymap[0][3], 0x5700);
await v.writeKey(cdev, 1, 2, 3, 0x0106);
await v.writeKey(cdev, 1, 0, 3, 0x0107);
await v.writeKey(cdev, 1, 3, 0, 0x004F);
c = await v.readDevice(cdev, 4);
assert.equal(c.keymap[1][19], 0x0106);
assert.equal(c.keymap[1][3], 0x0107);
assert.equal(c.keymap[1][24], 0x004F);
assert.equal((await v.readDevice(cdev, 1)).keymap[0].length, 8);
v.useFirmware(true, [{ name: 'DPI Config', title: 'DPI Config', shortName: 'DPI' }]);
assert.equal(v.nameOf(0x7E00), 'DPI Config');
assert.equal(v.labelOf(0x7E00), 'DPI');
assert.equal(v.nameOf(0x7E41), 'OS_PASTE');
assert.equal(v.parseKeycode('OS_COPY'), 0x7E40);
assert.equal(v.labelOf(0x5700), 'Drag scroll');
assert.equal(v.KEYS.filter(k => k.group === 'Ploopy').length, 1 + 1 + 1 + 16); // DPI Config, TD(0), AP_SCROLL_MODE, TD(1..16)
assert.equal(v.KEYS.filter(k => k.group === 'OS').length, 30); // no OS_DESK_* in these mock defs
// OS-aware zoom: QK_USER_7..9 (keymap.c user_keycodes)
assert.deepEqual(['OS_ZOOM_IN', 'OS_ZOOM_OUT', 'OS_ZOOM_RST'].map(v.parseKeycode), [0x7E47, 0x7E48, 0x7E49]);
assert.equal(v.labelOf(0x7E49), 'Zoom reset');
// OS-aware app switching: QK_USER_5/6 after OS_REDO (keymap.c user_keycodes)
assert.equal(v.parseKeycode('OS_APP_NEXT'), 0x7E45);
assert.equal(v.parseKeycode('OS_APP_PREV'), 0x7E46);
assert.equal(v.labelOf(0x7E45), 'Next app');
// flick presets: 8 codes in row 1 column order E, SE, S, SW, W, NW, N, NE; unlisted directions are KC_NO
assert.deepEqual(v.FLICK_DIRS, ['E', 'SE', 'S', 'SW', 'W', 'NW', 'N', 'NE']);
assert.deepEqual(v.flickPreset('4-way arrows'), [0x4F, 0, 0x51, 0, 0x50, 0, 0x52, 0]);
assert.deepEqual(v.flickPreset('Zoom (Auto OS)'), [0, 0, 0x7E48, 0, 0x7E49, 0, 0x7E47, 0]);
assert.ok(!('Zoom (Windows)' in v.FLICK_PRESETS) && !('Zoom (Mac)' in v.FLICK_PRESETS));
assert.deepEqual(v.flickPreset('App switch (OS)'), [0x7E45, 0, 0, 0, 0x7E46, 0, 0, 0]);
assert.deepEqual(v.flickPreset('Browser (Windows)'), [0x044F, 0, 0x011A, 0, 0x0450, 0, 0x0117, 0]);
assert.deepEqual(v.flickPreset('Media'), [0xAB, 0, 0xAA, 0, 0xAC, 0, 0xA9, 0]);
for (const name of Object.keys(v.FLICK_PRESETS)) assert.equal(v.flickPreset(name).length, 8, name);
{ // presets written over the protocol land on row 1 of their layer only: different layers keep different presets
  const f = new v.FakeAPlus({ custom: true }), media = v.flickPreset('Media'), arrows = v.flickPreset('4-way arrows');
  for (let col = 0; col < 8; col++) await v.writeKey(f, 3, 1, col, media[col]);
  for (let col = 0; col < 8; col++) await v.writeKey(f, 4, 1, col, arrows[col]);
  const k = await v.readDevice(f);
  assert.deepEqual(k.keymap[3].slice(8, 16), media);
  assert.deepEqual(k.keymap[4].slice(8, 16), arrows);
  assert.deepEqual(k.keymap[3].slice(0, 8), Array(8).fill(1));
  assert.equal(k.keymap[0][8], 0x7E1E);
}
assert.equal(v.parseKeycode('TD(2)'), 0x5702);
v.useFirmware(false);
assert.equal(v.nameOf(0x7E41), 'PKC_TGL_VERT_SCRL');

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
assert.equal(await v.readItem(cdev, { type: 'toggle', content: ['id_none', 0, 99] }), 0);
{ // request bytes: [cmd, channel, value id, index bytes..., value]
  const sent = []; const spy = { cmd: async r => { sent.push([...r]); return cdev.cmd(r); } };
  await v.writeItem(spy, { type: 'range', options: [0, 255], content: ['id_x', 0, 130, 7] }, 5);
  assert.deepEqual(sent[0].slice(0, 5), [0x07, 0, 130, 7, 5]);
  assert.deepEqual(sent[1], [0x09, 0, 130]);
}
await assert.rejects(v.readItem(dev, tog)); // stock refuses custom get
assert.equal(v.menuItems([{ content: [{ content: [tog, rng1] }, { content: [kc] }] }]).length, 3);

// showIf
const vals = { id_dpi_as_slider: 1, id_feature_sniper: 1, id_firmware_version: 2 };
assert.equal(v.showIf('{id_dpi_as_slider} == 1 && {id_feature_sniper} == 1', vals), true);
assert.equal(v.showIf('{id_dpi_as_slider} == 0 && {id_firmware_version} < 2', vals), false);
assert.equal(v.showIf('{id_firmware_version} < 2 || ({id_firmware_version} >= 2 && {id_unknown} == 1)', vals), false);
assert.equal(v.showIf('{id_unknown} == 0', new Map()), true);
assert.equal(v.showIf('alert(1)', vals), true);
assert.equal(v.showIf('{id_dpi_as_slider} == 1; process', vals), true);
assert.equal(v.showIf(undefined, vals), true);

// backup -> restore
const stockBackup = { layers: [[0xD1, 'KC_A', 0xD5, 0, 0, 0, 0, 0x5262]], custom: false };
assert.equal(v.restorePlan(stockBackup, 3, 8).length, 8);
assert.deepEqual(v.restorePlan(stockBackup, 3, 8)[1], [0, 0, 1, 4]);
const customBackup = { codes: [Array.from({ length: 24 }, (_, i) => i === 10 ? 0x7E41 : i + 2)], custom: true };
assert.equal(v.restorePlan(customBackup, 1, 8).length, 8); // only row 0 fits stock
assert.equal(v.restorePlan(customBackup, 3, 8).length, 24);
assert.deepEqual(v.restorePlan(customBackup, 3, 8)[10], [0, 1, 2, 0x7E41]);
assert.equal(v.restorePlan({ codes: [[0x7E44, 5, 6, 7, 8, 9, 10, 11]], custom: false }, 3, 8).length, 7); // stock-only user code dropped
assert.equal(v.restorePlan(stockBackup, 3, 0).length, 0);

assert.equal(v.parseKeycode('TD(3)'), 0x5703);
assert.equal(v.nameOf(0x5703), 'TD(3)');
assert.equal(v.labelOf(0x5703), 'Tap dance 3');

// m13: {{ and }} type literal braces, and survive a round trip
assert.deepEqual(v.macroToBytes('{{a}}'), [0x7B, 0x61, 0x7D]);
assert.deepEqual(v.macroToBytes('if (x) {{ y }}'), [...'if (x) { y }'].map(ch => ch.charCodeAt(0)));
assert.equal(v.bytesToMacro(v.macroToBytes('{{a}}{KC_B}')), '{{a}}{KC_B}');
assert.equal(v.bytesToMacro(v.macroToBytes('}}')), '}}');

// o1: bulk keymap (0x12/0x13) matches per-key reads and round trips, stock and custom
for (const [fake, rows] of [[new v.FakeAPlus(), 1], [new v.FakeAPlus({ custom: true }), 4]]) {
  const km = await v.readKeymap(fake, 8, rows);
  assert.equal(km.length, 8);
  assert.equal(km[0].length, rows * 8);
  for (const [l, i] of [[0, 3], [1, rows * 8 - 1], [7, 5]])
    assert.equal(km[l][i], (r => r[4] << 8 | r[5])(await v.check(fake, [0x04, l, i >> 3, i & 7])));
  km[2][rows * 8 - 1] = 0x1234; km[7][0] = 0xABCD; km[0][1] = 0x0106;
  await v.writeKeymap(fake, km);
  assert.deepEqual(await v.readKeymap(fake, 8, rows), km);
  assert.equal((await v.check(fake, [0x04, 7, 0, 0]))[5], 0xCD);
  assert.equal((await v.readDevice(fake)).keymap[2][rows * 8 - 1], 0x1234);
}
assert.equal(new v.FakeAPlus({ custom: true }).keymap[1].slice(0, 24).every(c => c === 1), true); // custom layer 1: rows 0-2 transparent
assert.equal(new v.FakeAPlus({ custom: true }).keymap[1].slice(24).every(c => c === 0), true); // row 3: KC_NO by default (cursor active)

// m2: replies must echo the command id (or 0xFF); stale ones are dropped
const hid = { sent: [], sendReport: async (_, b) => { hid.sent.push(b[0]); }, oninputreport: null };
const hd = new v.HidDev(hid);
const report = (...b) => hid.oninputreport({ data: new DataView(Uint8Array.from([...b, ...Array(32 - b.length).fill(0)]).buffer) });
let p = hd.cmd([0x04, 0, 0, 0]);
await new Promise(r => setTimeout(r, 0));
report(0x10, 1, 2); report(0x06, 3); report(0x04, 0, 0, 0, 0xAA); // late 0x10 and 0x06 echoes first
assert.equal((await p)[4], 0xAA);
p = hd.cmd([0x04, 0, 0, 1]); await new Promise(r => setTimeout(r, 0));
report(0xFF);
assert.equal((await p)[0], 0xFF);
p = hd.cmd([0x0B]); await new Promise(r => setTimeout(r, 0));
report(0x0B);
assert.equal((await p)[0], 0x0B);
report(0x0B); // no pending command: ignored without error

// m3: a flick/knob selection does not exist on a stock (1 row) device
assert.equal(v.clampSel(11, 1), 0);
assert.equal(v.clampSel(7, 1), 7);
assert.equal(v.clampSel(11, 3), 11);

// m6: custom backup restored on stock drops TD() as well as 0x7Exx user keys; same firmware keeps them
assert.deepEqual(v.restorePlan({ codes: [[0x5700, 0x5703, 0xD1, 0, 0, 0, 0, 0]], custom: true }, 1, 8).map(p => p[3]), [0xD1, 0, 0, 0, 0, 0]);
assert.equal(v.restorePlan({ codes: [[0x5700, 0xD1]], custom: true }, 3, 8).length, 2);

// m12 import aliases, m18 jiggler skipped with stable indexes, M1 fake bootloader reply
assert.equal(v.parseKeycode('KC_MS_BTN1'), 0xD1);
assert.equal(v.parseKeycode('KC_MS_WH_UP'), 0xD9);
assert.equal(v.parseKeycode('KC_MS_ACCEL2'), 0xDF);
assert.equal(v.parseKeycode('KC_MS_RIGHT'), 0xD0);
assert.equal(v.parseKeycode('CUSTOM(27)'), 0x7E1B);
v.useFirmware(true, [{ name: 'A' }, { name: 'Mouse Jiggler Toggle' }, { name: 'C' }]);
assert.equal(v.nameOf(0x7E02), 'C');
assert.throws(() => v.parseKeycode('Mouse Jiggler Toggle'));
v.useFirmware(false);
await assert.rejects(v.check(new v.FakeAPlus(), [0x0B]), { refused: true });
assert.equal((await v.check(new v.FakeAPlus({ custom: true }), [0x0B]))[0], 0x0B);
const rf = new v.FakeAPlus(); await v.writeKey(rf, 0, 0, 0, 4); await v.check(rf, [0x06]);
assert.equal((await v.readDevice(rf)).keymap[0][0], 0xD1); // 0x06 resets the keymap

// macro names: M0..M15, MACRO0..MACRO15, MACRO(0)..MACRO(15); malformed ones are rejected
for (const [s, code] of [['M0', 0x7700], ['m15', 0x770F], ['MACRO3', 0x7703], ['MACRO(3)', 0x7703], ['macro(15)', 0x770F]])
  assert.equal(v.parseKeycode(s), code, s);
for (const s of ['M3)', 'MACRO(3', 'M16', 'MACRO(16)', 'MACRO()', 'MACRO3)', 'M(3)'])
  assert.throws(() => v.parseKeycode(s), s);

// layer names follow the firmware
assert.deepEqual(v.layerNames(true).slice(0, 3), ['Base', 'Layer 1', 'Control']);
assert.deepEqual(v.layerNames(false).slice(0, 3), ['Right-hand', 'Left-hand', 'Control']);
assert.equal(v.layerNames(true).length, v.LAYERS);
assert.deepEqual(v.LAYER_NAMES, v.layerNames(false));

// FakeAPlus custom values are keyed by channel, id and index bytes, so slots do not overwrite each other
{
  const f = new v.FakeAPlus({ custom: true });
  const td = (i, fld) => ({ type: 'keycode', content: [`id_td${i}_${fld}`, 0, 140, i, fld] });
  const cbMask = i => ({ type: 'range', options: [0, 255], content: [`id_cb${i}_m`, 0, 141, i, 0] });
  const cbLayer = i => ({ type: 'dropdown', options: [['Global', 255], ['L0', 0], ['L1', 1]], content: [`id_cb${i}_l`, 0, 141, i, 1] });
  const cbOut = i => ({ type: 'keycode', content: [`id_cb${i}_o`, 0, 141, i, 2] });
  const col = i => ({ type: 'color', content: [`id_col${i}`, 0, 143, i] });
  const dpi = i => ({ type: 'range', options: [0, 120], content: [`id_dpi${i}`, 0, 31, i] });
  await v.writeItem(f, td(0, 0), 0x0106); await v.writeItem(f, td(0, 1), 0x0119); await v.writeItem(f, td(3, 0), 0xD9);
  await v.writeItem(f, cbMask(0), 0b00000101); await v.writeItem(f, cbLayer(0), 1); await v.writeItem(f, cbOut(0), 0x0106);
  await v.writeItem(f, col(5), 0x1234);
  assert.equal(await v.readItem(f, td(0, 0)), 0x0106);
  assert.equal(await v.readItem(f, td(0, 1)), 0x0119);
  assert.equal(await v.readItem(f, td(3, 0)), 0xD9);
  assert.equal(await v.readItem(f, td(1, 0)), 0);
  assert.equal(await v.readItem(f, cbMask(0)), 0b00000101);
  assert.equal(await v.readItem(f, cbLayer(0)), 1);
  assert.equal(await v.readItem(f, cbOut(0)), 0x0106);
  assert.equal(await v.readItem(f, cbMask(1)), 0);
  assert.equal(await v.readItem(f, cbLayer(1)), 255);
  assert.equal(await v.readItem(f, col(5)), 0x1234);
  assert.equal(await v.readItem(f, col(0)), 180 << 8 | 220); // seeded stock colour
  assert.equal(await v.readItem(f, col(9)), 240 << 8 | 250);
  assert.deepEqual(await Promise.all([0, 1, 2, 3, 4].map(i => v.readItem(f, dpi(i)))), [6, 9, 12, 16, 24]);
  await v.writeItem(f, dpi(2), 30);
  assert.deepEqual(await Promise.all([0, 1, 2, 3, 4].map(i => v.readItem(f, dpi(i)))), [6, 9, 30, 16, 24]);
  // reply layout matches the firmware: index bytes echoed, value after them
  const r = await v.check(f, [0x08, 0, 140, 0, 1]);
  assert.deepEqual([...r.slice(0, 7)], [0x08, 0, 140, 0, 1, 0x01, 0x19]);
  // seeded defaults (keymap.c eeconfig_init_aplus, aplus_dynamic.c dyn_defaults)
  const rng = (id, hi) => ({ type: 'range', options: [0, hi], content: ['x', 0, id] });
  assert.equal(await v.readItem(f, rng(121, 4)), 4);
  assert.equal(await v.readItem(f, rng(123, 32)), 2);
  assert.equal(await v.readItem(f, rng(124, 32)), 1);
  assert.equal(await v.readItem(f, rng(125, 2880)), 240);
  assert.equal(await v.readItem(f, rng(126, 2880)), 240);
  assert.equal(await v.readItem(f, rng(139, 120)), 45);
  assert.equal(await v.readItem(f, rng(129, 1000)), 40);
  assert.equal(await v.readItem(f, rng(142, 500)), 50);
  for (let i = 0; i < 16; i++) assert.equal(await v.readItem(f, { type: 'range', options: [100, 1000], content: ['t', 0, 140, i, 4] }), 200);
  for (let i = 1; i < 16; i++) assert.equal(await v.readItem(f, { type: 'dropdown', options: [['Global', 255], ['L0', 0]], content: ['l', 0, 141, i, 1] }), 255);
  // the real definition reads cleanly: every shared-free item answers, combos and tap dances start empty
  const def = JSON.parse(await (await import('node:fs/promises')).readFile(new URL('./firmware/aplus-viam.json', import.meta.url)));
  for (const it of v.menuItems(def.menus)) await v.readItem(f, it);
  assert.equal(await v.readItem(f, v.menuItems(def.menus).find(it => it.content[0] === 'id_ap_td0_term')), 200);
  // rotation: software orientation in 45 degree steps first, then the sensor's fine tilt (PMW_ROTATION_LIMIT 30)
  const rot = def.menus.flatMap(m => m.content).find(sec => sec.label === 'Rotation');
  const ori = rot.content[0];
  assert.deepEqual(ori.content, ['id_ap_orientation', 0, 132]);
  assert.equal(ori.type, 'dropdown');
  assert.deepEqual(ori.options.map(o => o[1]), [0, 1, 2, 3, 4, 5, 6, 7]);
  assert.equal(ori.options[4][0], '180° (Flipped)');
  assert.equal(await v.readItem(f, ori), 0);
  for (const [, n] of ori.options) { await v.writeItem(f, ori, n); assert.equal(await v.readItem(f, ori), n); }
  await v.writeItem(f, ori, 0);
  const rv = rot.content.find(it => it.content[0] === 'id_pointer_rotation_val');
  assert.equal(rv.type, 'range');
  assert.deepEqual(rv.options, [0, 30]);
  assert.ok(rot.content.some(it => it.content[0] === 'id_pointer_rotation_is_ccw'));
  // every collapsible Settings section in index.html names a real section
  const html = await (await import('node:fs/promises')).readFile(new URL('./index.html', import.meta.url), 'utf8');
  const collapse = eval(html.match(/const COLLAPSE_SECS = new Set\((\[[^\]]*\])\)/)[1]);
  const labels = new Set(def.menus.flatMap(m => m.content).map(sec => sec.label));
  assert.ok(collapse.length > 0);
  for (const name of collapse) assert.ok(labels.has(name), `COLLAPSE_SECS: no section "${name}"`);
  assert.equal(await v.readItem(f, v.menuItems(def.menus).find(it => it.content[0] === 'id_ap_version')), 10);
  // v4 settings: ids 133-135, shown only on A+ firmware v4, seeded with the firmware defaults
  const item = id => v.menuItems(def.menus).find(it => it.content[0] === id);
  for (const [id, vid, dflt] of [['id_ap_ds_timeout', 133, 30], ['id_ap_flick_window', 134, 15], ['id_ap_flick_ways', 135, 0]]) {
    const it = item(id);
    assert.equal(it.content[2], vid, id);
    assert.equal(it.showIf, '{id_ap_version} >= 4', id);
    assert.equal(v.valueSize(it), 1, id);
    assert.equal(await v.readItem(f, it), dflt, id);
    assert.equal(v.showIf(it.showIf, { id_ap_version: 3 }), false, id);
  }
  assert.deepEqual(item('id_ap_flick_ways').options.map(o => o[1]), [0, 1]);
  assert.equal(await v.readItem(f, item('id_dragscroll_enable_end_on_keypress')), 1);
  await v.writeItem(f, item('id_ap_ds_timeout'), 0);
  assert.equal(await v.readItem(f, item('id_ap_ds_timeout')), 0);
  // layers: idle exit 136 (default off)
  assert.equal(item('id_ap_layer_timeout').content[2], 136);
  assert.equal(item('id_ap_layer_timeout').showIf, '{id_ap_version} >= 4');
  assert.equal(await v.readItem(f, item('id_ap_layer_timeout')), 0);
  // v10 macOS scroll pace: id 139, 0..120 ms, default 45
  const pace = item('id_ap_mac_pace');
  assert.equal(pace.content[2], 139);
  assert.equal(pace.showIf, '{id_ap_version} >= 10');
  assert.equal(v.valueSize(pace), 1);
  assert.deepEqual(pace.options, [0, 120]);
  assert.equal(await v.readItem(f, pace), 45);
  assert.equal(v.showIf(pace.showIf, { id_ap_version: 9 }), false);
  assert.equal(v.showIf(pace.showIf, { id_ap_version: 10 }), true);
  // gesture tester (138): read-only, never saved in backups; no stroke until one is recorded
  assert.deepEqual(await v.readGesture(f), { seq: 0, dir: 255, dist: 0, armed: false, fourWay: false, primary: false });
  f.flick(2, 300, true, true);
  assert.deepEqual(await v.readGesture(f), { seq: 1, dir: 2, dist: 300, armed: true, fourWay: true, primary: false });
  f.flick(0, 120, false, false, true);
  assert.deepEqual(await v.readGesture(f), { seq: 2, dir: 0, dist: 120, armed: false, fourWay: false, primary: true });
  f.flick(255, 12);
  assert.deepEqual(await v.readGesture(f), { seq: 3, dir: 255, dist: 12, armed: false, fourWay: false, primary: false });
  assert.ok(!v.menuItems(def.menus).some(it => it.content[2] === 138));
}

// full backup: keymap, macros and every custom setting, round trip into a fresh device
{
  const def = JSON.parse(await (await import('node:fs/promises')).readFile(new URL('./firmware/aplus-viam.json', import.meta.url)));
  const items = v.menuItems(def.menus), item = id => items.find(it => it.content[0] === id);
  const readAll = async dev => { const m = new Map(); for (const it of items) m.set(it.content[0], await v.readItem(dev, it)); return m; };
  const src = new v.FakeAPlus({ custom: true });
  await v.writeItem(src, item('id_ap_ds_timeout'), 45);
  await v.writeItem(src, item('id_ap_flick_ways'), 1);
  await v.writeItem(src, item('id_ap_layer_timeout'), 20);
  const v10set = { id_ap_led_flags: 0x15, id_ap_combo_mirror: 0, id_ap_tapping_term: 1000, id_ap_quick_tap_term: 300,
    id_ap_taphold_flags: 5, id_ap_col15: 0x1122, id_ap_mac_pace: 60, id_ap_hc_move_thresh: 12, id_ap_hc_unblock_ms: 450,
    id_ap_hc_host0: v.packHostCfg({ mode: 0, liveRelease: true }), id_ap_hc_host7: v.packHostCfg({ mode: 2, ballAction: 1 }),
    id_ap_hc23_hold: 5, id_ap_hc23_triggers: 0x0100, id_ap_hc23_layer: 1, id_ap_hc23_out: 0x0106 };
  for (const [id, n] of Object.entries(v10set)) await v.writeItem(src, item(id), n);
  await v.writeItem(src, item('id_ap_td15_hold'), 0x0106);
  await v.writeItem(src, item('id_ap_combo15_mask'), 0b00100001);
  await v.writeItem(src, item('id_ap_combo15_layer'), 2);
  await v.writeItem(src, item('id_ap_combo15_out'), 0xD3);
  await v.writeItem(src, item('id_ap_col4'), 0x2040);
  await v.writeKey(src, 5, 1, 0, 0x7E47);
  const sd = await v.readDevice(src), svals = await readAll(src);
  const file = JSON.parse(JSON.stringify({ format: v.BACKUP_FORMAT, version: v.BACKUP_VERSION, custom: true,
    macros: ['hi'], layers: sd.keymap.map(l => l.map(v.nameOf)), settings: v.settingsSnapshot(def.menus, svals) }));
  assert.equal(v.validateBackup(file), file);
  assert.ok(!('id_ap_version' in file.settings) && !('id_dummy' in file.settings));
  assert.equal(file.settings.id_ap_ds_timeout, 45);
  assert.equal(file.settings.id_ap_combo15_mask, 0b00100001);
  assert.equal(file.settings.id_ap_combo15_layer, 2);
  assert.equal(file.settings.id_ap_hc23_triggers, 0x0100);
  const dst = new v.FakeAPlus({ custom: true }), dvals = await readAll(dst);
  const plan = v.settingsPlan(def.menus, file.settings, dvals);
  assert.equal(plan.skipped, 0);
  assert.equal(plan.length, 8 + Object.keys(v10set).length); // only the changed ones are written
  for (const [id, n] of Object.entries(v10set)) assert.equal(file.settings[id], n, id);
  // a v6-v9 backup still loads: retired wiggle, drag-action and KO/MBO ids are skipped and counted
  const old = v.settingsPlan(def.menus, { ...file.settings, id_gesture_action_v: 7, id_gesture_count: 2, id_ap_wiggle_layer: 3,
    id_dragscroll_dragact_a_up: 4, id_ap_ko0_trigger: 0x2A, id_ap_mbo0_hold: 0 }, dvals);
  assert.equal(old.skipped, 6);
  assert.equal(old.length, plan.length);
  for (const [it, n] of plan) await v.writeItem(dst, it, n);
  const rp = v.restorePlan(file, 3, 8);
  for (const [l, r, c, code] of rp) await v.writeKey(dst, l, r, c, code);
  assert.deepEqual(await readAll(dst), svals);
  assert.deepEqual((await v.readDevice(dst)).keymap, sd.keymap);
  assert.equal(v.settingsPlan(def.menus, { ...file.settings, id_from_newer_fw: 1 }, dvals).skipped, 1);
  // shared ids (DPI as slider vs dropdown) go after the setting that picks their item
  const sp = v.settingsPlan(def.menus, { 'id_dpi_presets[0]': 7, id_dpi_as_slider: 1 }, new Map());
  assert.deepEqual(sp.map(([it]) => it.content[0]), ['id_dpi_as_slider', 'id_dpi_presets[0]']);
  // schema validation
  for (const bad of [null, [], 'x', { layers: 3 }, { layers: [[1]], macros: [1] }, { layers: [[1]], settings: { a: -1 } },
    { layers: [[1]], settings: { a: 1.5 } }, { layers: [[1]], settings: [] }, { layers: [[1]], format: 'other' }, { layers: [[1]], version: 99 }])
    assert.throws(() => v.validateBackup(bad), JSON.stringify(bad));
  assert.ok(v.validateBackup({ layers: [['KC_A']] })); // plain VIA save file
}

// FakeAPlus custom control layer matches keymap.c _CONTROL (matrix order BL, TLL, TL, TR, TRR, BR, knob L, knob R)
assert.deepEqual(new v.FakeAPlus({ custom: true }).keymap[2],
  [0x7E1C, 0x7E00, 0x7E1D, 0x7E08, 0xAE, 0x5700, 0x5262, 0x5262, ...Array(8).fill(1), 0xAA, 0xA9, 0xAA, 0xA9, ...Array(12).fill(0)]);
v.useFirmware(true, JSON.parse(await (await import('node:fs/promises')).readFile(new URL('./firmware/aplus-viam.json', import.meta.url))).customKeycodes);
assert.deepEqual(new v.FakeAPlus({ custom: true }).keymap[2].slice(0, 6).map(v.nameOf), ['AP_HAND', 'DPI Config', 'AP_LED', 'Sniper A Tg', 'KC_MPLY', 'TD(0)']);
assert.equal(v.KEYS.filter(k => k.group === 'OS').length, 2 + 30); // OS_DESK_NEXT/PREV plus OS_*
assert.ok(v.KEYS.filter(k => k.group === 'Ploopy').every(k => !k.name.startsWith('OS_')));

// OS-aware tab, word and line keys: same order as keymap.c user_keycodes, from 0x7E4A
{
  const added = [['TAB_NEW', 'New tab'], ['TAB_NEXT', 'Next tab'], ['TAB_PREV', 'Prev tab'], ['TAB_CLOSE', 'Close tab'],
    ['WIN_CLOSE', 'Close window'], ['SEL_ALL', 'Select all'], ['DEL_WORD', 'Del word'], ['BSPC_WORD', 'Bspc word'],
    ['SEL_WORD', 'Select word'], ['WORD_LEFT', 'Word ←'], ['WORD_RIGHT', 'Word →'], ['SEL_WORD_L', 'Sel word ←'],
    ['SEL_WORD_R', 'Sel word →'], ['DEL_LINE', 'Del line →'], ['BSPC_LINE', 'Bspc line ←'], ['SEL_LINE', 'Select line'],
    ['LINE_START', 'Line start'], ['LINE_END', 'Line end'], ['SEL_LINE_L', 'Sel line ←'], ['SEL_LINE_R', 'Sel line →']];
  assert.equal(added.length, 20);
  added.forEach(([n, label], i) => {
    const code = 0x7E4A + i, name = 'OS_' + n;
    assert.equal(v.parseKeycode(name), code, name);
    assert.equal(v.nameOf(code), name);
    assert.equal(v.labelOf(code), label, name);
    assert.equal(v.isOsKeycode(code), true, name);
  });
  // the enum in keymap.c is the source of truth for names and order
  const keymapC = await (await import('node:fs/promises')).readFile(new URL('./firmware/keyboards/ploopyco/aplus_viam/keymaps/viam/keymap.c', import.meta.url), 'utf8');
  const names = keymapC.match(/OS_COPY = QK_USER_0,[\s\S]*?OS_SEL_LINE_R,/)[0].replace(' = QK_USER_0', '').match(/OS_\w+/g);
  assert.equal(names.length, v.OS_USER_LAST - v.OS_USER_FIRST + 1);
  names.forEach((n, i) => assert.equal(v.parseKeycode(n), v.OS_USER_FIRST + i, n));
  for (const code of [0x7E1D, 0x7E3F, 0x7E5E, 4]) assert.equal(v.isOsKeycode(code), false, String(code));
  assert.equal(v.parseKeycode('AP_SCROLL_MODE'), 0x7E5E);
  assert.equal(v.nameOf(0x7E5E), 'AP_SCROLL_MODE');
  assert.equal(v.labelOf(0x7E5E), 'Scroll mode');
  assert.equal(v.KEYS.find(k => k.code === 0x7E5E)?.group, 'Ploopy');
  assert.equal(v.tdSupports(0x7E5E), true);
  assert.equal(v.tdSupports(0x7E5E, 10), true);
  assert.equal(v.tdSupports(0x7E5E, 9), false);
  assert.equal(v.restorePlan({ custom: true, layers: [['AP_SCROLL_MODE']] }, 4, 8).map(x => x[3])[0], 0x7E5E);
}
// OS-aware keys work in tap dances; Hold-Chords (buttons, knobs, host modes) survive backup and restore
for (const code of [0x7E1E, 0x7E40, 0x7E4A, 0x7E5D]) assert.equal(v.tdSupports(code), true, String(code));
for (const k of v.KEYS.filter(k => k.group === 'Ploopy' || k.group === 'Special'))
  assert.equal(v.tdSupports(k.code), k.code > 1 && v.tdIndex(k.code) < 0, k.name);
for (const code of [0x4104, 0x2204, 0x5021, 0x5242, 0x5282, 0x52A2, 0x52C2, 0x52E2, 0x56F0, 0x5700, 0x7700, 0x770F, 0x7E07, 0x7C01]) {
  assert.ok(v.tdSupports(code), String(code));
  assert.equal(v.tdSupports(code, 7), false, String(code));
}
assert.deepEqual(v.unpackHostCfg(v.packHostCfg({ mode: 1, liveRelease: true, ballAction: 2 })), { mode: 1, liveRelease: true, ballAction: 2 });
assert.deepEqual(v.unpackHostCfg(0b11111), { mode: 0, liveRelease: true, ballAction: 0 });
{ // Hold-Chords using OS-aware keys, knob triggers and tap dances survive a full backup and restore
  const def = JSON.parse(await (await import('node:fs/promises')).readFile(new URL('./firmware/aplus-viam.json', import.meta.url)));
  const items = v.menuItems(def.menus), item = id => items.find(it => it.content[0] === id);
  const readAll = async dev => { const m = new Map(); for (const it of items) m.set(it.content[0], await v.readItem(dev, it)); return m; };
  const want = { id_ap_hc0_hold: 0, id_ap_hc0_triggers: 0b100, id_ap_hc0_out: 0x5703,
    id_ap_hc1_hold: 4, id_ap_hc1_triggers: 0x0400, id_ap_hc1_out: 0x7E4B,
    id_ap_hc_host0: v.packHostCfg({ mode: 1 }), id_ap_hc_host4: v.packHostCfg({ mode: 2, ballAction: 1 }),
    id_ap_hc_move_thresh: 8, id_ap_hc_unblock_ms: 300,
    id_ap_td2_tap: 0x7E4A, id_ap_td2_hold: 0x7E07, id_ap_td2_dtap: 0x770F, id_ap_td2_taphold: 0x7C01 };
  const src = new v.FakeAPlus({ custom: true }), dst = new v.FakeAPlus({ custom: true });
  for (const [id, n] of Object.entries(want)) await v.writeItem(src, item(id), n);
  await v.writeKey(src, 0, 0, 1, 0x7E59);
  const sd = await v.readDevice(src);
  const file = JSON.parse(JSON.stringify({ format: v.BACKUP_FORMAT, version: v.BACKUP_VERSION, custom: true,
    layers: sd.keymap.map(l => l.map(v.nameOf)), settings: v.settingsSnapshot(def.menus, await readAll(src)) }));
  assert.equal(file.layers[0][1], 'OS_SEL_LINE');
  for (const [it, n] of v.settingsPlan(def.menus, v.validateBackup(file).settings, await readAll(dst))) await v.writeItem(dst, it, n);
  const rp = v.restorePlan(file, 4, 8);
  assert.equal(rp.skipped, 0);
  for (const [l, r, c, code] of rp) await v.writeKey(dst, l, r, c, code);
  const got = await readAll(dst);
  for (const [id, n] of Object.entries(want)) assert.equal(got.get(id), n, id);
  assert.equal((await v.readDevice(dst)).keymap[0][1], 0x7E59);
  // v9 backup importing retired KO/MBO keys skips them cleanly without error
  const v9p = v.settingsPlan(def.menus, { ...file.settings, id_ap_ko0_trigger: 0x2A, id_ap_ko0_replacement: 0x4C,
    id_ap_mbo0_hold: 0, id_ap_mbo0_triggers: 4, id_ap_mbo0_out: 0x7E4A }, await readAll(dst));
  assert.equal(v9p.skipped, 5);
  // v10 Hold-Chord and macOS scroll pace settings are skipped cleanly when restoring onto a v9 device
  const v10OnV9 = v.settingsPlan(def.menus, { id_ap_hc0_hold: 0, id_ap_hc0_triggers: 4, id_ap_hc0_out: 0x7E4A, id_ap_mac_pace: 60, id_ap_combo_term: 65 },
    new Map([['id_ap_version', 9], ['id_ap_combo_term', 50]]));
  assert.equal(v10OnV9.skipped, 4);
  assert.deepEqual(v10OnV9.map(([it, val]) => [it.content[0], val]), [['id_ap_combo_term', 65]]);
  assert.equal(v.settingsPlan(def.menus, { id_ap_hc0_hold: 0, id_ap_hc0_triggers: 4, id_ap_hc0_out: 0x7E4A, id_ap_mac_pace: 60 },
    new Map([['id_ap_version', 10]])).skipped, 0);
}

// restorePlan: unknown cross-firmware names are skipped and counted, not thrown
{
  // stock backup (VIA names) into custom: PKC_* is unknown on custom
  const sb = { layers: [['MS_BTN1', 'PKC_DRAG_SCROLL', 'KC_A', 'PKC_GESTURE', 0, 0, 0, 'TG(2)']], custom: false };
  const p = v.restorePlan(sb, 3, 8);
  assert.equal(p.length, 6); assert.equal(p.skipped, 2);
  assert.deepEqual(p.map(x => x[3]), [0xD1, 4, 0, 0, 0, 0x5262]);
  // custom backup into stock: AP_*/OS_* unknown on stock, TD() dropped as foreign
  v.useFirmware(false);
  const cb = { layers: [['MS_BTN1', 'AP_FLICK', 'OS_COPY', 'TD(0)', 'AP_SCROLL_MODE', 'KC_B', 'NOT_A_KEY', 'KC_C']], custom: true };
  const q = v.restorePlan(cb, 1, 8);
  assert.deepEqual(q.map(x => x[3]), [0xD1, 5, 6]); assert.equal(q.skipped, 5);
  // VIA file without a custom flag: only unknown names are skipped
  const vf = v.restorePlan({ layers: [['KC_A', 'BOGUS', 0x7E44]] }, 1, 8);
  assert.equal(vf.length, 2); assert.equal(vf.skipped, 1);
  assert.equal(v.restorePlan(stockBackup, 3, 8).skipped, 0);
}
v.useFirmware(false);

// FW v7: left-hand mirror
assert.deepEqual([0, 1, 2, 3, 4, 5, 6, 7].map(v.mirrorCol), [5, 4, 3, 2, 1, 0, 7, 6]);
assert.equal(v.mirrorMask(0b00000001), 0b00100000);
assert.equal(v.mirrorMask(0b01000010), 0b10010000);
for (let n = 0; n < 256; n++) assert.equal(v.mirrorMask(v.mirrorMask(n)), n);
assert.equal(v.mirrorTriggerMask(0x0101), 0x0420);
assert.equal(v.mirrorTriggerMask(0x0200), 0x0800);
for (let n = 0; n < 4096; n++) assert.equal(v.mirrorTriggerMask(v.mirrorTriggerMask(n)), n);
// the left-hand diagram mirrors button positions exactly
v.BUTTONS.forEach((b, c) => { const o = v.BUTTONS[v.mirrorCol(c)]; assert.deepEqual([o.x, o.y, o.w, o.h], [4.75 - b.x - b.w, b.y, b.w, b.h], b.label); });
assert.deepEqual([v.HC_COUNT, v.HOST_COUNT, v.COLOUR_COUNT, v.HC_UNUSED], [24, 8, 16, 255]);

// FW v10 definition and VIA ids 143-148, 151-154: wire sizes match keymap.c / aplus_dynamic.c
{
  const def = JSON.parse(await (await import('node:fs/promises')).readFile(new URL('./firmware/aplus-viam.json', import.meta.url)));
  const items = v.menuItems(def.menus), ids = new Set(items.map(it => it.content[2]));
  for (const gone of [11, 12, 13, 137, 61, 62, 63, 64, 65, 66, 67, 68, 149, 150]) assert.ok(!ids.has(gone), `retired id ${gone}`);
  for (const id of [70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 85, 86, 87, 239, 243, 244, 246]) assert.ok(!ids.has(id));
  const delay = items.find(it => it.content[0] === 'id_taskswitch_delay');
  assert.deepEqual(delay.options, [0, 10000]);
  const demo = new v.FakeAPlus({ custom: true });
  assert.equal(await v.readItem(demo, delay), 900);
  for (const ms of [1799, 0, 10000]) {
    await v.writeItem(demo, delay, ms);
    assert.equal(await v.readItem(demo, delay), ms);
  }
  for (const id of [144, 145, 146, 147, 148, 151, 152, 153, 154]) assert.ok(ids.has(id), `id ${id}`);
  assert.equal(items.filter(it => it.content[2] === 143).length, v.COLOUR_COUNT);
  assert.equal(items.filter(it => it.content[2] === 151).length, v.HC_COUNT * 4);
  assert.equal(items.filter(it => it.content[2] === 152).length, v.HOST_COUNT);
  assert.equal(items.filter(it => it.content[2] === 153).length, 1);
  assert.equal(items.filter(it => it.content[2] === 154).length, 1);
  assert.deepEqual(def.customKeycodes.slice(11, 13).map(k => [k.title, k.shortName]), [['(unused)', '-'], ['(unused)', '-']]);
  v.useFirmware(true, def.customKeycodes);
  assert.ok(![0x7E0B, 0x7E0C].some(code => v.KEYS.some(k => k.code === code)), 'retired keys hidden');
  for (const n of [1, 2, 3, 4, 5, 6, 11, 12, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26]) {
    assert.ok(!v.KEYS.some(k => k.code === 0x7E00 + n));
    assert.ok(!v.tdSupports(0x7E00 + n));
  }
  const legacy = v.restorePlan({custom:true, layers:[['Better DragSc Toggle', 'Task Switch Next', 0x7E06, 0x7E10, 0x7E1A]]}, 4, 8);
  assert.deepEqual(legacy.map(x => x[3]), [0x5700, 0x7E45, 0x7E46]);
  assert.equal(legacy.skipped, 2);
  const migration = v.settingsPlan(def.menus, {id_ap_td0_hold: 0x7E02, id_ap_combo0_out: 0x7E05, id_ap_hc0_out: 0x7E16, id_ap_mbo0_out: 0x7E4A}, new Map());
  assert.deepEqual(migration.map(x => x[1]), [0x5700, 0x7E45]);
  assert.equal(migration.skipped, 2);
  assert.equal(v.labelOf(0x7E0D), 'Rotate-'); // later slots keep their numbers
  v.useFirmware(false);
  const size = (id, field) => id === 143 || id === 146 || id === 147 || id === 154 || (id === 151 && (field === 1 || field === 3)) ? 2 : 1;
  const f = new v.FakeAPlus({ custom: true }), wrote = new Map();
  let n = 0;
  for (const it of items.filter(i => i.content[2] >= 143 && i.content[2] <= 154)) {
    const [name, , id, , field] = it.content;
    assert.equal(v.valueSize(it), size(id, field), name);
    const val = size(id, field) === 2 ? 0x0100 + n++ : 1;
    await v.writeItem(f, it, val);
    wrote.set(it, val);
  }
  for (const [it, val] of wrote) assert.equal(await v.readItem(f, it), val, it.content[0]); // no slot overwrote another
  const fresh = new v.FakeAPlus({ custom: true }), get = name => v.readItem(fresh, items.find(it => it.content[0] === name));
  for (const [name, dflt] of [['id_ap_led_flags', 0x3F], ['id_ap_combo_mirror', 1], ['id_ap_tapping_term', 200], ['id_ap_quick_tap_term', 120],
    ['id_ap_taphold_flags', 0], ['id_ap_hc_move_thresh', 6], ['id_ap_hc_unblock_ms', 0], ['id_ap_hc_host0', 1], ['id_ap_hc_host1', 2],
    ['id_ap_hc0_hold', 255], ['id_ap_hc23_layer', 255], ['id_ap_col15', 255]])
    assert.equal(await get(name), dflt, name);
}

// tap dance slot helpers (buttons, combos and hold-chords share the 16 slots)
assert.equal(v.tdIndex(0x5700), -1);
for (let i = 0; i < 16; i++) assert.equal(v.tdIndex(0x5701 + i), i);
for (const code of [0x5711, 0, 4, 0x5262, 0x7E1B]) assert.equal(v.tdIndex(code), -1, String(code));
for (const code of [4, 0x0106, 0xD1, 0xA9, 0xD9, 0x5222, 0x5262, 0x5201, 0x7E1B]) assert.equal(v.tdSupports(code), true, String(code));
for (const code of [0, 1, 0x5701, 0x5710, 0x7710, 0x7E04, 0x7E0B, 0x7E0C, 0x7E20, 0xFFFF]) assert.equal(v.tdSupports(code), false, String(code));
{
  const km = [[0, 0]], vals = new Map();
  assert.equal(v.tdUsedCount(km, vals), 0);
  assert.equal(v.tdNextFree(km, vals), 0);
  vals.set('id_ap_combo0_out', 0x5701);
  assert.deepEqual([v.tdRefCount(km, vals, 0), v.tdUsedCount(km, vals), v.tdNextFree(km, vals)], [1, 1, 1]);
  assert.equal(v.tdHasData(vals, 0), false);
  assert.equal(v.tdHasData(undefined, 0), false);
  assert.equal(v.tdRefCount(km, { id_ap_combo0_out: 0x5701 }, 0), 1); // plain object works too
  km[0][0] = 0x5701;
  assert.equal(v.tdRefCount(km, vals, 0), 2);
  km[0][0] = 4;
  assert.equal(v.tdRefCount(km, vals, 0), 1);
  vals.set('id_ap_combo0_out', 0);
  assert.equal(v.tdRefCount(km, vals, 0), 0);
  vals.set('id_ap_hc0_out', 0x5702);
  assert.equal(v.tdRefCount(km, vals, 1), 1);
  const full = [Array.from({ length: 8 }, (_, i) => 0x5701 + i)];
  const fvals = Object.fromEntries(Array.from({ length: 8 }, (_, i) => [`id_ap_combo${i}_out`, 0x5709 + i]));
  assert.equal(v.tdUsedCount(full, fvals), 16);
  assert.equal(v.tdNextFree(full, fvals), -1);
}
{ // a combo that sends TD(2) survives a full backup and restore
  const def = JSON.parse(await (await import('node:fs/promises')).readFile(new URL('./firmware/aplus-viam.json', import.meta.url)));
  const items = v.menuItems(def.menus), item = id => items.find(it => it.content[0] === id);
  const readAll = async dev => { const m = new Map(); for (const it of items) m.set(it.content[0], await v.readItem(dev, it)); return m; };
  const want = { id_ap_combo0_mask: 0b11, id_ap_combo0_out: 0x5702, id_ap_td1_tap: 4, id_ap_td1_hold: 0x0106,
    id_ap_td1_dtap: 0xD1, id_ap_td1_taphold: 0x5222, id_ap_td1_term: 350 };
  const src = new v.FakeAPlus({ custom: true }), dst = new v.FakeAPlus({ custom: true });
  for (const [id, n] of Object.entries(want)) await v.writeItem(src, item(id), n);
  const file = JSON.parse(JSON.stringify({ layers: [['KC_A']], settings: v.settingsSnapshot(def.menus, await readAll(src)) }));
  const plan = v.settingsPlan(def.menus, v.validateBackup(file).settings, await readAll(dst));
  for (const [it, n] of plan) await v.writeItem(dst, it, n);
  const got = await readAll(dst);
  for (const [id, n] of Object.entries(want)) assert.equal(got.get(id), n, id);
}

console.log('ok');
