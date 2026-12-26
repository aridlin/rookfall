const { chromium } = require('playwright');
const { spawn, execFileSync } = require('node:child_process');
const { once } = require('node:events');
const fs = require('node:fs');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');

const root = path.resolve(__dirname, '..');
const media = path.join(root, 'media');
const fps = 24;
const viewport = { width: 896, height: 504 };

// Advance the actual browser game's frame loop one recorded frame at a time.
function setupCapture() {
  window.rookfallCapture = true;
  localStorage.setItem('rookfall.setup.1', 'done');
  let now = 100;
  let pending = [];
  window.requestAnimationFrame = fn => pending.push(fn);
  window.advance = () => {
    now += 1000 / 24;
    const batch = pending;
    pending = [];
    batch.forEach(fn => fn(now));
  };
  const getRandom = crypto.getRandomValues.bind(crypto);
  crypto.getRandomValues = a => {
    if (a instanceof Uint32Array && a.length === 1) { a[0] = 1; return a; }
    return getRandom(a);
  };
  window.audioEvents = [];
  window.musicEvents = [];
  const mediaPlay = HTMLMediaElement.prototype.play;
  const mediaPause = HTMLMediaElement.prototype.pause;
  HTMLMediaElement.prototype.play = function (...args) {
    if (this === Module.trackPlayer) {
      const file = new URL(this.src).pathname.split('/').pop();
      musicEvents.push([window.captureFrame, file, this.rookfallVolume]);
    }
    return mediaPlay.apply(this, args);
  };
  HTMLMediaElement.prototype.pause = function (...args) {
    if (this === Module.trackPlayer && !this.paused)
      musicEvents.push([window.captureFrame, '', 0]);
    return mediaPause.apply(this, args);
  };
  window.captureSampleRate = 0;
  window.clips = {};
  const start = AudioBufferSourceNode.prototype.start;
  const connect = AudioBufferSourceNode.prototype.connect;
  const gains = new WeakMap();
  AudioBufferSourceNode.prototype.connect = function (node, ...args) {
    if (node instanceof GainNode) gains.set(this, node);
    return connect.call(this, node, ...args);
  };
  AudioBufferSourceNode.prototype.start = function (...args) {
    const id = Module.sounds.indexOf(this.buffer);
    if (id >= 0) {
      if (window.captureSampleRate && this.buffer.sampleRate !== window.captureSampleRate)
        throw Error('Capture received mixed audio sample rates');
      window.captureSampleRate = this.buffer.sampleRate;
      audioEvents.push([window.captureFrame, id, gains.get(this)?.gain.value ?? 1, this.playbackRate.value]);
      clips[id] ??= Array.from(this.buffer.getChannelData(0));
    }
    return start.apply(this, args);
  };
}

