// Run after a local unsigned web build and npm ci. Supply CHROMIUM when using
// a system browser. Each player gets a fresh browser context and save slot.
const assert = require('node:assert/strict');
const { spawn } = require('node:child_process');
const fs = require('node:fs/promises');
const os = require('node:os');
const path = require('node:path');
const { once } = require('node:events');
const { chromium } = require('playwright');

const root = path.resolve(__dirname, '..');
const port = Number(process.env.ROOK_TEST_PORT || 18765);
const url = 'http://127.0.0.1:' + port;
const value = (page, id) => page.evaluate(i => Module._gameValue(i), id);
const wait = (page, predicate, arg, timeout = 25000) =>
  page.waitForFunction(predicate, arg, { timeout, polling: 50 });

async function openRooms(page) {
  if(process.env.ROOK_WEB_BUILD)await page.route('**/rook-runtime.*', route => route.fulfill({
    path:path.join(process.env.ROOK_WEB_BUILD,path.basename(new URL(route.request().url()).pathname))
  }));
  await page.addInitScript(()=>localStorage.setItem("rookfall.setup.1","done"));
  await page.goto(url);
  await wait(page, () => typeof globalThis.Module?._gameScreen === 'function' && Module._gameScreen() === 0);
  for (const key of [...Array(4).fill('ArrowUp'), 'Enter', 'Enter']) await page.keyboard.press(key);
  await wait(page, () => Module._gameScreen() === 24);
}

async function main() {
  const dir = await fs.mkdtemp(path.join(os.tmpdir(), 'rook-room-test-'));
  // Fix only the dungeon seed. The relay still issues the code, credentials,
  // frames and inputs independently to the two real clients.
  const seededRelay = 'import relay, serve; relay.randbits = lambda bits: 717; serve.main()';
  const server = spawn('python3', ['-B', '-c', seededRelay, '--port', String(port), '--cloud-dir', dir],
    { cwd: path.join(root, 'ports', 'rooms'), stdio: ['ignore', 'pipe', 'ignore'] });
  let browser;
  try {
    await Promise.race([once(server.stdout, 'data'), once(server, 'exit').then(() => { throw Error('Local relay failed to start'); })]);
    browser = await chromium.launch({
      executablePath: process.env.CHROMIUM || undefined,
      args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader',
        '--disable-background-timer-throttling', '--disable-renderer-backgrounding'],
    });
    const pages = await Promise.all([false, true].map(async (hasTouch) => {
      const context = await browser.newContext({ viewport: { width: 480, height: 320 }, hasTouch });
      const page = await context.newPage();
      await openRooms(page);
      return page;
    }));
    const [host, guest] = pages;
    const hosted = host.waitForResponse(r => r.url().endsWith('/room-relay') && r.request().postData().includes(' H '));
    await host.keyboard.press('Enter');
    const code = /^W (\d{6}) /.exec(await (await hosted).text())?.[1];
    assert.ok(code, 'Relay created a six-digit room');
    for (const key of ['ArrowDown', 'ArrowDown', 'ArrowDown', 'Enter', ...code, 'Enter'])
      await guest.keyboard.press(key);
    await Promise.all(pages.map(page=>page.waitForResponse(async r=>r.url().endsWith('/room-relay')&&/^A /.test(await r.text()))));
    await host.keyboard.press('ArrowRight');
    await guest.keyboard.press('ArrowLeft');
    await host.keyboard.press('Enter');
    await guest.waitForResponse(async r=>r.url().endsWith('/room-relay')&&/^B /.test(await r.text()));
    assert.equal(await host.evaluate(()=>Module._gameOnline()),0);
    await host.keyboard.press('Enter'); // Repeated confirm must not leave the lobby.
    await guest.keyboard.press('Enter');
    await Promise.all(pages.map(page => wait(page, () => Module._gameOnline() && Module._gameValue(46) === 3)));
    for(const page of pages)assert.deepEqual(await Promise.all([value(page,7),value(page,47)]),[1,6]);
    console.log('Both players entered play and replayed the two Workshop loadouts.');

    const before = await Promise.all([value(host, 0), value(host, 33)]);
    await host.keyboard.down('d');
    await wait(guest, x => Math.abs(Module._gameValue(0) - x) > .25, before[0]);
    await host.keyboard.press('Space');
    await wait(guest, () => Module._gameValue(26) > 0);
    await host.keyboard.up('d');

    const touch = await guest.context().newCDPSession(guest);
    await touch.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{x: 150, y: 170}] });
    await touch.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{x: 183, y: 170}] });
    try {
      await wait(host, x => Math.abs(Module._gameValue(33) - x) > .25, before[1]);
    } finally { await touch.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] }); }
    await guest.keyboard.press('Escape');
    await wait(guest, () => Module._gameValue(45) === 1);
    assert.equal(await value(host, 45), 0);
    const clock = await value(host, 17);
    await wait(host, t => Module._gameValue(17) > t + .1, clock);
    await guest.keyboard.press('Escape');
    await wait(guest, () => Module._gameValue(45) === 0);
    console.log('Host movement and Castle replayed on guest. Guest touch drag replayed on host. Guest settings left the room clock running.');

    // A fallen rook may still have a pending hand. Resolve a hand while its
    // owner can actually use it, and wait for the other client's replay.
    const ready = await wait(host, () => {
      if (Module._gameScreen() !== 1) return false;
      const pending = Module._gameValue(44);
      if ((pending & 1) && Module._gameValue(14) > 0) return { seat: 0 };
      if ((pending & 2) && Module._gameValue(35) > 0) return { seat: 1 };
      return false;
    }, undefined, 90000);
    const { seat } = await ready.jsonValue();
    const owner = pages[seat];
    const levelIndex = seat === 0 ? 2 : 36;
    await wait(owner, s => Module._gameScreen() === 1 && !Module._gameValue(45)
      && Module._gameValue(s === 0 ? 14 : 35) > 0 && (Module._gameValue(44) & (1 << s)), seat);
    const previousLevel = await value(owner, levelIndex);
    await owner.keyboard.press('Digit1');
    try {
      await Promise.all(pages.map(page => wait(page, ([i, before]) => Module._gameValue(i) > before,
        [levelIndex, previousLevel])));
    } catch (error) {
      // Only local gameplay state appears in failure output.
      const states = await Promise.all(pages.map(page => page.evaluate(() => ({
        online: Module._gameOnline(), screen: Module._gameScreen(), pending: Module._gameValue(44),
        settings: Module._gameValue(45), levels: [2, 36].map(i => Module._gameValue(i)),
        health: [14, 35].map(i => Module._gameValue(i)), clock: Module._gameValue(17),
      }))));
      throw Error('Draft selection for seat ' + seat + ' failed: ' + JSON.stringify(states), {cause: error});
    }
    assert.equal(await value(host, levelIndex), await value(guest, levelIndex));
    console.log('Milestone draft selection reached both peer simulations. Final levels agree.');
  } finally {
    if (browser) await browser.close();
    if (server.exitCode === null) server.kill();
    await fs.rm(dir, {recursive: true, force: true});
  }
}
main().catch(e => { console.error(e); process.exitCode = 1; });
