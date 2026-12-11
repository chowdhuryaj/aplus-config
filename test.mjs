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

// custom firmware: detection, 3 rows, round trip, key names switch with firmware
const cdev = new v.FakeAPlus({ custom: true });
assert.equal(await v.detectCustom(cdev), 120);
assert.equal(await v.detectCustom(dev), 0);
let c = await v.readDevice(cdev);
assert.equal(c.custom, true);
assert.equal(c.keymap[0].length, 24);
assert.equal(c.keymap[0][8 + 1], 0x7E41);
assert.equal(c.keymap[0][16], 0xD9);
assert.equal(c.keymap[0][3], 0x5700);
await v.writeKey(cdev, 1, 2, 3, 0x0106);
await v.writeKey(cdev, 1, 0, 3, 0x0107);
c = await v.readDevice(cdev, 3);
assert.equal(c.keymap[1][19], 0x0106);
assert.equal(c.keymap[1][3], 0x0107);
assert.equal((await v.readDevice(cdev, 1)).keymap[0].length, 8);
v.useFirmware(true, [{ name: 'DPI Config', title: 'DPI Config', shortName: 'DPI' }]);
assert.equal(v.nameOf(0x7E00), 'DPI Config');
assert.equal(v.labelOf(0x7E00), 'DPI');
assert.equal(v.nameOf(0x7E41), 'OS_PASTE');
assert.equal(v.parseKeycode('OS_COPY'), 0x7E40);
assert.equal(v.labelOf(0x5700), 'Drag scroll');
assert.equal(v.KEYS.filter(k => k.group === 'Ploopy').length, 1 + 6 + 8);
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
for (const [fake, rows] of [[new v.FakeAPlus(), 1], [new v.FakeAPlus({ custom: true }), 3]]) {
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
assert.equal(new v.FakeAPlus({ custom: true }).keymap[1].every(c => c === 1), true); // custom layer 1: transparent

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

console.log('ok');
