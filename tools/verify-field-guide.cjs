// Run after a local web build. Exercise the visible controls with a real campaign saved.
const assert = require('node:assert/strict');
const { chromium } = require('playwright');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const path = require('node:path');
const publicDir = path.resolve(__dirname, '../public');

async function main() {
  const port = Number(process.env.ROOK_TEST_PORT || 18768);
  const server = spawn('python3', ['-u', '-m', 'http.server', String(port), '--bind', '127.0.0.1'],
    { cwd: publicDir, stdio: ['ignore', 'pipe', 'ignore'] });
  let browser;
  try {
    await Promise.race([once(server.stdout,'data'),once(server,'exit').then(()=>{throw Error('Local web server failed')})]);
    browser = await chromium.launch({executablePath:process.env.CHROMIUM || undefined,
      args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']});
    const page = await browser.newPage({viewport:{width:720,height:405}});
    const press = async (...keys) => { for(const key of keys) await page.keyboard.press(key); };
    const screen = id => page.waitForFunction(n => globalThis.Module?._gameScreen?.()===n,id,{timeout:15000});
    const save = async () => Buffer.from(await page.evaluate(()=>localStorage.getItem('rookfall.run.1') || ''),'hex');
    const capture = async name => {
      if(process.env.ROOK_SHOTS)await page.screenshot({path:path.join(process.env.ROOK_SHOTS,name+'.png')});
    };
    const errors=[];
    page.on('pageerror', e => errors.push(e.message));
    await page.addInitScript(()=>localStorage.setItem('rookfall.setup.1','done'));
    // Python's http.server lacks byte ranges. Serve the built assets with
    // range support so Chromium can seek to the final packet for the loop test.
    await page.route(/\/music-line\.(ogg|mp3)(\?|$)/,async route=>{
      const name=path.basename(new URL(route.request().url()).pathname);
      const data=await require('node:fs/promises').readFile(path.join(publicDir,name));
      const range=/^bytes=(\d+)-(\d*)$/.exec(route.request().headers().range || '');
      const start=range?Number(range[1]):0;
      const end=range?.[2]?Math.min(Number(range[2]),data.length-1):data.length-1;
      const headers={'Accept-Ranges':'bytes'};
      if(range)headers['Content-Range']='bytes '+start+'-'+end+'/'+data.length;
      await route.fulfill({status:range?206:200,headers,body:data.subarray(start,end+1),
        contentType:name.endsWith('.ogg')?'audio/ogg':'audio/mpeg'});
    });
    await page.goto('http://127.0.0.1:'+port);
    await screen(0);
    await press('Enter');await screen(37);
    await press('Enter');await screen(16);
    await page.waitForTimeout(600);await press('Escape');await screen(1);
    await page.waitForFunction(()=>Module._gameValue(17)>.3);
    await page.waitForFunction(()=>{
      const track=Module.trackPlayers?.regular;
      return track && !track.paused && track.currentTime>0 &&
        track.scoreFilter.frequency.value<19500 && track.scoreLevel.gain.value>0;
    },null,{timeout:10000});
    console.log('Adaptive regular track playing through district filter.');
    await press('Escape');await screen(4);
    await press('ArrowDown','ArrowDown','Enter');await screen(0);
    const original=await save();
    assert.ok(original.length>496);
    console.log('Campaign checkpoint created.');
    await press(...Array(5).fill('ArrowDown'),'Enter');await screen(18);
    await press('ArrowDown','Enter','ArrowRight','ArrowDown','ArrowDown','Enter');
    await page.waitForTimeout(300);await capture('custom-web');
    await press('ArrowDown','ArrowDown','ArrowDown','Enter');await screen(1);
    await page.waitForTimeout(600);
    await press('Escape','ArrowDown','ArrowDown','Enter');await screen(0);
    assert.deepEqual(await save(),original);
    console.log('Custom incident exited with campaign save intact.');
    await press('ArrowDown','ArrowDown','ArrowDown','Enter');await screen(18);
    await press('ArrowUp','ArrowUp','Enter','Enter'); // Previous twice from the pawn
    await press('ArrowDown','ArrowDown','Enter');await screen(1);
    await page.waitForFunction(()=>Module._gameValue(17)>.85);
    await capture('practice-web');
    await press('Escape','ArrowDown','ArrowDown','Enter');await screen(18);
    assert.deepEqual(await save(),original);
    console.log('Practice returned to the bestiary with the entire save intact.');
    await press('Escape');await screen(0);
    await press('ArrowDown','ArrowDown','Enter');await screen(18);
    await press('ArrowDown','ArrowDown','ArrowDown','Enter','Enter','Enter','ArrowUp','ArrowUp','ArrowUp','Enter');
    await screen(1);
    assert.equal(await page.evaluate(()=>Module._gameValue(10)),5);
    await page.waitForFunction(()=>Module._gameValue(17)>2);
    await capture('sealed-web');
    await page.waitForFunction(()=>[3,5].includes(Module._gameScreen()),undefined,{timeout:60000});
    for(let i=0;i<6&&await page.evaluate(()=>Module._gameScreen()===3);i++){
      await page.waitForTimeout(600);await press('1');
      await page.waitForFunction(()=>[3,5].includes(Module._gameScreen()),undefined,{timeout:60000});
    }
    await screen(5);
    const after=await save();
    assert.deepEqual(after.subarray(496),original.subarray(496));
    assert.deepEqual(after.subarray(12,204),original.subarray(12,204));
    assert.equal(after.readUInt32LE(204+16*12),1); // Hammer trial
    await press('ArrowUp','Enter');await screen(18);
    await press('ArrowUp','ArrowUp','ArrowUp','Enter'); // Last hit
    await page.waitForTimeout(300);await capture('replay-web');
    await press('ArrowDown','ArrowDown','Enter'); // Foe guide
    await page.waitForTimeout(500);await capture('counter-web');
    await press('Escape');await screen(18); // Return to the same replay
    await press('Escape');await screen(5);
    await page.reload();await screen(0);
    assert.deepEqual(await save(),after);
    await press('Enter');await screen(1);
    assert.equal(await page.evaluate(()=>Module._gameValue(10)),1);
    for (const ext of ['ogg','mp3']) {
      if(ext==='mp3')await page.evaluate(()=>{
        const canPlay=HTMLMediaElement.prototype.canPlayType;
        HTMLMediaElement.prototype.canPlayType=function(t){return t.includes('ogg')?'':canPlay.call(this,t);};
      });
      await page.waitForTimeout(600);
      await press('m','ArrowRight','ArrowRight','Enter','m');
      await page.waitForFunction(format=>{
        const p=Module.trackPlayers?.line;
        return p && p===Module.trackPlayer && p.src.includes('music-line.'+format) &&
          p.loop && !p.paused && p.duration>76 && p.duration<77 && p.currentTime>.05;
      },ext,{timeout:6000});
      await capture('paint-'+ext);
      await page.evaluate(()=>{const p=Module.trackPlayer;p.currentTime=p.duration-.25;});
      await page.waitForFunction(()=>{
        const p=Module.trackPlayers.line;
        return !p.seeking && !p.paused && p.currentTime>.05 && p.currentTime<4;
      },null,{timeout:5000});
      await press('m','e','m');
      await page.waitForFunction(()=>Module.trackPlayers.line.paused,null,{timeout:3000});
      console.log('Adventure Line playback, loop and pin removal passed for '+ext);
    }
    assert.deepEqual(errors,[]);
    console.log('Trial recorded, replay opened and original campaign resumed after browser reload.');
  } finally {
    await browser?.close();
    server.kill();
  }
}
main().catch(e=>{console.error(e);process.exitCode=1;});
