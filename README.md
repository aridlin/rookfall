# Rookfall

A ceiling-mounted CCTV camera follows your rook through a dungeon of hostile chess pieces. Start with a pneumatic hammer, steel chair, or throwing cards. Collect seals to draw out the Iron King, take his crown, and carry your build down to the next floor.

**[Play in your browser](https://aridlin.pl/rookfall/)** · **[Download for Linux, Windows or Android](https://github.com/aridlin/rookfall/releases/latest)** · **[Watch the gameplay demo with sound](media/demo.mp4)**

[![Gameplay from the current demo showing the Iron King encounter](media/iron-king.png)](media/demo.mp4)

<p>
  <img src="media/menu.png" alt="Starting weapon selector and dungeon entry on the main menu" width="49%">
  <img src="media/promotion.png" alt="Choosing a permanent promotion after collecting the Iron King’s crown" width="49%">
</p>

The Git hook records the staged game when its source, assets, or capture tools change and commits the new media alongside the update. Each revision of this README shows its own screenshots.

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

## Update the preview

Install FFmpeg, activate Emscripten 7.0.0, and run `npm ci` and `npx playwright install chromium`. Enable automatic captures once per clone with `git config core.hooksPath .githooks`. Normal commits that change the game then record a seeded run through the first promotion, verify combat and audio, and stage the screenshots and video with the source. Documentation-only commits reuse the previous recording.

If Emscripten or Chromium lives outside your shell path, set `git config rookfall.emsdk /path/to/emsdk` or `git config rookfall.chrome /path/to/chrome`. To record manually, run `./build.sh web` and `npm run capture`.

The sound effects are recorded CC0 samples, stored as 8 kHz mono ADPCM. [Recording credits](public/CREDITS.txt) · [Roboto Condensed font license](FONT-LICENSE.txt) · [GLM license](include/glm/LICENSE)
