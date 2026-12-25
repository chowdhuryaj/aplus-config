// Optional browser regression for "Record my gestures": the real page and helper, the in-page demo A+, Chrome's real pointer
// lock with made-up mouse movement. Same setup as test-chords.cjs. Never opens the A+.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawn } = require('node:child_process');
const { chromium } = require('playwright');

const PORT = 18439, dir = fs.mkdtempSync(path.join(os.tmpdir(), 'aplus-rec-'));
const server = spawn('python3', ['-c', `
import sys, pathlib; sys.path.insert(0, 'firmware'); sys.dont_write_bytecode = True
import flash
flash.RECORD_DIR = pathlib.Path(sys.argv[1]); flash.find_hid_path = lambda: None
flash.serve(${PORT}, None)`, dir], {cwd:__dirname, stdio:'ignore'});

(async () => {
  await new Promise(r => setTimeout(r, 1200));
  const browser = await chromium.launch({channel:'chrome'}), page = await browser.newPage({viewport:{width:1240,height:900}}), errors = [];
  page.setDefaultTimeout(6000);
  page.on('pageerror', e => errors.push(e.message));
  await page.route('**/index.html*', async r => r.fulfill({contentType:'text/html', body:fs.readFileSync(path.join(__dirname,'index.html'),'utf8')
    .replace('let chordUse = null,', 'window.demo = () => dev;\nlet chordUse = null,').replace('REC_TRIES = 5, REC_MOUSING = 60', 'REC_TRIES = 2, REC_MOUSING = 3')}));
  await page.goto(`http://127.0.0.1:${PORT}/index.html?demo=custom`);
  await page.locator('#pages button', {hasText:/^Ball gestures$/}).click();
  assert.equal(await page.locator('#ballbox svg.bg-art').count(), 8);
  if (process.env.SHOTS) await page.screenshot({path:path.join(process.env.SHOTS, 'gesture-diagrams.png'), fullPage:true});
  await page.getByRole('button', {name:'Record', exact:true}).click();
  await page.locator('#rec-go').click();
  await page.waitForFunction(() => document.pointerLockElement?.id === 'rec-pad');
  await page.getByText('Double circle, clockwise: try 1 of 2').waitFor();
  const trial = () => page.evaluate(() => !!demo().trial);
  assert.equal(await trial(), true); // Linear while recording
  const pad = await page.locator('#rec-pad').boundingBox();
  let sentX = 0, x = pad.x + 300, y = pad.y + 200;
  await page.mouse.move(x, y);
  const circle = async n => { for (let i = 1; i <= n; i++) { await page.mouse.move(x + 90 * Math.sin(i / 8), y + 90 * (1 - Math.cos(i / 8))); await page.waitForTimeout(4); } };
  if (process.env.SHOTS) { await circle(60); await page.screenshot({path:path.join(process.env.SHOTS, 'recorder.png')}); }
  const count = () => page.locator('#rec-count').innerText();
  for (let n = 1; n <= 12; n++) {
    await page.waitForFunction(n => document.querySelector('#rec-count').textContent === `${n} of 12`, n);
    if (n === 3) { // Esc pauses, what is done is kept, and it goes on where it was
      await page.evaluate(() => document.exitPointerLock());
      await page.getByText('Paused').waitFor();
      assert.equal(await trial(), false); // his own profile is back
      await page.waitForTimeout(1500);
      await page.locator('#rec-go').click();
      await page.waitForFunction(() => document.pointerLockElement?.id === 'rec-pad');
      await page.waitForFunction(() => document.querySelector('#rec-count').textContent === '3 of 12');
    }
    await circle(50);
  }
  await page.getByText('Now mouse normally').waitFor();
  await circle(40);
  await page.getByText('Saved. Thank you!').waitFor();
  assert.equal(await trial(), false);
  assert.equal(await page.evaluate(() => document.pointerLockElement), null);
  await page.locator('#rec-close').click();
  assert.equal(await page.locator('#rec').evaluate(d => d.open), false);
  const files = fs.readdirSync(dir);
  assert.equal(files.length, 1);
  const file = path.join(dir, files[0]), rec = JSON.parse(fs.readFileSync(file));
  assert.equal(fs.statSync(file).mode & 0o777, 0o600);
  assert.deepEqual(rec.tries.map(t => t.kind), ['cw','cw','ccw','ccw','up','up','down','down','left','left','right','right','ordinary']);
  assert.equal(rec.demo, true); assert.equal(rec.dpi, 600); assert.equal(rec.profile.length, 14); assert.equal(rec.raw_profile, true);
  for (const t of rec.tries) {
    assert.ok(t.t.length > 20 && t.t.length === t.x.length && t.t.length === t.y.length, `${t.kind}: ${t.t.length} samples`);
    assert.ok(t.t.every((n, i) => !i || n >= t.t[i - 1]));
    const r = Math.max(...t.x.reduce((a, n, i) => { const [px, py] = a.at(-1); a.push([px + n, py + t.y[i]]); return a; }, [[0, 0]]).map(([a, b]) => Math.hypot(a, b)));
    assert.ok(r > 100 && r < 500, `${t.kind}: ${r}`); // the made-up circle is 180 across
  }
  assert.deepEqual(errors, []);
  console.log(`Recorder passed (${rec.raw_macos ? 'raw' : 'adjusted'} pointer lock, ${rec.tries[0].t.length} samples in the first try)`);
  await browser.close();
})().catch(e => { console.error(e); process.exitCode = 1; }).finally(() => { server.kill(); setTimeout(() => process.exit(), 300); });
