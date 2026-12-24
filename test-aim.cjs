// Optional browser regression. Run with Playwright and Chrome installed.
// Serve only local files to the demo, with no helper or device access.
const assert = require('node:assert/strict');
const path = require('node:path');
const { chromium } = require('playwright');

async function test(browser) {
  const page = await browser.newPage({viewport:{width:1150,height:950}});
  page.setDefaultTimeout(4000);
  const errors = [];
  page.on('pageerror', e => errors.push(e.message));
  await page.route('**/*', route => {
    const file = new URL(route.request().url()).pathname.slice(1) || 'index.html';
    if (!['index.html','via.js','firmware/aplus-viam.json'].includes(file)) return route.abort();
    return route.fulfill({path:path.join(__dirname,file)});
  });
  const click = name => page.getByRole('button',{name,exact:true}).click();
  const field = page.locator('.mo-aim');
  const target = field.locator('.mo-target');
  const scores = () => page.locator('#motion tbody td:first-child').allTextContents();
  async function run(n) {
    await target.scrollIntoViewIfNeeded();
    for (let i=0; i<=n; ++i) {
      const {x,y,width,height} = await target.boundingBox();
      await page.mouse.move(x+width/2,y+height/2);
      await page.mouse.down();
      assert.equal(await field.evaluate(e => getComputedStyle(e).cursor),'default');
      await page.mouse.up();
      assert.equal(await page.evaluate(() => getSelection().toString()),'');
    }
    await field.getByText('Run complete').waitFor();
  }

  await page.goto('https://demo.test/?demo=custom&setup=motion&step=aim');
  await run(8);
  await click('PIP joint');
  await run(8);
  await click('Fingertip');
  await click('B · Try Fingertip');
  await click('Try Steady PIP · 60s');
  await page.getByText(/Preview · PIP joint/).waitFor();
  assert.equal(await page.locator('#motion output').first().textContent(),'0.55×');
  await run(8);
  assert.deepEqual(await scores(),['Fingertip · A','PIP joint · A','PIP joint · B']);

  await click('Fingertip');
  await page.getByText(/Active · Fingertip/).waitFor();
  await target.waitFor();
  await click('PIP joint');
  await click('FPS');
  await click('Fingertip');
  await click('Try PIP draft · 60s');
  await page.getByText(/Preview · PIP joint/).waitFor();
  assert.equal(await page.locator('#motion output').first().textContent(),'0.85×');
  await page.selectOption('#motion select','30');
  await run(30);
  await click('End PIP trial');
  await page.getByText(/Active · Fingertip/).waitFor();
  assert.equal(await page.locator('#motion select').inputValue(),'30');
  assert.deepEqual(await scores(),['Fingertip · A','PIP joint · A','PIP joint · B']);
  await click('Revert draft');
  await page.getByRole('slider',{name:'Precision',exact:true}).press('ArrowRight');
  await click('Try PIP draft · 60s');
  await page.getByText(/Preview · PIP joint/).waitFor();
  assert.equal(await page.locator('#motion output').first().textContent(),'1.05×');
  await page.keyboard.press('Escape');
  await page.getByText(/Active · Fingertip/).waitFor();
  assert.deepEqual(errors,[]);
  console.log('Aim cursor, grip changes, trials and scores passed');
}

chromium.launch({channel:'chrome'}).then(async browser => {
  try { await test(browser); } finally { await browser.close(); }
}).catch(error => { console.error(error); process.exitCode = 1; });