async function capture(page, tmp) {
  const media = path.join(tmp, 'media');
  fs.mkdirSync(media);
  const video = path.join(tmp, 'silent.mp4');
  const enc = spawn('ffmpeg', ['-v', 'error', '-y', '-f', 'image2pipe', '-framerate', String(fps),
    '-i', '-', '-c:v', 'libx264', '-preset', 'veryfast', '-threads', '4', '-crf', '22',
    '-pix_fmt', 'yuv420p', video], { stdio: ['pipe', 'ignore', 'inherit'] });
  const finished = once(enc, 'close');
  let held = new Set(), dwell = 0, afterPromotion = 0, frames = 0;
  let sawCombat = false, sawUpgrade = false, sawKing = false, sawPromotion = false, savedDraft = false;
  try {
    for (let f = 0; f < fps * 85; f++) {
      if (f === 15) {
        await page.keyboard.press('ArrowDown');
        await page.keyboard.press('ArrowRight');
        await page.keyboard.press('Enter');
      }
      if (f === 33) {
        for (let i=0;i<4;i++) await page.keyboard.press('Tab');
        await page.keyboard.press('Enter');
      }
      if (f === 38) {
        await page.keyboard.press('ArrowRight');
        await page.keyboard.press('Enter');
      }
      if (f === 43) await page.keyboard.press('Escape');
      // Let the new title render its focus stops before moving left.
      if (f === 45) await page.keyboard.press('Escape');
      if (f === 46) await page.keyboard.press('ArrowLeft');
      if (f === 47) await page.keyboard.press('Enter');
      if (f === 76) await page.keyboard.press('ArrowRight');
      if (f === 82) await page.keyboard.press('ArrowDown');
      if (f === 86) await page.keyboard.press('Enter');
      if (f === 108 || f === 116) await page.keyboard.press('Escape');
      if (f === 120) await page.keyboard.press('3');
      if (f === 122) await page.keyboard.down('Enter');
      if (f === 126) { await page.keyboard.up('Enter'); await page.waitForTimeout(100); }
      if (f === 128 && await page.evaluate(() => Module._gameScreen() === 37)) await page.keyboard.press('Enter');
      if (f === 132 && await page.evaluate(() => Module._gameScreen() === 16)) await page.keyboard.press('Escape');
      if (f === 139) await page.keyboard.press('c');
      if (f === 175) await page.keyboard.press('ArrowRight');
      if (f === 202) {
        const [photo] = await Promise.all([page.waitForEvent('download'), page.keyboard.press('Enter')]);
        await photo.saveAs(path.join(media, 'selfie.png'));
      }
      if (f === 230) await page.keyboard.press('c');
      const state = await page.evaluate(f => {
        window.captureFrame = f;
        advance();
        const value = Module._gameValue;
        return { screen: Module._gameScreen(), x: value(0), z: value(1), floor: value(10),
          hits: value(13), swings: value(3), captures: value(4), hp: value(14), king: value(15), defeated: value(16),
          lootX: value(18), lootZ: value(19), offers: [20, 21, 22].map(i => value(i)) };
      }, f);
      const next = new Set();
      if (state.screen === 1) {
        if (state.floor > 1 && afterPromotion === 10) await page.keyboard.press('Space');
        dwell = 0;
        sawCombat ||= state.hits > 0 || state.swings > 0 || state.captures > 0;
        if (!state.king || state.defeated || state.hp <= 2) {
          if (Math.abs(state.x - state.lootX) > .27) next.add(state.x < state.lootX ? 'd' : 'a');
          if (Math.abs(state.z - state.lootZ) > .27) next.add(state.z < state.lootZ ? 's' : 'w');
        }
      } else if (state.screen === 34 && ++dwell > 18) {
        await page.keyboard.press('1');
      } else if (state.screen === 3 && ++dwell > 18) {
        // Complement the starter's ricochet volley with Arc Lance, Hammer
        // or Guard. The hand comes from the regular milestone draft.
        const choice = [31, 0, 5, 6, 24, 8].map(id => state.offers.indexOf(id)).find(i => i >= 0) ?? 0;
        await page.keyboard.press(String(choice + 1));
        sawUpgrade = true;
        dwell = 0;
      } else if (state.screen === 6 && ++dwell > 27) {
        await page.keyboard.press('1');
        sawPromotion = true;
        dwell = 0;
      }
      for (const k of held) if (!next.has(k)) await page.keyboard.up(k);
      for (const k of next) if (!held.has(k)) await page.keyboard.down(k);
      held = next;
      const frame = await page.screenshot({ type: 'png' });
      if (f === 100 && state.screen === 2) fs.writeFileSync(path.join(media, 'soundtrack.png'), frame);
      if (f === 36 && state.screen === 8) fs.writeFileSync(path.join(media, 'workshop-gear.png'), frame);
      if (f === 42 && state.screen === 11) fs.writeFileSync(path.join(media, 'achievements.png'), frame);
      if (f === 31 && state.screen === 8) fs.writeFileSync(path.join(media, 'workshop.png'), frame);
      if (f === 72 && state.screen === 2) fs.writeFileSync(path.join(media, 'settings.png'), frame);
      if (state.screen === 3 && dwell === 9 && !savedDraft) {
        fs.writeFileSync(path.join(media, 'draft.png'), frame);
        savedDraft = true;
      }
      if (f === 12) fs.writeFileSync(path.join(media, 'menu.png'), frame);
      if (state.king && !sawKing && state.screen === 1) {
        fs.writeFileSync(path.join(media, 'iron-king.png'), frame);
        sawKing = true;
      }
      if (state.screen === 6 && dwell === 9) fs.writeFileSync(path.join(media, 'promotion.png'), frame);
      if (!enc.stdin.write(frame)) await once(enc.stdin, 'drain');
      frames++;
      if ((state.floor > 1 && ++afterPromotion > 35) || state.screen === 5) break;
    }
  } finally { enc.stdin.end(); }
  if ((await finished)[0] !== 0) throw Error('Video encoding failed');
  const { audioEvents, musicEvents, clips, sampleRate } = await page.evaluate(
    () => ({ audioEvents, musicEvents, clips, sampleRate: window.captureSampleRate }));
  if (!musicEvents.some(([, file]) => /^music-breakcore\.(ogg|mp3)$/.test(file)))
    throw Error('Capture did not play the default soundtrack');
  const snapshots = ['selfie', 'menu', 'workshop', 'workshop-gear', 'achievements', 'settings', 'soundtrack', 'draft', 'iron-king', 'promotion'];
  const missing = snapshots.filter(name => !fs.existsSync(path.join(media, name + '.png')));
  if (missing.length || !savedDraft || !sawCombat || !sawUpgrade || !sawKing || !sawPromotion || !afterPromotion || !audioEvents.length)
    throw Error('Incomplete gameplay capture: '+JSON.stringify({missing,savedDraft,sawCombat,sawUpgrade,sawKing,sawPromotion,afterPromotion,sounds:audioEvents.length}));
  const pcm = new Float32Array(2 * Math.round(frames * sampleRate / fps));
  for (const [frame, sample, gain, pitch] of audioEvents) {
    const at = 2 * Math.round(frame * sampleRate / fps);
    const clip = clips[sample];
    for (let i = 0; i * pitch < clip.length && at + 2 * i < pcm.length; i++) {
      const position = i * pitch;
      const sampleIndex = Math.floor(position);
      const next = clip[Math.min(sampleIndex + 1, clip.length - 1)];
      const value = (clip[sampleIndex] + (next - clip[sampleIndex]) * (position - sampleIndex)) * gain;
      pcm[at + 2 * i] += value;
      pcm[at + 2 * i + 1] += value;
    }
  }
  const decoded = new Map();
  let current = '', offset = 0;
  for (let i = 0; i < musicEvents.length; i++) {
    const [frame, file, gain] = musicEvents[i];
    if (!/^music-[a-z]+\.(ogg|mp3)$/.test(file)) continue;
    if (file !== current) { current = file; offset = 0; }
    if (!decoded.has(file)) {
      const bytes = execFileSync('ffmpeg', ['-v', 'error', '-i', path.join(root, 'public', file),
        '-f', 'f32le', '-ar', String(sampleRate), '-ac', '2', 'pipe:1'], { maxBuffer: 128 * 1024 * 1024 });
      decoded.set(file, new Float32Array(bytes.buffer, bytes.byteOffset, bytes.byteLength / 4));
    }
    const track = decoded.get(file);
    const start = 2 * Math.round(frame * sampleRate / fps);
    const end = Math.min(pcm.length, 2 * Math.round((musicEvents[i + 1]?.[0] ?? frames) * sampleRate / fps));
    for (let at = start; at < end; at++) {
      pcm[at] += track[offset] * gain;
      offset = (offset + 1) % track.length;
    }
  }
  let peak = 0;
  for (const sample of pcm) peak = Math.max(peak, Math.abs(sample));
  if (peak > .98) {
    const scale = .98 / peak;
    for (let i = 0; i < pcm.length; i++) pcm[i] *= scale;
  }
  const audio = path.join(tmp, 'audio.f32');
  fs.writeFileSync(audio, Buffer.from(pcm.buffer));
  execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', video, '-f', 'f32le', '-ar', String(sampleRate), '-ac', '2',
    '-i', audio, '-c:v', 'copy', '-c:a', 'aac', '-b:a', '128k', '-movflags', '+faststart',
    path.join(media, 'demo.mp4')]);
  console.log('Captured', frames, 'frames and', audioEvents.length, 'sound cues.');
}

