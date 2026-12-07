# Frame timings

The native offscreen benchmark ran on an AMD EPYC 9V74 cloud VM using a surfaceless EGL pbuffer and llvmpipe (LLVM 19.1.7, 256-bit). It had no physical render node. These measurements exercise the Linux simulation, renderer and software rasterizer. GPU timings on integrated graphics and thermal behavior on Android still require hardware testing.

## Compared workloads

* **Opening campaign.** Seed 707, a Hammer starter, automated movement and upgrade selection, 1280 × 720, graph off. Identical inputs can yield different enemy positions or choices under the two rulesets.
* **Crowded room.** The same seeded positions, 38 pieces, 48 projectile slots, boss pressure and a fresh hammer impact every 45 frames, 1920 × 1080, graph on.
* **Four-weapon build.** The crowded fixture also equips Hammer, Cards, Arc Lance and Bomb, arms split/bank shots, activates the arc and throws an Overclock bomb. This fixture measures the new ruleset only.

The matched driver uses a fixed 60 Hz simulation step and an uncapped render loop. It warms up for 120 frames and records 480 frames per short run. Each paired workload runs baseline, candidate, candidate, baseline. Both binaries were compiled with GCC 14.2 and `-O2`. Both ran on CPUs 1 and 2, using the same shader cache and two llvmpipe worker threads. Concurrent builds and media captures finished before the controlled comparison.

Simulation time covers `tickFrame`. Submission covers the wall time in `render`, which can include a driver stall. Completion covers the entire frame from simulation through `glFinish`. The latter waits for the rasterizer. It stops before presentation to a display. Measuring input-to-display latency requires the device and display.

The original benchmark repeatedly invoked the first Royal Relic card during its transition and reset the iris every frame. In a 2,520-tick baseline reproduction it spent 1,886 ticks at that draft on floor one. The repaired driver submitted the choice once. Repeating the simulation produced 2,482 play ticks on the baseline and 2,488 on the candidate. Timing comparisons use the repaired driver for both revisions.

## Defeat presentation at `7154438`

This opening comparison uses main (`0390f4a`) and the first lethal-hit presentation update (`7154438`). The defeat comparison uses the preceding milestone (`9573b4c`) as its control, isolating the new lethal-hit presentation. Each workload used the same short driver in baseline, candidate, candidate, baseline order. Captures and builds for that revision completed before measurement. A browser room smoke check used other logical CPUs during part of the session. [All 3,840 timing rows](../tools/fixtures/defeat-timings.csv.gz)

| Fixture and game source | Frames | Simulation median / p95 | Submission median / p95 | Completion wait median / p95 | Complete median / p95 | Complete p99 / max | Peak triangles / draws |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 720p opening, main | 960 | 0.009 / 0.019 | 1.182 / 2.212 | 8.366 / 13.213 | 9.757 / 15.695 | 37.358 / 117.543 | 12,619 / 6 |
| 720p opening, `7154438` | 960 | 0.010 / 0.032 | 1.192 / 2.292 | 7.568 / 12.459 | 8.911 / 15.018 | 34.277 / 114.591 | 19,368 / 5 |
| 1080p defeats, preceding milestone | 960 | 0.014 / 0.030 | 3.383 / 9.570 | 33.584 / 53.120 | 37.336 / 67.034 | 106.894 / 208.063 | 25,652 / 6 |
| 1080p defeats, `7154438` | 960 | 0.014 / 0.034 | 2.842 / 4.236 | 21.345 / 41.982 | 24.075 / 45.341 | 107.127 / 226.520 | 24,823 / 6 |

The opening p95 at `7154438` was 0.677 ms lower than main in this comparison. The p95 regression observed during development is recorded below. Frames over 16.67 ms numbered 36 on main and 38 on `7154438`. Boss-active p95 changed from 14.496 to 15.516 ms (216 and 358 frames), while the boss-inactive p95 changed from 15.843 to 13.860 (744 and 602). Full-screen hammer contact frames fell from 50 to 20. The revised game continued to show local recoil on lethal hits.

The defeat fixture uses a 96-tick cycle. On tick 8 it applies lethal damage to 36 ordinary pieces and kills the 37th with a simulated hammer strike. On tick 34 the hammer kills the boss. The four fighting monarchs rotate across cycles. Damage calls and ticks are inside the measured interval. Both binaries recorded all 185 ordinary captures and five boss defeats per run. In the first 20 frames after each crowd capture, p95 completion fell from 83.929 to 60.030 ms (200 frames each). During the first 34 boss-defeat frames it fell from 69.219 to 27.579 ms (340 each). Lethal contacts used the full-screen capture effect on 100 control frames and zero frames at `7154438`.

