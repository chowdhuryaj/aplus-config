// Optional browser regression: editing a Hold-Chord never loses the hold button.
// Run with Playwright and Chrome installed. Uses the in-page demo, no device access.
const assert = require('node:assert/strict');
const path = require('node:path');
const { chromium } = require('playwright');

(async () => {
  const browser = await chromium.launch({channel:'chrome'});
  for (const width of [1240, 390]) {
    const page = await browser.newPage({viewport:{width,height:900}});
    page.setDefaultTimeout(4000);
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    await page.route('**/*', route => {
      const file = new URL(route.request().url()).pathname.slice(1) || 'index.html';
      if (!['index.html','via.js','firmware/aplus-viam.json'].includes(file)) return route.abort();
      return route.fulfill({path:path.join(__dirname,file)});
    });
    await page.goto('https://demo.test/?demo=custom');
    const tab = name => page.locator('#pages button', {hasText:new RegExp(`^${name}$`)});
    const tabs = () => page.locator('#pages button.on').allTextContents();
    const btn = col => page.locator(`.dev-btn[data-col="${col}"]`);
    const key = name => page.locator('#keylist button', {hasText:new RegExp(`^${name}$`)}).click();
    const banner = () => page.locator('#tdbar .chord-line').innerText().then(t => t.replace(/\s+/g,' '));
    const hint = () => page.locator('#diaghint').innerText().then(t => t.replace(/\s+/g,' '));
    const board = col => page.locator(`.dev-lbl[data-col="${col}"]`).innerText();

    await tab('Keys').click();
    const normal = await board(2);
    await tab('Hold-Chords').click();
    await page.locator('.hc-host', {hasText:'Bottom left'}).click();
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
    await page.locator('.ball-dir[data-bd="0"]').click();
    assert.match(await banner(), /Hold Bottom left \+ Roll Ball/);
    assert.match(await hint(), /Editing Hold Bottom left \+ Roll/);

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
    await key('C');
    assert.match(await hint(), /Hold Bottom left → Hold Top right outer/);

    // The Keys tab is the way out to normal keys, which were never touched.
    await btn(1).click();
    await tab('Keys').click();
    assert.deepEqual(await tabs(), ['Keys']);
    assert.equal(await page.locator('#tdbar .chord-line').count(), 0);
    assert.equal(await board(2), normal);
    assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), `overflow at ${width}`);
    assert.deepEqual(errors, []);
    await page.close();
  }
  await browser.close();
  console.log('Hold-Chord editing keeps its hold button');
})().catch(e => { console.error(e); process.exit(1); });
