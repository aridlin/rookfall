// Verify first-launch language selection and device persistence.
const assert = require('node:assert/strict');
const { chromium } = require('playwright');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const path = require('node:path');
const publicDir = path.resolve(__dirname, '../public');

async function main() {
  const port = Number(process.env.ROOK_TEST_PORT || 18769);
  const server = spawn('python3', ['-u', '-m', 'http.server', String(port), '--bind', '127.0.0.1'],
    { cwd: publicDir, stdio: ['ignore', 'pipe', 'ignore'] });
  let browser;
  try {
    await Promise.race([once(server.stdout,'data'),once(server,'exit').then(()=>{throw Error('Local web server failed')})]);
    browser = await chromium.launch({executablePath:process.env.CHROMIUM || undefined,
      args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']});
    const page=await browser.newPage({viewport:{width:960,height:540},hasTouch:true});
    // Automated capture sessions normally bypass the first-launch consent default.
    await page.route('**/*', route=>new URL(route.request().url()).origin==='http://127.0.0.1:'+port
      ? route.continue() : route.abort());
    await page.addInitScript(()=>Object.defineProperty(navigator,'webdriver',{get:()=>false}));
    const errors=[];
    page.on('pageerror',err=>errors.push(err.message));
    const ready=async()=>{
      await page.waitForFunction(()=>globalThis.Module?._gameScreen?.()===2);
      await page.waitForTimeout(500);
    };
    const choice=async n=>page.waitForFunction(i=>localStorage.getItem('rookfall.cpp.16')===String(i),n,{timeout:3500});
    await page.goto('http://127.0.0.1:'+port);
    await ready();
    await page.touchscreen.tap(420,145);
    await choice(1);
    await page.keyboard.press('ArrowRight');
    await choice(2);
    await page.reload();await ready();
    await page.keyboard.press('ArrowRight');
    await choice(3);
    await page.mouse.click(300,145);await choice(0);
    await page.reload();await ready();
    await page.keyboard.press('ArrowRight');await choice(1);
    // Reload to restore focus to Next. On the final page, step past Back to privacy.
    await page.reload();await ready();
    const press=async key=>{await page.keyboard.press(key);await page.waitForTimeout(200)};
    const consent=()=>page.evaluate(()=>localStorage.getItem('rookfall.balance.v1'));
    assert.equal(await consent(),'1');
    for(const key of ['Enter','Enter','ArrowUp','ArrowUp','Enter'])await press(key);
    assert.equal(await consent(),'0');
    for(const key of ['ArrowDown','ArrowDown','Enter'])await press(key);
    await page.waitForFunction(()=>localStorage.getItem('rookfall.setup.1')==='done',null,{timeout:3500});
    await page.reload();
    await page.waitForFunction(()=>globalThis.Module?._gameScreen?.()===0);
    await choice(1);assert.equal(await consent(),'0');
    assert.deepEqual(errors,[]);
    console.log('All four flags, touch, keyboard, mouse, onboarding, opt-out and reload passed.');
  }finally{if(browser)await browser.close();server.kill();}
}
main().catch(e=>{console.error(e);process.exitCode=1;});
