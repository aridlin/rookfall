// Run after ./build.sh web and npm ci. CHROMIUM can select a system browser.
// ROOK_WEB_BUILD can point to an alternate directory containing rook-runtime.*.
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const http = require('node:http');
const {once} = require('node:events');
const path = require('node:path');
const { chromium } = require('playwright');

const publicDir = path.resolve(__dirname, '../public');
const key = 'rookfall.balance.v1';
const batches = [];
const errors = [];
let origin;
let telemetryStatus=204;

const server = http.createServer(async (req, res) => {
  if (req.url === '/fixture') {
    res.writeHead(200, { 'Content-Type': 'text/html' });
    return res.end('<!doctype html><title>Local test</title>');
  }
  if (req.url === '/telemetry-v1' && req.method === 'POST') {
    let payload = '';
    for await (const chunk of req) payload += chunk;
    batches.push({ body: JSON.parse(payload), headers: req.headers });
    server.emit('batch');
    res.writeHead(telemetryStatus);
    return res.end();
  }
  const file = req.url === '/' ? 'index.html' : req.url.slice(1);
  if (!/^[\w.-]+$/.test(file)) { res.writeHead(404); return res.end(); }
  const dir = file.startsWith('rook-runtime.') && process.env.ROOK_WEB_BUILD || publicDir;
  try {
    const data = await fs.readFile(path.join(dir, file));
    const type = { '.js': 'text/javascript', '.html': 'text/html', '.wasm': 'application/wasm',
      '.ogg': 'audio/ogg', '.mp3': 'audio/mpeg', '.svg': 'image/svg+xml' }[path.extname(file)];
    res.writeHead(200, { 'Content-Type': type || 'application/octet-stream' });
    res.end(data);
  } catch { res.writeHead(404); res.end(); }
});

async function loadGame(page) {
  await page.goto(origin);
  await page.waitForFunction(() => [0,2].includes(globalThis.Module?._gameScreen?.()));
  if (await page.evaluate(() => Module._gameScreen() === 2)) {
    for (let step = 0; step < 3; ++step) await page.keyboard.press('Enter');
    await page.waitForFunction(() => Module._gameScreen() === 0);
  }
}
const saved = page => page.evaluate(k => localStorage.getItem(k), key);
const expectFlag = (page, value) =>
  page.waitForFunction(([k,v]) => localStorage.getItem(k) === v, [key, value], {timeout: 5000});

async function startRun(page, preset) {
  await page.keyboard.press('Enter');
  await page.waitForFunction(() => [1,16,37].includes(Module._gameScreen()));
  const setup = await page.evaluate(() => Module._gameScreen() === 37);
  if (preset !== undefined) assert.ok(setup, 'A fresh run should open the difficulty picker');
  if (setup) {
    if (preset) await page.keyboard.press('Digit' + (preset + 1));
    await page.keyboard.press('Enter');
  }
  await page.waitForFunction(() => [1,16].includes(Module._gameScreen()));
  if (await page.evaluate(() => Module._gameScreen() === 16)) {
    await page.waitForTimeout(600);
    await page.keyboard.press('Escape');
  }
  await page.waitForFunction(() => Module._gameScreen() === 1 && Module._gameValue(17) > .05);
}
async function openSharing(page) {
  await page.keyboard.press('ArrowDown');
  await page.keyboard.press('Enter');
  assert.equal(await page.evaluate(() => Module._gameScreen()), 2);
  await page.keyboard.press('ArrowLeft'); // Video wraps to Online
  await page.keyboard.press('ArrowDown'); // Cloud Save to Balance Data
  await page.keyboard.press('Enter');
  assert.equal(await page.evaluate(() => Module._gameScreen()), 27);
  await page.keyboard.press('ArrowUp'); // focus the sharing toggle
}

async function newContext(browser, {webdriver=false, capture=false, denial='', delay=false} = {}) {
  const context = await browser.newContext({ viewport: {width: 480, height: 270} });
  context.on('request', req => {
    if (new URL(req.url()).origin !== origin) errors.push('Unexpected request: ' + req.url());
  });
  context.on('page', page => page.on('pageerror', err => errors.push(String(err))));
  await context.addInitScript(({webdriver, capture, denial, delay}) => {
    // Exercise the same bundle as a normal tab and as an instrumented session.
    if (!webdriver) Object.defineProperty(navigator, 'webdriver', {get: () => false});
    if (capture) globalThis.rookfallCapture = true;
    if (location.pathname === '/fixture') return;
    if (denial === 'read') Object.defineProperty(window, 'localStorage', {
      get() { throw new DOMException('Storage blocked', 'SecurityError'); }
    });
    if (denial === 'write') Storage.prototype.setItem = () => {
      throw new DOMException('Quota exhausted', 'QuotaExceededError');
    };
    if (denial === 'database') Object.defineProperty(window, 'indexedDB', {get() {
      throw new DOMException('Database blocked', 'SecurityError');
    }});
    if (delay) {
      const open = indexedDB.open.bind(indexedDB);
      indexedDB.open = (...args) => {
        const request = open(...args);
        request.addEventListener('success', e => {
          e.stopImmediatePropagation();
          window.finishMusicOpen = () => request.onsuccess(e);
        }, {once: true});
        return request;
      };
    }
  }, {webdriver, capture, denial, delay});
  return context;
}

