# Rookfall

A ceiling-mounted CCTV camera follows your rook through a dungeon of hostile chess pieces. Start with a pneumatic hammer, steel chair, or throwing cards. Collect seals to draw out the Iron King, take his crown, and carry your build down to the next floor.

**[Play in your browser](https://aridlin.pl/rookfall/)** · **[Download for Linux, Windows or Android](https://github.com/aridlin/rookfall/releases/latest)** · **[Watch the gameplay demo with sound](https://github.com/aridlin/rookfall/blob/previews/demo.mp4)**

[![Gameplay from the current demo showing the Iron King encounter](https://raw.githubusercontent.com/aridlin/rookfall/previews/iron-king.png)](https://github.com/aridlin/rookfall/blob/previews/demo.mp4)

<p>
  <img src="https://raw.githubusercontent.com/aridlin/rookfall/previews/menu.png" alt="Starting weapon selector and dungeon entry on the main menu" width="49%">
  <img src="https://raw.githubusercontent.com/aridlin/rookfall/previews/promotion.png" alt="Choosing a permanent promotion after collecting the Iron King’s crown" width="49%">
</p>

The screenshots and video are recorded from the playable WebAssembly build. [Preview workflow](tools/preview-workflow.yml) · [Recorded source revision](https://github.com/aridlin/rookfall/blob/previews/source-revision.txt)

## Play

Move with WASD, the arrow keys, or a touch drag. Attacks fire automatically. Pick up shards to draft upgrades and repair crosses to recover health. Press Escape or tap the pause icon to pause or save and quit. Continue resumes a run on the same device and browser or app installation.

On the title screen, tap the weapon or use Left/Right to cycle the loadout. Use Up/Down to focus a button and release Enter or Space to select it. Press F3 for frame timings, or enable the graph under Settings. Accent color, dither size, and sound are configurable.

## Build

The game uses C++17 and a three-tone GPU renderer. The dungeon, directional chess sprites, weapon geometry, and menus come from the same source on all four targets. The browser host supplies a canvas. SDL2 handles desktop platform services, and Android uses a native activity.

| Target | Build |
| --- | --- |
| Linux | Install SDL2 and OpenGL ES 3 development files, a C++ compiler, and pkg-config. Run `./build.sh native`, then `./rookfall`. |
| Browser | Activate Emscripten 7.0.0, run `./build.sh web`, then `python3 -m http.server --directory public`. |
| Windows x64 | On Linux with MinGW-w64, set `SDL2_MINGW` to the x64 SDL2 development tree and run `ports/windows/build.sh`. Keep the generated EXE and SDL2.dll together. |
| Android | On Linux, set `ANDROID_HOME`, `ANDROID_NDK_HOME`, `APK_KEYSTORE`, `APK_KEY_ALIAS`, and `APK_STORE_PASS`. Run `ports/android/build.sh` with SDK 35, build-tools 35.0.0, and NDK r27. |

To record the README media locally, build the browser target, install FFmpeg, run `npm ci`, then `npx playwright install chromium` and `npm run capture`. Files appear in `media/`. Set `CHROME_PATH` to use an existing Chromium executable.

The sound effects are recorded CC0 samples, stored as 8 kHz mono ADPCM. [Recording credits](public/CREDITS.txt) · [Roboto Condensed font license](FONT-LICENSE.txt) · [GLM license](include/glm/LICENSE)
