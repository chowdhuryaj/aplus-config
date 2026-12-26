// Optional browser regression for the Ball gestures tab. Same setup as test-chords.cjs: Playwright, Chrome, the in-page demo.
// SHOTS=<folder> saves screenshots.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { chromium } = require('playwright');

(async () => {
  const browser = await chromium.launch({channel:'chrome'});
  for (const [width, ver] of [[1240, 24], [390, 24], [1240, 23], [1240, 22]]) {
    const page = await browser.newPage({viewport:{width,height:900}, acceptDownloads:true});
    page.setDefaultTimeout(4000);
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    await page.route('**/*', route => {
      const file = new URL(route.request().url()).pathname.slice(1) || 'index.html';
      if (!['index.html','via.js','firmware/aplus-viam.json'].includes(file)) return route.abort();
      let body = fs.readFileSync(path.join(__dirname,file),'utf8');
      if (file === 'via.js') body = body.replace("set('0,130', 24)", `set('0,130', ${ver})`);
      if (file === 'index.html') body = body.replace('let chordUse = null,', 'window.demo = () => dev;\nlet chordUse = null,');
      return route.fulfill({contentType:file.endsWith('.js') ? 'text/javascript' : file.endsWith('.json') ? 'application/json' : 'text/html', body});
    });
    const shot = name => process.env.SHOTS && page.screenshot({path:path.join(process.env.SHOTS, `${name}-${width}.png`), fullPage:true});
    await page.goto('https://demo.test/?demo=custom');
    const tab = name => page.locator('#pages button', {hasText:new RegExp(`^${name}$`)});
    const statusText = () => page.locator('#status').innerText();
    await tab('Keys').waitFor();
    if (ver < 24) { // hidden, and nothing else changes
      await tab('Hold-Chords').click();
      assert.equal(await tab('Ball gestures').count(), 0);
      await page.locator('#hc-combos-tab').click();
      await tab('Settings').click();
      assert.ok(await page.locator('#settingsbox .group').count() > 5);
      assert.deepEqual(errors, []);
      await page.close();
      continue;
    }
    await tab('Ball gestures').click();
    const cards = page.locator('#ballbox .combo-card'), box = name => page.getByRole('checkbox', {name, exact:true});
    const card = name => cards.filter({has:page.locator('b', {hasText:new RegExp(`^${name}$`)})});
    const value = id => page.evaluate(id => demo().values.get(id), id);
    assert.equal(await cards.count(), 10); // practice, 8 gestures, circle to scroll
    assert.equal(await page.locator('#ballbox input:checked').count(), 0);
    // The hosted page has no helper: no recorder, and it says why.
    assert.equal(await page.getByRole('button', {name:'Record', exact:true}).count(), 0);
    assert.match(await page.locator('#bg-local').innerText(), /flash\.py --serve/);
    assert.match(await page.locator('#bg-note').innerText(), /only the two wiggles/);
    assert.equal(await page.evaluate(() => document.documentElement.scrollWidth - innerWidth), 0);
    await shot('ball-gestures');

    // Assign and switch on. Back on the same tab after picking.
    await box('Double circle, clockwise').check({force:true});
    assert.match(await card('Double circle, clockwise').innerText(), /no key yet/);
    await page.getByRole('button', {name:'Key for Double circle, clockwise'}).click();
    assert.match(await page.locator('#pickertext').innerText(), /Double circle, clockwise/);
    await page.locator('#keyfilter').fill('copy');
    await page.locator('#keylist button', {hasText:/^Copy$/}).first().click();
    assert.match(await card('Double circle, clockwise').innerText(), /Copy/);
    assert.doesNotMatch(await card('Double circle, clockwise').innerText(), /no key yet|accident/);
    assert.deepEqual(await value('0,171,0,0').then(b => b[0]), 1);
    assert.deepEqual(await value('0,171,0,1').then(b => b.slice(0, 2)), [0x7E, 0x40]);
    // A click is allowed, with a warning.
    await page.getByRole('button', {name:'Key for Side-to-side wiggle'}).click();
    await page.locator('#keyfilter').fill('left click');
    await page.locator('#keylist button', {hasText:/^Left click$/}).first().click();
    assert.match(await card('Side-to-side wiggle').innerText(), /really send Left click/);
    // Something gestures cannot switch off again, and a macro, which the Macros tab must show as in use.
    await page.getByRole('button', {name:'Key for Up-down wiggle'}).click();
    await page.locator('#keyfilter').fill('sniper toggle');
    await page.locator('#keylist button').first().click();
    assert.match(await card('Up-down wiggle').innerText(), /You need a button to switch it off/);
    await page.getByRole('button', {name:'Key for Up-down wiggle', exact:true}).click();
    await tab('Any').click();
    await page.locator('#anyin').fill('M5');
    await page.locator('#anyset').click();
    await page.getByRole('button', {name:'Clear the key for Side-to-side wiggle'}).click();
    assert.match(await card('Side-to-side wiggle').innerText(), /Pick key/);
    // A tap dance on a gesture counts as used.
    await page.keyboard.press('Escape');
    await page.locator('#map-toggle').click();
    assert.match(await page.locator('body').innerText(), /Ball alone · 2× circle ↻ → Copy/);
    await page.keyboard.press('Escape');

    // Practice mode: live counts, last one, reset.
    await box('Practice mode').check({force:true});
    await page.getByText('Nothing seen yet').waitFor();
    await page.evaluate(() => Object.assign(demo().practice, {counts:[0,2,0,1234,0,0,0,5], last:3, at:Date.now() - 125000, since:Date.now() - 7500000}));
    await page.getByText('Counting for 2 h 5 min. Last seen: Side-to-side wiggle, 2 min ago.').waitFor();
    assert.equal(await page.locator('#bg-count-3').innerText(), '1,234×');
    assert.ok(await page.locator('#bg-count-3.on').count());
    assert.equal(await page.evaluate(() => document.documentElement.scrollWidth - innerWidth), 0);
    await shot('ball-gestures-practice');
    await page.getByRole('button', {name:'Reset counts'}).click();
    await page.getByText('Nothing seen yet').waitFor();
    assert.equal(await page.locator('#bg-count-3').innerText(), '0×');
    await box('Circle to scroll').check({force:true});
    assert.equal((await value('0,172'))[0], 1);
    // Polling stops off the tab.
    await tab('Keys').click();
    await page.waitForTimeout(1200);
    const calls = await page.evaluate(async () => { let n = 0; const d = demo(), cmd = d.cmd; d.cmd = b => { if (b[2] === 174) n++; return cmd.call(d, b); }; await new Promise(r => setTimeout(r, 2200)); d.cmd = cmd; return n; });
    assert.equal(calls, 0);

    // Backup and restore, then an older backup without these settings.
    await tab('Device').click();
    const [file] = await Promise.all([page.waitForEvent('download'), page.locator('#export').click()]);
    const backup = JSON.parse(fs.readFileSync(await file.path(), 'utf8'));
    assert.deepEqual([backup.settings.id_ap_bg0_on, backup.settings.id_ap_bg0_key, backup.settings.id_ap_circle_scroll, backup.settings.id_ap_practice], [1, 0x7E40, 1, 1]);
    const load = async b => {
      page.once('dialog', d => d.accept());
      await page.locator('#file').setInputFiles({name:'b.json', mimeType:'application/json', buffer:Buffer.from(JSON.stringify(b))});
      await page.waitForFunction(() => /Backup loaded/.test(document.querySelector('#status').textContent));
    };
    const old = {...backup, settings:Object.fromEntries(Object.entries(backup.settings).filter(([k]) => !/^id_ap_(bg|circle|practice)/.test(k)))};
    await load(old);
    assert.match(await statusText(), /, 0 settings changed/);
    assert.equal((await value('0,171,0,0'))[0], 1); // left as they were
    await page.reload();
    await tab('Device').click();
    await load(backup);
    assert.match(await statusText(), /, 5 settings changed/);
    assert.deepEqual((await value('0,171,0,1')).slice(0, 2), [0x7E, 0x40]);
    await tab('Macros').click(); // a macro on a gesture is in use
    await page.locator('#m-list button').nth(5).click();
    assert.match(await page.locator('#m-bindings').innerText(), /Assigned to .*Up-down wiggle/);
    assert.deepEqual(errors, []);
    await page.close();
  }
  await browser.close();
  console.log('Ball gestures tab, practice counts and backups passed');
})().catch(e => { console.error(e); process.exit(1); });