async function main() {
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  origin = 'http://127.0.0.1:' + server.address().port;
  let browser;
  try {
    browser = await chromium.launch({executablePath: process.env.CHROMIUM || undefined,
      args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--no-proxy-server',
        '--host-resolver-rules=MAP * ~NOTFOUND, EXCLUDE 127.0.0.1']});
    const context = await newContext(browser);
    const game = await context.newPage();
    await game.goto(origin + '/fixture');
    await game.evaluate(() => { localStorage.setItem('another-game', '1'); document.cookie = 'example=1'; });
    await loadGame(game);
    await expectFlag(game, '1');
    await startRun(game, 0);
    const uploaded = once(server, 'batch', {signal: AbortSignal.timeout(10000)});
    await game.goto(origin + '/fixture'); // genuine pagehide, including the keepalive send
    await uploaded;
    assert.equal(batches.length, 1);
    const {body, headers} = batches[0];
    assert.equal(body.rules, 6);
    assert.equal(body.difficulty, 0);
    assert.equal(body.platform, 'web');
    assert.equal(body.outcome, 'suspend');
    assert.ok(body.active_ms > 0);
    assert.equal(headers.cookie, undefined);
    assert.equal(headers.referer, undefined);
    console.log('Fresh storage enabled sharing and posted a real run without cookies or a referrer.');

    await loadGame(game);
    await startRun(game);
    const controls = await context.newPage();
    await loadGame(controls);
    await openSharing(controls);
    const change = value => game.evaluate(({key,value}) => new Promise(resolve => {
      function changed(e) {
        if (e.key === key && e.newValue === value) {
          window.removeEventListener('storage', changed); resolve();
        }
      }
      window.addEventListener('storage', changed);
    }), {key,value});
    const withdraw = change('0');
    await controls.keyboard.press('Enter');
    await withdraw;
    await loadGame(controls);
    assert.equal(await saved(controls), '0');
    await openSharing(controls);
    const restore = change('1');
    await controls.keyboard.press('Enter');
    await restore;
    // Re-enable before closing the original run. It must already be discarded.
    await game.goto(origin + '/fixture');
    assert.equal(new Set(batches.map(({body})=>body.run+":"+body.seq)).size, 1);
    console.log('Settings opt-out survived reload and revoked a live run in another tab.');

    await loadGame(game);
    await startRun(game);
    // Same-document storage writes send no storage event. The transport must
    // independently recheck consent even when its in-memory state is stale.
    await game.evaluate(k => { localStorage.setItem(k, '0'); Module._gamePageExit(); }, key);
    assert.equal(await game.evaluate(() => Module.balanceStatus), -2);
    assert.equal(new Set(batches.map(({body})=>body.run+":"+body.seq)).size, 1);
    await context.close();
    console.log('The final upload check rejected a revoked flag before fetch.');

    const cases = [
      {name: 'legacy run', entries: [['rookfall.run.1','00']], expected: '1'},
      {name: 'legacy prefs', entries: [['rookfall.cpp.1','0']], expected: '1'},
      {name: 'legacy cloud link', entries: [['rookfall.cloud.1','{}']], expected: '1'},
      {name: 'legacy title-only visit', database: true, expected: '1'},
      {name: 'legacy explicit on', entries: [[key,'1']], expected: '1'},
      {name: 'saved off alone', entries: [[key,'0']], expected: '0'},
      {name: 'invalid flag', entries: [[key,'invalid']], expected: 'invalid', silent:true},
      {name: 'storage read denied', denial:'read', expected:null, silent:true},
      {name: 'storage write denied', denial:'write', expected:null, silent:true},
      {name: 'database denied', denial:'database', expected:'1'},
      {name: 'capture', capture:true, expected:null, silent:true},
      {name: 'WebDriver', webdriver:true, expected:null, silent:true},
      {name: 'WebDriver with saved on', webdriver:true, entries:[[key,'1']], expected:'1', silent:true},
    ];
    for (const test of cases) {
      const ctx = await newContext(browser, test);
      const page = await ctx.newPage();
      await page.goto(origin + '/fixture');
      await page.evaluate(async ({entries, database}) => {
        for (const [k,v] of entries || []) localStorage.setItem(k,v);
        if (database) await new Promise((resolve,reject) => {
          const req = indexedDB.open('rookfall-line-music',1);
          req.onupgradeneeded = () => req.result.createObjectStore('audio');
          req.onsuccess = () => { req.result.close(); resolve(); };
          req.onerror = () => reject(req.error);
        });
      }, test);
      await loadGame(page);
      if (test.expected !== null) await expectFlag(page, test.expected);
      if (test.silent) await startRun(page);
      await page.goto(origin + '/fixture');
      assert.equal(await saved(page), test.expected, test.name);
      assert.equal(new Set(batches.map(({body})=>body.run+":"+body.seq)).size, 1, test.name);
      await ctx.close();
    }
    console.log('Legacy saves, settings, cloud links, title-only visits, explicit choices, storage failures and instrumentation passed.');

    const delayed = await newContext(browser, {delay:true});
    const page = await delayed.newPage();
    await loadGame(page);
    await page.waitForFunction(() => typeof window.finishMusicOpen === 'function');
    assert.equal(await saved(page), '1');
    await openSharing(page);
    await page.keyboard.press('Enter'); // explicit off while the audio database is still opening
    await page.evaluate(() => window.finishMusicOpen());
    assert.equal(await saved(page), '0');
    await delayed.close();

    const cleared = await newContext(browser, {delay:true});
    const waiting = await cleared.newPage();
    await loadGame(waiting);
    await waiting.waitForFunction(() => typeof window.finishMusicOpen === 'function');
    const legacy = await cleared.newPage();
    await legacy.goto(origin + '/fixture');
    const removed = waiting.evaluate(k => new Promise(resolve => {
      window.addEventListener('storage', e => { if (e.key === k && e.newValue === null) resolve(); });
    }), key);
    await legacy.evaluate(k => { localStorage.setItem(k,'1'); localStorage.removeItem(k); }, key);
    await removed;
    await waiting.evaluate(() => window.finishMusicOpen());
    assert.equal(await saved(waiting), null);
    await cleared.close();

    const readOnly = await newContext(browser, {denial:'write'});
    const readOnlyPage = await readOnly.newPage();
    await readOnlyPage.goto(origin + '/fixture');
    await readOnlyPage.evaluate(k => localStorage.setItem(k,'1'), key);
    await loadGame(readOnlyPage);
    await openSharing(readOnlyPage);
    await readOnlyPage.keyboard.press('Enter');
    assert.equal(await saved(readOnlyPage), '1'); // storage rejected the write
    await readOnlyPage.evaluate(() => Module._gamePageReturn());
    await readOnlyPage.keyboard.press('Escape');
    await readOnlyPage.keyboard.press('Escape');
    await startRun(readOnlyPage);
    await readOnlyPage.goto(origin + '/fixture');
    assert.equal(new Set(batches.map(({body})=>body.run+":"+body.seq)).size, 1);
    await readOnly.close();

    const embedded = await newContext(browser);
    const outer = await embedded.newPage();
    await outer.goto(origin + '/fixture');
    await outer.evaluate(() => {
      const frame = document.createElement('iframe'); frame.src = '/'; document.body.appendChild(frame);
    });
    await expectFlag(outer, '1');
    await embedded.close();
    const disconnected = await newContext(browser);
    const offline = await disconnected.newPage();
    await loadGame(offline);
    await startRun(offline);
    telemetryStatus=503;
    const failure=once(server,'batch',{signal:AbortSignal.timeout(10000)});
    await offline.goto(origin+'/fixture');
    await failure;
    const lost=batches.at(-1).body;
    const outboxPrefix='rookfall.balance.outbox.';
    assert.equal(await offline.evaluate(prefix=>Object.keys(localStorage).filter(k=>k.startsWith(prefix)).length,outboxPrefix),1);
    telemetryStatus=204;
    const received=once(server,'batch',{signal:AbortSignal.timeout(10000)});
    await loadGame(offline);
    await received;
    assert.deepEqual(batches.at(-1).body,lost);
    await offline.waitForFunction(prefix=>!Object.keys(localStorage).some(k=>k.startsWith(prefix)),outboxPrefix);
    await disconnected.close();
    console.log('An upload that failed during page exit was retried with the same run and sequence after reopening.');
    for (const preset of [1, 2]) {
      const ctx = await newContext(browser);
      const test = await ctx.newPage();
      await loadGame(test);
      await startRun(test, preset);
      const done = once(server, 'batch', {signal: AbortSignal.timeout(10000)});
      await test.goto(origin + '/fixture');
      await done;
      const run = batches.at(-1).body;
      assert.equal(run.rules, 6 + preset);
      assert.equal(run.difficulty, 0);
      assert.equal(run.kit, 0);
      assert.equal(run.resumed, 0);
      await loadGame(test);
      await startRun(test);
      const resumed = once(server, 'batch', {signal: AbortSignal.timeout(10000)});
      await test.goto(origin + '/fixture');
      await resumed;
      const checkpoint = batches.at(-1).body;
      assert.equal(checkpoint.resumed, 1);
      assert.equal(checkpoint.rules, run.rules);
      assert.equal(checkpoint.difficulty, run.difficulty);
      assert.equal(checkpoint.player, run.player);
      assert.notEqual(checkpoint.run, run.run);
      await ctx.close();
    }
    console.log('Classic, Hard and Brutal reported separate rulesets at the same Ascension tier.');
    assert.deepEqual(errors, []);
    console.log('Audio database setup left explicit opt-out and cross-tab withdrawal alone. A failed opt-out stopped the current session. A fresh iframe inherited the normal default.');
  } finally {
    if (browser) await browser.close();
    await new Promise(resolve => server.close(resolve));
  }
}
main().catch(error => { console.error(error); process.exitCode = 1; });