async function main() {
  const files = { '/': ['index.html', 'text/html'], '/rook-runtime.js': ['rook-runtime.js', 'text/javascript'],
    '/rook-runtime.wasm': ['rook-runtime.wasm', 'application/wasm'],
    '/rooms.js': ['rooms.js', 'text/javascript'], '/cloud.js': ['cloud.js', 'text/javascript'], '/icon.svg': ['icon.svg', 'image/svg+xml'] };
  const server = http.createServer((req, res) => {
    const music = /^\/music-[a-z]+\.(ogg|mp3)$/.exec(req.url);
    const asset = files[req.url] || (music ? [req.url.slice(1), music[1] === 'ogg' ? 'audio/ogg' : 'audio/mpeg'] : null);
    if (!asset) { res.writeHead(404).end(); return; }
    res.setHeader('content-type', asset[1]);
    fs.createReadStream(path.join(root, 'public', asset[0])).on('error', () => res.destroy()).pipe(res);
  });
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'rookfall-'));
  fs.mkdirSync(media, { recursive: true });
  let browser;
  try {
    server.listen(0, '127.0.0.1');
    await once(server, 'listening');
    browser = await chromium.launch({ executablePath: process.env.CHROME_PATH, args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
    const page = await browser.newPage({ viewport });
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    page.on('console', message => {
      if (/WebGL.*(?:INVALID_|OUT_OF_MEMORY)/.test(message.text())) errors.push(message.text());
    });
    await page.addInitScript(setupCapture);
    await page.goto('http://127.0.0.1:' + server.address().port);
    await page.waitForFunction(() => window.Module?._gameScreen?.() === 0, null, { polling: 100 });
    await capture(page, tmp);
    if (errors.length) throw Error(errors.slice(0, 3).join("\n"));
    const captured = path.join(tmp, 'media');
    for (const name of fs.readdirSync(captured)) fs.copyFileSync(path.join(captured, name), path.join(media, name));
  } finally {
    await browser?.close();
    server.close();
    fs.rmSync(tmp, { recursive: true, force: true });
  }
}
main().catch(e => { console.error(e); process.exitCode = 1; });