Long stalls remain on this software renderer. The defeat p99 stayed near 107 ms and the slowest frame at `7154438` reached 226.520 ms. The peaks were distributed across the effect and later frames, including frame 47 of a cycle, outside either lethal tick. Physical GPU frame pacing remains a hardware check.

## Hammer contact correction

The 1080p `graph deaths short` fixture was repeated after the Hammer gained a contact mark at the struck piece. Both builds used the same driver, shader cache, two llvmpipe threads and CPUs 1–2. Other builds used separate logical CPUs on the shared VM. Each run warmed up for 120 frames and measured 480. Run order was control, correction, correction, control. [All 1,920 timing rows](../tools/fixtures/hammer-contact-timings.csv.gz)

| Game source | Complete frame median / p95 | First seven frames after a lethal Hammer contact, median / p95 | Peak draws |
| --- | ---: | ---: | ---: |
| Previous build (`1ecb252`) | 25.335 / 51.433 ms | 29.066 / 51.418 ms | 6 |
| Contact correction (`2231079`) | 23.191 / 43.471 ms | 27.613 / 43.186 ms | 6 |

Each build contributed 960 frames, including 140 in the contact windows. All four runs recorded 185 ordinary captures and five monarch defeats. Their per-frame gameplay traces matched, with SHA-256 `7ca11b1ec1727978a1988880439f45d6e24ed3990aa6e1cab316b13d4bc8ddb9` over the `frame,king,damage,playing` columns as newline-terminated CSV rows without a header. The two control runs had complete-frame p95 values of 42.426 and 55.221 ms, and the slowest correction frame reached 251.337 ms. These measurements cover lethal Hammer contacts in this software-rendered fixture. Surviving hits and physical GPU performance require separate measurements.

## Original milestone

The controls use game source from main at `0390f4a`. The candidate was built from the working tree containing the milestone's combat and motion implementation, committed as `aedc288`. The dedicated defeat animation and audio changes were added afterwards. The archive contains all 4,320 measured rows at the precision written by the benchmark. The defeat comparison at `7154438` uses an explicit game revision for each trace. [Original milestone traces](../tools/fixtures/milestone-timings.csv.gz)

Values are milliseconds, shown as median / p95 over the two runs pooled for each revision. CPU submission and the completion wait are measured separately. Percentiles of separate phases do not add to a frame percentile. The maximums include occasional long stalls.

| Fixture and revision | Timed frames | Simulation | Render submission | Completion wait | Complete frame | Complete p99 / max | Peak triangles / draws |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Opening, baseline | 960 | 0.008 / 0.030 | 1.141 / 3.423 | 7.987 / 12.216 | 9.323 / 14.429 | 43.511 / 129.126 | 12,619 / 6 |
| Opening, candidate | 960 | 0.010 / 0.059 | 1.189 / 4.987 | 8.411 / 13.464 | 9.714 / 19.294 | 51.791 / 113.741 | 19,429 / 5 |
| Crowded, baseline | 960 | 0.020 / 0.037 | 4.096 / 9.335 | 40.705 / 56.461 | 45.474 / 63.100 | 89.709 / 151.772 | 26,364 / 7 |
| Crowded, candidate | 960 | 0.021 / 0.036 | 3.954 / 8.084 | 38.154 / 54.023 | 42.726 / 60.004 | 77.146 / 127.323 | 26,550 / 7 |
| Four weapons, candidate | 480 | 0.021 / 0.039 | 4.252 / 8.497 | 42.436 / 62.916 | 47.447 / 71.303 | 92.662 / 120.008 | 30,579 / 8 |

The opening p95 increased by 4.865 ms on this software renderer. Frames exceeding 16.67 ms increased from 41 to 56 of 960. The median for the two baseline opening runs ranged from 8.687 to 10.926 ms. In the repeated crowded scene, candidate median and p95 were lower, and all 960 frames reached gameplay. The separate four-weapon fixture completed with eight draw calls at its peak.

| Opening subset | Baseline frames | Candidate frames | Baseline complete p95 | Candidate complete p95 | Baseline / candidate over 16.67 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Boss active | 216 | 358 | 20.15 | 21.27 | 14 / 22 |
| Boss inactive | 744 | 602 | 13.96 | 18.43 | 27 / 34 |
| Hammer hit frame | 50 | 50 | 35.44 | 41.55 | 14 / 12 |
| Gameplay outside hammer hit frames | 904 | 908 | 13.63 | 16.00 | 27 / 42 |

