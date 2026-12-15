// Verify pointer and touch selection against a local browser build.
const assert = require('node:assert/strict');
const { chromium } = require('playwright');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const path = require('node:path');
const publicDir = path.resolve(__dirname, '../public');

async function main() {
  const port = Number(process.env.ROOK_TEST_PORT || 18791);
  const server = spawn('python3', ['-u', '-m', 'http.server', String(port), '--bind', '127.0.0.1'],
    { cwd: publicDir, stdio: ['ignore', 'pipe', 'ignore'] });
  let browser;
  try {
    await Promise.race([once(server.stdout,'data'),once(server,'exit').then(()=>{throw Error('Local web server failed')})]);
    browser = await chromium.launch({executablePath:process.env.CHROMIUM || undefined,
      args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']});
    for(const mobile of [false,true]){
      const page = await browser.newPage({viewport:mobile?{width:405,height:720}:{width:960,height:540},hasTouch:mobile});
      if(process.env.ROOK_WEB_BUILD)await page.route('**/rook-runtime.*',route=>
        route.fulfill({path:path.join(process.env.ROOK_WEB_BUILD,path.basename(new URL(route.request().url()).pathname))}));
      await page.addInitScript(()=>localStorage.setItem("rookfall.setup.1","done"));
      await page.goto('http://127.0.0.1:'+port);
      await page.waitForFunction(()=>globalThis.Module?._gameScreen?.()===0);
      await page.waitForTimeout(900);
      if(mobile)await page.touchscreen.tap(200,264);else await page.mouse.click(230,488);
      await page.waitForTimeout(500);
      assert.equal(await page.evaluate(()=>Module._gameValue(50)),1);
      if(process.env.ROOK_SHOTS)await page.screenshot({path:path.join(process.env.ROOK_SHOTS,'mobile'+mobile+'.png')});
      console.log(mobile?'Phone touch passed':'Desktop click passed');
    }
  }finally{await browser?.close();server.kill()}
}
main().catch(e=>{console.error(e);process.exitCode=1})
