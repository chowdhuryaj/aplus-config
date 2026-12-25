// Optional browser regression: editing a Hold-Chord never loses the hold button.
// Run with Playwright and Chrome installed. Uses the in-page demo, no device access.
const assert = require('node:assert/strict');
const path = require('node:path');
const { chromium } = require('playwright');

(async () => {
  const browser = await chromium.launch({channel:'chrome'});
  for (const [width, old] of [[1240], [390], [1240, true]]) { // old: the demo reports firmware v21
    const page = await browser.newPage({viewport:{width,height:900}});
    page.setDefaultTimeout(4000);
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    await page.route('**/*', route => {
      const file = new URL(route.request().url()).pathname.slice(1) || 'index.html';
      if (!['index.html','via.js','firmware/aplus-viam.json'].includes(file)) return route.abort();
      if (old && file === 'via.js') return route.fulfill({contentType:'text/javascript',
        body:require('node:fs').readFileSync(path.join(__dirname,file),'utf8').replace("set('0,130', 22)", "set('0,130', 21)")});
      if (file === 'index.html') return route.fulfill({contentType:'text/html', // lets the test set demo counts
        body:require('node:fs').readFileSync(path.join(__dirname,file),'utf8').replace('let chordUse = null,', 'window.demoUse = l => l.forEach(([i, n]) => { dev.chordUse.uses[i] = n; });\nlet chordUse = null,')});
      return route.fulfill({path:path.join(__dirname,file)});
    });
    await page.goto('https://demo.test/?demo=custom');
    const tab = name => page.locator('#pages button', {hasText:new RegExp(`^${name}$`)});
    const tabs = () => page.locator('#pages button.on').allTextContents();
    const btn = col => page.locator(`.dev-btn[data-col="${col}"]`);
    const key = name => page.locator('#keylist button', {hasText:new RegExp(`^${name}$`)}).click();
    const lockKey = async () => { await page.locator('#keyfilter').fill('click lock'); await key('Click lock'); };
    const banner = () => page.locator('#tdbar .chord-line').innerText().then(t => t.replace(/\s+/g,' '));
    const hint = () => page.locator('#diaghint').innerText().then(t => t.replace(/\s+/g,' '));
    const board = col => page.locator(`.dev-lbl[data-col="${col}"]`).innerText();

    await tab('Keys').click();
    const normal = await board(2);
    // All five mouse hosts reserve ball movement, including inside a nested path.
    const host = name => page.locator('.hc-host').getByText(name, {exact:true}).click();
    const compass = page.locator('.ball-dir');
    await tab('Hold-Chords').click();
    for (const name of ['Bottom left', 'Top left outer', 'Top left', 'Top right outer', 'Bottom right']) {
      await host(name);
      assert.equal(await compass.count(), 0);
      assert.equal(await page.locator('#hcbox [data-trig="4096"]').count(), 0);
      assert.match(await page.locator('#hcbox').innerText(), /Ball gestures are disabled because/);
    }
    await host('Bottom left');
    await btn(1).click();
    assert.deepEqual(await tabs(), ['Hold-Chords']);
    assert.match(await banner(), /Hold Bottom left \+ Press Top left outer → pick a key/);
    assert.match(await board(0), /HOLD/i);
    assert.match(await board(1), /PRESS/i);

    // Auto-advance keeps the hold button and says what was saved.
    await key('A');
    assert.match(await page.locator('.hc-just').innerText(), /Saved Top left outer → A\. Still holding Bottom left\. Now editing Top left\./);
    assert.match(await banner(), /Hold Bottom left \+ Press Top left →/);
    assert.match(await board(1), /A/);

    // The board and knob dock change the trigger, not the hold button or a normal key.
    await btn(3).click();
    assert.match(await banner(), /Hold Bottom left \+ Press Top right →/);
    assert.equal(await page.locator('.hc-just').count(), 0);
    await btn(0).click();
    assert.match(await banner(), /Hold Bottom left \+ Press Top right →/);
    await page.locator('.btn.vk').first().click();
    assert.match(await banner(), /Hold Bottom left \+ Turn Knob L ↑/);
    assert.equal(await page.locator('.ball-dir').count(), 0);
    assert.doesNotMatch(await hint(), /Roll/);

    // Any keeps the chord. Escape and Back return to the same hold button.
    await tab('Any').click();
    assert.deepEqual(await tabs(), ['Hold-Chords','Any']);
    await page.keyboard.press('Escape');
    assert.match(await page.locator('.hc-host.on').innerText(), /Bottom left/);
    await btn(1).click();
    await page.getByRole('button', {name:'← Back to Hold Bottom left'}).click();
    assert.match(await page.locator('.hc-btile.just-saved').innerText(), /Top left outer → A/);

    // Without auto-advance a save returns to the same hold button.
    await btn(2).click();
    await page.locator('#tdbar .chip input').uncheck({force:true});
    await key('B');
    assert.match(await page.locator('.hc-saved-bar').innerText(), /Hold Bottom left \+ Top left → B/);
    assert.match(await page.locator('.hc-host.on').innerText(), /Bottom left/);

    // Nested holds stay nested.
    await page.locator('.hc-btile', {hasText:'Top right outer'}).getByRole('button', {name:/↳/}).click();
    await btn(1).click();
    assert.match(await banner(), /Hold Bottom left → Hold Top right outer \+ Press Top left outer →/);
    assert.equal(await compass.count(), 0);
    await key('C');
    assert.match(await hint(), /Hold Bottom left → Hold Top right outer/);

    // The Keys tab is the way out to normal keys, which were never touched.
    await btn(1).click();
    await tab('Keys').click();
    assert.deepEqual(await tabs(), ['Keys']);
    assert.equal(await page.locator('#tdbar .chord-line').count(), 0);
    assert.equal(await board(2), normal);

    // Click lock can be a button's own key or a chord output. Firmware before v22 refuses it.
    await btn(7).click();
    await lockKey();
    if (old) {
      assert.match(await page.locator('#status').innerText(), /Click lock needs A\+ firmware v22/);
      assert.doesNotMatch(await board(7), /Click lock/i);
    } else {
      assert.match(await board(7), /Click lock/i);
      await tab('Hold-Chords').click();
      await page.locator('.hc-host', {hasText:'Bottom left'}).click();
      await btn(7).click();
      await lockKey();
      assert.match(await page.locator('.hc-saved-bar').innerText(), /Hold Bottom left \+ .*Knob right.* → Click lock/i);
      await btn(1).click(); // aim the chord editor at a knob turn: refused, or it would flip on every tick
      await page.locator('.btn.vk').first().click();
      await lockKey();
      assert.match(await page.locator('#status').innerText(), /needs a button or knob press/);
      if (process.env.SHOTS) await page.screenshot({path:path.join(process.env.SHOTS, `click-lock-${width}.png`)});
    }
    // Chord counter: Mappings lists the most used first and marks the unused ones. Cruise scroll is a normal key.
    if (!old) {
      await btn(2).click();
      await page.locator('#keyfilter').fill('cruise');
      await key('Cruise scroll');
      assert.match(await page.locator('.hc-saved-bar, .hc-just').first().innerText(), /Top left → Cruise scroll/);
      await page.locator('#hc-mappings-tab').click();
      const list = page.locator('#hc-mappings .lc-item');
      await page.getByText(/Counting since .*20\d\d/).waitFor();
      assert.match((await list.allInnerTexts()).join('|'), /Not used since you set it/);
      await page.evaluate(() => window.demoUse([[0, 3], [1, 1200]]));
      await page.getByRole('button', {name:'Refresh'}).click();
      await page.getByText('1,200×').waitFor();
      let rows = await list.allInnerTexts();
      assert.match(rows[0], /1,200×/);
      assert.match(rows[1], /3×/);
      assert.match(rows.at(-1), /Not used/);
      if (process.env.SHOTS) await page.screenshot({path:path.join(process.env.SHOTS, `chord-count-${width}.png`), fullPage:true});
      await page.getByRole('button', {name:'Sort by button'}).click();
      assert.equal((await list.count()), rows.length);
      page.once('dialog', d => d.accept());
      await page.getByRole('button', {name:'Reset counts'}).click();
      await page.getByText('Never used').first().waitFor();
      assert.equal(await page.getByText('1,200×').count(), 0);

      // Combos: add one, refuse a pair that is a Hold-Chord, refuse a Hold-Chord on a combo pair, delete.
      await page.locator('#hc-combos-tab').click();
      const cards = page.locator('#hc-combos .combo-card');
      const add = async (a, b) => {
        await page.getByLabel('Combo button 1').selectOption({label:a});
        await page.getByLabel('Combo button 2').selectOption({label:b});
        await page.getByRole('button', {name:'Add combo'}).click();
      };
      const statusText = () => page.locator('#status').innerText();
      await add('Bottom left (Left click)', 'Top left outer (Back)');
      assert.match(await statusText(), /Hold Bottom left \+ Top left outer is already a Hold-Chord/);
      assert.equal(await cards.count(), 0);
      await add('Top right (Drag scroll)', 'Knob right (Click lock)');
      assert.match(await statusText(), /Knob right is Click lock/);
      assert.equal(await cards.count(), 0);
      await add('Bottom left (Left click)', 'Top right (Drag scroll)');
      await page.locator('#keyfilter').fill('double click');
      await key('Double click');
      assert.match(await cards.first().innerText(), /Bottom left \+ Top right → Double click/);
      assert.match(await cards.first().innerText(), /Bottom left: no extra wait · Top right: up to 40 ms/);
      if (process.env.SHOTS) await page.screenshot({path:path.join(process.env.SHOTS, `combos-${width}.png`), fullPage:true});
      await page.locator('#hc-editor-tab').click();
      await page.locator('.hc-host', {hasText:'Bottom left'}).click();
      await btn(3).click();
      await page.locator('#keyfilter').fill('');
      await page.locator('#groups button', {hasText:/^Letters$/}).click();
      await key('Q');
      assert.match(await statusText(), /Bottom left \+ Top right is already a combo \(Double click\)/);
      await page.keyboard.press('Escape');
      await tab('Hold-Chords').click();
      await page.locator('#hc-combos-tab').click();
      await page.getByRole('button', {name:'Delete combo Bottom left + Top right'}).click();
      await page.getByText('Combos (0)').waitFor();
    } else {
      await tab('Hold-Chords').click();
      await page.locator('#hc-mappings-tab').click();
      assert.equal(await page.getByRole('button', {name:'Reset counts'}).count(), 0);
      assert.equal(await page.locator('#hc-combos-tab').isVisible(), false);
    }
    if (!old && width === 1240) {
      // Set a gesture on a non-mouse host, then remap it without losing the slot.
      await page.reload();
      await tab('Hold-Chords').click();
      await host('Knob left');
      await page.locator('.ball-dir[data-bd="0"]').click();
      assert.match(await banner(), /Hold Knob left \+ Roll Ball/);
      await page.locator('#tdbar .chip input').check({force:true});
      await key('Z');
      assert.match(await banner(), /Roll Ball ↓/);
      await tab('Keys').click();
      const remap = async (query, label) => {
        await btn(6).click();
        await page.locator('#keyfilter').fill(query);
        await key(label);
        await tab('Hold-Chords').click();
        await host('Knob left');
      };
      await remap('left click', 'Left click');
      const remove = page.getByRole('button', {name:/Remove Hold Knob left .* Ball ↑/});
      await remove.waitFor();
      assert.equal(await compass.count(), 0);
      assert.match(await page.locator('#hcbox').innerText(), /can still fire/);
      const scroll = page.getByLabel('Ball action while held');
      await scroll.selectOption('1');
      await page.click('#map-toggle');
      assert.doesNotMatch(await page.locator('#live-map').innerText(), /↑ Z|Ball off/);
      assert.match(await page.locator('#live-map .map-ball').last().textContent(), /Drag scroll/);
      const drawing = page.locator('#live-map svg.map-shell').last();
      assert.match(await drawing.locator('.held text').textContent(), /Knobleft/);
      for (const circle of await drawing.locator('.map-ball circle, .map-cap circle').all()) {
        const { width, height } = await circle.boundingBox();
        assert.ok(width > 0 && Math.abs(width - height) < 0.1);
      }
      await page.click('#map-toggle');
      await tab('Keys').click();
      await remap('mute', 'Mute');
      assert.equal(await compass.count(), 4);
      assert.match(await page.locator('#hcbox [data-trig="4096"]').innerText(), /→ Z/);
      await tab('Keys').click();
      await remap('right click', 'Right click');
      assert.match(await page.locator('#hcbox').innerText(), /Firmware ignores/);
      await remove.click();
      await remove.waitFor({state:'detached'});
      await tab('Keys').click();
      await remap('left click', 'Left click');
      assert.equal(await scroll.inputValue(), '1');
      assert.equal(await remove.count(), 0);

      // A dance's explicit hold wins. Clearing it falls back to the left-click tap.
      const danceHold = page.locator('#tdbar .tdslot').nth(1);
      await tab('Keys').click();
      await btn(6).click();
      await danceHold.click();
      await page.locator('#keyfilter').fill('mute');
      await key('Mute');
      await tab('Hold-Chords').click();
      await host('Knob left');
      assert.equal(await compass.count(), 4);
      await tab('Keys').click();
      await btn(6).click();
      await danceHold.locator('.x').click();
      await tab('Hold-Chords').click();
      await host('Knob left');
      assert.equal(await compass.count(), 0);
      assert.match(await page.locator('#hcbox').innerText(), /mapped to Left click/);
    }
    assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), `overflow at ${width}`);
    assert.deepEqual(errors, []);
    await page.close();
  }
  await browser.close();
  console.log('Hold-Chord editing keeps its hold button');
})().catch(e => { console.error(e); process.exit(1); });