The campaign changed its build as well as its boss exposure. Cards were the active weapon on 294 baseline frames. Hammer stayed active throughout the candidate opening. A deterministic replay recovered the hit-frame and screen classifications, and its boss state and damage counters agreed on every measured frame. The opening p95 increase persisted outside hit frames. Both submission and waiting grew in that subset. Candidate peak triangles occurred in the new draft, which accounted for two frames. Timings alone cannot separate llvmpipe worker scheduling, driver synchronization and rendering work on individual frames. The original, contended runs were excluded from the table. These historical frame timings were measured with sharing disabled. The separate telemetry probe measures local recording and batching with sharing enabled. Upload cost on a physical device remains unmeasured. [Telemetry measurements](../ports/telemetry/README.md#client-cpu-probe)

### Fixed-pose renderer and HUD attribution

A second fixture kept the camera, six enemies, rook and XP unchanged at 720p. Every 16th frame it started the same hammer capture. Each revision ran twice with 64 warm-up and 320 measured frames per run. It recorded wall time and calling-thread CPU time around submission and completion. These wall measurements include the software rasterizer’s work. [Fixed-pose diagnostic](../tools/frame-pose.cpp)

| Fixed-pose subset | Frames per revision | Baseline complete median / p95 | Milestone complete median / p95 | Baseline / milestone main-thread CPU p95 |
| --- | ---: | ---: | ---: | ---: |
| Ordinary scene | 440 | 9.386 / 13.796 | 9.045 / 12.008 | 1.670 / 1.695 |
| Hammer capture | 200 | 8.977 / 41.125 | 8.890 / 42.195 | 1.412 / 2.312 |

Among the slowest 5% of matched impact frames, median CPU time on the calling thread was 0.69 ms on main and 0.71 ms on the pre-defeat milestone. The median wall time outside that thread was 41.82 and 41.86 ms. Waiting or descheduling accounted for most of these stalls. The measurement combines time waiting for llvmpipe workers and time the OS spent running other threads. It cannot apportion those costs.

We also rebuilt the same `9573b4c` game twice and changed only the level/XP meter, substituting the original meter for the new milestone readout. The new meter added 420 HUD triangles. In ordinary poses median main-thread CPU time for the complete frame rose from 1.166 to 1.180 ms. Frame completion median / p95 changed from 9.818 / 17.284 to 9.749 / 11.973 ms. The first campaign comparison recorded a longer tail. The isolated meter comparison showed similar median completion with either readout, supporting the decision to keep the next draft visible.

## Reproduction

Copy the current `bench.cpp` to an empty directory outside both trees so its include path selects the desired checkout. Build with the native development headers for EGL, GLES3, SDL2 and opusfile.

```sh
cp bench.cpp /tmp/rookfall-pair.cpp
c++ -O2 -std=c++17 -DROOK_BENCH_LEGACY -I"$base_tree" -I"$base_tree/include" \
    $(pkg-config --cflags opusfile) /tmp/rookfall-pair.cpp \
    -lEGL -lGLESv2 -lSDL2 -lopusfile -pthread -o /tmp/bench-base
c++ -O2 -std=c++17 -I"$candidate_tree" -I"$candidate_tree/include" \
    $(pkg-config --cflags opusfile) /tmp/rookfall-pair.cpp \
    -lEGL -lGLESv2 -lSDL2 -lopusfile -pthread -o /tmp/bench-next
export LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 SDL_AUDIODRIVER=dummy
taskset -c 1,2 /tmp/bench-base surfaceless ordinary-base.csv short
taskset -c 1,2 /tmp/bench-next surfaceless stress-next.csv graph stress short
taskset -c 1,2 /tmp/bench-next surfaceless arsenal-next.csv graph arsenal short
taskset -c 1,2 /tmp/bench-next surfaceless deaths-next.csv graph deaths short
```

Set `base_tree` to `0390f4a` for the campaign comparison or `9573b4c` for the defeat fixture. Set `candidate_tree` to the game revision under test. Run both binaries in the specified order for each paired fixture, using a distinct CSV filename every time. The fixed-pose tool uses the same include and link flags and accepts a single output CSV path. Omit `short` for 2,400 timed ordinary frames or 1,680 timed stress frames. For hardware measurements use the actual render device supported by the benchmark and remove the software-rendering override.
