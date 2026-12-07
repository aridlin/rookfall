# Reproducing the milestone checks

The comparison starts at main revision `0390f4a`. Builds use the repository's 60 FPS game defaults. The benchmark renders offscreen and runs uncapped. No personal gameplay data was used.

## Simulation and checkpoints

From the repository root, using a C++17 compiler and the GLES development files on Linux:

```sh
c++ -O2 -std=c++17 -Iinclude verify.cpp -lGLESv2 -o /tmp/rookfall-verify
/tmp/rookfall-verify
for suite in verify_progression verify_combat verify_defeats; do
    c++ -O2 -std=c++17 -Iinclude -Isrc "tools/$suite.cpp" -lGLESv2 -o "/tmp/$suite"
    "/tmp/$suite"
done
c++ -O2 -std=c++17 -Iinclude ports/telemetry/client_test.cpp -lGLESv2 -o /tmp/rookfall-client-test
/tmp/rookfall-client-test
python3 -m unittest discover -s ports/telemetry
```

The general verifier traverses 64 authored first-floor layouts, checks that the ceiling rig stays inside the dungeon, tests both portrait and landscape framing, and exercises attack, repair, mint and checkpoint paths. It also reads a real v17 checkpoint written by the old executable's serializer. That fixture contains a pending draft, 21 XP toward a cost of 17, two ranks of Aftershock, one level of Boots, a relic, and a banishment. Selecting the old Boots card must spend exactly 17 XP. Saving again must retain the new level and both Boots ranks. The test also checks the stored seed, 717. The tools directory also contains input/prediction and live two-browser relay checks. [Motion and co-op tests](motion-and-feedback.md)

The campaign probe compares a fixed-input player on both revisions. Protected runs isolate progression. Ordinary-health runs expose failure modes. Both use the game's combat, drops and boss logic. Results include all tested seeds. [XP curves, campaign data and limitations](progression.md)

## Frame timings

The performance comparison separates tick, render submission and completion times. It includes a controlled crowded room, two paired runs per revision and a bounded four-weapon stress case. [Frame timings, methodology and reproduction](frame-timings.md)

## Local build sizes

Both revisions used the same compiler, dependencies and packaging procedure for each target. Sizes below are bytes. The browser row sums the JS and WebAssembly files, compressing each independently with gzip level 9. Desktop builds include their embedded game assets. The Android package includes both native ABIs and is already ZIP-compressed.

| Artifact | Baseline | Milestone | Change | gzip, baseline → milestone |
| --- | ---: | ---: | ---: | ---: |
| Linux development executable | 3,106,552 | 3,201,016 | +3.04% | 2,496,152 → 2,538,259 |
| Windows x64 executable | 5,971,456 | 6,055,424 | +1.41% | 3,556,856 → 3,596,419 |
| Android unsigned dual-ABI APK | 3,826,766 | 3,911,871 | +2.22% | 3,799,167 → 3,884,392 |
| Browser JS + WASM | 817,291 | 884,296 | +8.20% | 354,166 → 379,715 |

The baseline is `0390f4a` and the milestone game source is `7154438`. Linux and Chromium ran locally. Windows x64 used MinGW and SDL2 2.32.10. The arm64-v8a and x86_64 Android libraries and Java activity were built with NDK r27d and SDK 35, then packaged into an unsigned, aligned APK. The browser build used Emscripten 7.0.0. These measurements describe local development artifacts. Windows and Android execution still need device tests.

## Comparison footage

`tools/capture-milestone.cpp` uses the real EGL renderer and desktop audio mixer. The same fixture compiles against the old or new source tree. It stages the same input sequence, arena, targets and camera for each comparison. The weapon takes hold back level-ups. The crown takes set the boss to one health to exercise the promotion and victory paths. The final take gives a level-two rook one shard. The comparison's audio track comes from the milestone build.

```sh
source_tree=.
c++ -O2 -std=c++17 -I"$source_tree" -I"$source_tree/include" $(pkg-config --cflags opusfile) \
    tools/capture-milestone.cpp -lEGL -lGLESv2 -lSDL2 -lopusfile -o /tmp/capture-milestone
XDG_DATA_HOME="$(mktemp -d)" /tmp/capture-milestone /tmp/rook.f32 | \
    ffmpeg -f rawvideo -pixel_format rgba -video_size 640x360 -framerate 30 -i - \
        -vf vflip -pix_fmt yuv420p -c:v libx264 -y /tmp/rook-silent.mp4
ffmpeg -i /tmp/rook-silent.mp4 -f f32le -ar 32000 -ac 2 -i /tmp/rook.f32 \
    -c:v copy -c:a aac -y /tmp/rook.mp4
```

Pass `portrait` after the audio filename and use `360x640` for the reduced-effects portrait fixture. The regular browser demo uses `npm run capture` and follows a campaign through the first promotion. [Side-by-side comparison](../media/milestone-comparison.mp4) · [Browser gameplay with sound](../media/demo.mp4)

## Crowd captures and boss defeat

The 14-second comparison uses the same crowded room twice, first with standard effects and then with reduced effects. A Hammer kills three of seven pieces on video frame 17. A ram survives and another piece continues its wind-up. The second take follows a lethal hit on the Iron King through crown pickup and promotion. Both audio mixes are in the file, with the revised mix selected by default. [Watch the defeat comparison](../media/defeat-comparison.mp4)

```sh
tools/compare-defeats.sh /path/to/checkout-at-9573b4c /tmp/rookfall-defeats.mp4
```

Frame inspection found three intact fallen silhouettes in the earlier take. The new take opens gaps through the crowd as the three pieces break. Frame-by-frame review also caught the full-screen Hammer flash obscuring the lethal hit. The final build keeps the live board, the directional impact ring and the sound on captures. The fragments and surviving attack warning are visible on contact in both effects modes. An independent native check recorded one scatter cue for the three simultaneous captures, and one royal shear and one crown landing cue for the boss. The ordinary capture, scatter and royal cues last 80, 144 and 260 ms respectively. The combat suite checks the standard and reduced fragment geometry, expiry, lethal tell cancellation and single reward. The defeat suite exercises all seven weapons plus Castle in both fighter contexts, and 28 weapon-versus-monarch cases with crown pickup and checkpoint resume.

## Human playtesting

* In a crowd, watch a surviving piece’s attack warning through a multi-capture. Repeat with reduced effects and compare what you can identify before moving. Defeat the Iron King, step back, and check whether you can tell when the crown lands.
* Start a fresh Hammer and a fresh Arc run. Compare when the first offer arrives, whether the next major level is legible mid-fight, and whether the automatic grants help the build you chose.
* On difficulty +4, fight the floor-two boss with Hammer at point-blank range. Compare the time to finish with a Cards or Arc start.
* At three equipped weapons, inspect the weapon named by Grand Arsenal. Select it, pause immediately, and use the new weapon. Resume a pre-update pending hand before checking the next milestone.
* Play one crowded Bellows/Overclock encounter with reduced effects and dark mode. Check the bomb radius, enemy tells and damage cue on a physical phone speaker. Try a short drag and a full-speed reversal on both phone and controller.
* Join an online room, leave a hand open while the other rook moves, and pick a card. Repeat during an overlapping promotion. Test telemetry with a local collector, revoke consent with a batch pending and inspect the resulting report. [Collector and analysis checks](../ports/telemetry/README.md)
