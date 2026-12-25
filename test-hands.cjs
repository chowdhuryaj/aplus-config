// Optional browser regression: in either hand, every button and knob on the page is the one under the finger.
// Same setup as test-chords.cjs. SHOTS=<folder> saves screenshots of left-hand mode.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { chromium } = require('playwright');

const across = [5, 4, 3, 2, 1, 0, 7, 6]; // the button on the other side, written out here
const NAMES = ['Bottom left', 'Top left outer', 'Top left', 'Top right', 'Top right outer', 'Bottom right', 'Knob left', 'Knob right'];
const TURNS = ['Left knob up', 'Left knob down', 'Right knob up', 'Right knob down'], CHORD_TURNS = ['Knob L ↑', 'Knob L ↓', 'Knob R ↑', 'Knob R ↓'];
const letter = i => String.fromCharCode(65 + i); // key i of the test keymap types this
const KEYMAP = [...Array(12).keys()].map(i => 4 + i).concat(Array(4).fill(0));

async function check(browser, ver, mirror, left, width) {
  const page = await browser.newPage({viewport:{width,height:900}}), errors = [];
  page.setDefaultTimeout(4000);
  page.on('pageerror', e => errors.push(e.message));
  await page.route('**/*', route => {
    const file = new URL(route.request().url()).pathname.slice(1) || 'index.html';
    if (!['index.html','via.js','firmware/aplus-viam.json'].includes(file)) return route.abort();
    let body = fs.readFileSync(path.join(__dirname,file),'utf8');
    if (file === 'via.js') body = body.replace("set('0,130', 24)", `set('0,130', ${ver})`).replace("set('0,145', 1)", `set('0,145', ${mirror})`)
      .replace("set('0,127', 0); set('0,128', 0);", "set('0,127', 1); set('0,128', 0);").replace(/return \[\[0xD1, 0xD4.*\]\];/, `return [${JSON.stringify(KEYMAP)}];`);
    if (file === 'index.html') body = body.replace('let chordUse = null,', 'window.demo = () => dev;\nlet chordUse = null,');
    return route.fulfill({contentType:file.endsWith('.js') ? 'text/javascript' : file.endsWith('.json') ? 'application/json' : 'text/html', body});
  });
  await page.goto('https://demo.test/?demo=custom');
  const tab = name => page.locator('#pages button', {hasText:new RegExp(`^${name}$`)}), info = () => page.locator('#info').innerText();
  const text = sel => page.locator(sel).innerText().then(t => t.replace(/\s+/g, ' ')), key = name => page.locator('#keylist button', {hasText:new RegExp(`^${name}$`)}).first().click();
  await tab('Keys').waitFor();
  // The hand is switched on the A+, not in the page: the page follows.
  if (left) { await page.evaluate(() => demo().values.set('0,120', [1])); await page.locator('#handnote:not(.hidden)').waitFor(); }
  const swapped = left, chordSwapped = left && (ver >= 24 || mirror); // what the firmware does (checked in test_hands.sh)
  const keyOf = p => swapped ? across[p] : p, turnOf = k => swapped ? k ^ 2 : k, bitOf = p => chordSwapped ? across[p] : p, turnBit = k => chordSwapped ? k ^ 2 : k;
  const values = id => page.evaluate(id => demo().values.get(id), id), keymap = () => page.evaluate(() => demo().keymap[0]);

  // Keys: click where the button is, read its name and key, then give it a new one.
  await page.locator('#advbar input').uncheck({force:true});
  for (let p = 0; p < 8; p++) {
    await page.locator(`.dev-btn[data-col="${p}"]`).click();
    assert.match(await info(), new RegExp(`^${NAMES[p]}: KC_${letter(keyOf(p))} `));
  }
  for (let k = 0; k < 4; k++) {
    await page.locator('.btn.vk').nth(k).click();
    assert.match(await info(), new RegExp(`^${TURNS[k]}: KC_${letter(8 + turnOf(k))} `), 'knob dock');
    assert.equal(await page.locator(`.knob-arc[data-k="${k}"].arc-on`).count(), 1);
    assert.match(await text('.btn.vk >> nth=' + k), new RegExp(`${letter(8 + turnOf(k))}$`));
  }
  await key('Z');
  assert.equal((await keymap())[8 + turnOf(3)], 0x1D);
  assert.match(await page.locator('#status').innerText(), /Saved: Right knob down = Z/);
  await page.evaluate(i => { demo().keymap[0][i] = 4 + i; }, 8 + turnOf(3));
  await page.locator('#advbar input').check({force:true}); // knob order on the desk: L up, L down, R up, R down
  await page.locator('.btn.vk').first().click();
  for (let k = 0; k < 4; k++) { assert.match(await info(), new RegExp(`^${TURNS[k]}:`)); await key(letter(8 + turnOf(k))); }
  assert.deepEqual(await keymap(), KEYMAP);

  // Hold-Chords: hold p, press q or turn a knob. The slot holds what the firmware will look for.
  await tab('Hold-Chords').click();
  assert.equal(await page.getByText('Mirror in left-hand mode').count(), ver >= 24 ? 0 : 1);
  let slot = 0;
  for (const [p, q] of [[1, 0], [3, 2], [7, 5], [5, 6]]) for (const k of [null, 0, 3]) {
    await tab('Hold-Chords').click();
    await page.locator('.hc-host').getByText(NAMES[p], {exact:true}).click();
    if (k == null) await page.locator(`.dev-btn[data-col="${q}"]`).click(); else await page.locator('.btn.vk').nth(k).click();
    await key('Y');
    const name = k == null ? NAMES[q] : CHORD_TURNS[k];
    assert.equal((await values(`0,151,${slot},0`))[0], bitOf(p));
    const t = await values(`0,151,${slot},1`);
    assert.equal(t[0] << 8 | t[1], k == null ? 1 << bitOf(q) : 1 << (8 + turnBit(k)), `${NAMES[p]} + ${name}`);
    await tab('Hold-Chords').click();
    await page.locator('#hc-mappings-tab').click();
    assert.ok((await text('#hc-mappings')).includes(`Hold ${NAMES[p]} + ${name} → Y`), `${NAMES[p]} + ${name}`);
    await page.locator('#hc-editor-tab').click();
    slot++;
  }

  // Combos: named by where they are, stored as the firmware sees them.
  await page.locator('#hc-combos-tab').click();
  const option = async p => (await page.getByLabel('Combo button 1').locator('option').allInnerTexts()).find(t => t.startsWith(NAMES[p] + ' ('));
  assert.equal(await option(0), `${NAMES[0]} (${letter(keyOf(0))})`);
  await page.getByLabel('Combo button 1').selectOption({label:await option(0)});
  await page.getByLabel('Combo button 2').selectOption({label:await option(2)});
  await page.getByRole('button', {name:'Add combo'}).click();
  await key('X');
  assert.equal((await values('0,169,0,0'))[0], 1 << bitOf(0) | 1 << bitOf(2));
  assert.match(await text('#hc-combos .combo-card'), new RegExp(`${NAMES[0]} \\+ ${NAMES[2]} → X|${NAMES[2]} \\+ ${NAMES[0]} → X`));

  // Settings: Reverse belongs to the keys from v24 on, to the knob itself before. The demo has the first one on.
  await tab('Settings').click();
  const on = await page.locator('#settingsbox label.srow', {hasText:/^Reverse (left|right) knob$/}).evaluateAll(l => l.filter(e => e.querySelector('input').checked).map(e => e.innerText.trim()));
  assert.deepEqual(on, [ver >= 24 && left ? 'Reverse right knob' : 'Reverse left knob']);

  // Keymap overlay and layer names.
  await page.locator('#map-toggle').click();
  const base = page.locator('#live-map .map-grid > div').first(), caps = await base.locator('.map-cap title').allTextContents();
  for (let p = 0; p < 8; p++) assert.ok(caps.includes(`${NAMES[p]} · ${letter(keyOf(p))}`), caps.join());
  assert.deepEqual((await base.locator('.map-turns > div').allInnerTexts()).map(t => t.replace(/\s+/g, ' ').slice(-1)), [0, 1, 2, 3].map(k => letter(8 + turnOf(k))));
  const held = page.locator('#live-map .map-grid > div', {has:page.locator('.map-title', {hasText:/^Top left outer$/})});
  assert.ok((await held.locator('.map-cap title').allTextContents()).includes('Bottom left · Y'));
  assert.deepEqual((await held.locator('.map-turns > div').allInnerTexts()).map(t => /Y$/.test(t.trim())), [true, false, false, true]);
  if (process.env.SHOTS && left && ver >= 24) await page.screenshot({path:path.join(process.env.SHOTS, `left-overlay-${width}.png`)});
  await page.locator('#map-rename').click();
  await page.getByRole('textbox', {name:'Top left outer', exact:true}).fill('Mine');
  await page.getByRole('button', {name:'Save names'}).click();
  assert.equal(JSON.parse(await page.evaluate(() => localStorage.getItem('aplus-hold-names')))[bitOf(1)], 'Mine');
  await page.keyboard.press('Escape');

  // Macros and Test point at the same places.
  await tab('Macros').click();
  await page.locator('#m-map .vk').nth(2).click();
  assert.match(await text('#m-target'), new RegExp(`^Right knob up · ${letter(8 + turnOf(2))}`));
  await tab('Test').click();
  for (let p = 0; p < 8; p++) {
    await page.evaluate(p => { demo().pressed = 1 << p; }, p);
    await page.locator(`.dev-btn.down[data-col="${p}"]`).waitFor();
    assert.equal(await page.locator('.dev-btn.down').count(), 1);
  }
  await page.evaluate(() => { demo().pressed = 0; });
  if (process.env.SHOTS && left && ver >= 24) for (const [t, n] of [['Keys', 'keys'], ['Hold-Chords', 'chords']]) { await tab(t).click(); await page.screenshot({path:path.join(process.env.SHOTS, `left-${n}-${width}.png`), fullPage:true}); }
  assert.deepEqual(errors, []);
  await page.close();
}

(async () => {
  const browser = await chromium.launch({channel:'chrome'});
  const cases = [[24, 1, 0, 1240], [24, 1, 1, 1240], [24, 0, 1, 390], [22, 1, 0, 1240], [22, 1, 1, 1240], [22, 0, 1, 1240]];
  const failed = (await Promise.all(cases.map(([ver, mirror, left, width]) => check(browser, ver, mirror, left, width).then(() => '', e =>
    `v${ver}, option ${mirror ? 'on' : 'off'}, ${left ? 'left' : 'right'} hand, ${width} px: ${e.stack.split('\n').slice(0, 12).join('\n')}`)))).filter(Boolean);
  await browser.close();
  if (failed.length) throw new Error(failed.join('\n\n'));
  console.log('Every button and knob is where the page says, in both hands');
})().catch(e => { console.error(e); process.exit(1); });
