# Progression and balance

At level 2 the rook chooses between specializing its starter, adding another weapon, and a third offer. Another draft arrives at level 5 and every five levels thereafter. An open slot gets a weapon offer whenever the eligible pool permits. The first card favors an equipped weapon’s specialization. The third slot rolls for an eligible Royal at 22% starting at level 5. Short pools share the available cards. A badly hurt rook may spend its choice on Field Repair.

Ordinary levels train what the player equipped. Level numbers congruent to 1 modulo 3 favor support. The others favor invested weapons and their chosen specializations. Within either group, lower ranks train first, with level-dependent rotation breaking ties. The other group fills in when the preferred group runs dry. Training checks caps, parents, mutually exclusive forks, the Workshop unlock for the yo-yo, and banishes. The rook learns Mint efficiency after operating a Mint, and repair efficiency after taking damage or investing in Patch Kit. An Arc/Bomb-only build skips Return Spring because those weapons run on independent clocks. A Quiet Bell can train Guard recharge. When everything relevant is trained, the rook banks one run Mark. Empty major pools use the ordinary path.

Weapon acquisition, a fork's first rank, and the decision to trade Castle recharge for Overclock stay in the player's hands. Choosing more weapons gives future training more places to go. A purely random grant prototype on paper could strand the starter at rank one behind a sequence of utility picks. Always raising the starter first would perversely make a second weapon a worse early pick. Alternating investment and support keeps the initial draft relevant without requiring another popup to service it.

## XP curve and draft interval

The cost from current level `L` is `3 + 2n + floor(n² / (n + 24))`, where `n = L - 1`. The first four thresholds remain 3, 5, 7 and 9 XP. The surcharge grows gradually, then approaches a linear slope in Endless. The simulation computes integer thresholds only when a level commits. The tunables are `majorInterval` and `curveKnee` in `src/upgrades.hpp`.

| Cumulative XP | Original level | Revised level | Exponential candidate |
| ---: | ---: | ---: | ---: |
| 100 | 10 | 9 | 9 |
| 300 | 17 | 16 | 15 |
| 800 | 28 | 26 | 24 |
| 1,600 | 40 | 36 | 31 |
| 2,500 | 50 | 44 | 37 |
| 10,000 | 100 | 86 | 59 |

The exponential comparison uses `3 + round(2 × expm1(0.045n) / 0.045)`, matching the old initial slope. Its late costs rise sharply even as the live enemy cap stays fixed. At the brief's estimated 1,600–2,500 XP, the original curve interrupts 39–49 times. The revised curve schedules at most 8–9 hands. A three-level interval with the early level-2 exception would schedule 13–15. A seven-level interval would allow only 6–7. The five-level interval leaves time for complementary forks without requiring maximum campaign XP. Floor length varies with how quickly the player collects seals and the Crown.

## Measured combat sample

The fixed-input probe runs the actual 60 Hz simulation. It keeps an invulnerable rook circling the entrance for 60 seconds at each floor and difficulty, with level-ups and bosses held back. It uses three seeds and three starters (Hammer, Cards and Arc), with a rank-two Chair alongside a rank-three starter on floors 4 and 8. Starting simulation time scales by 35 seconds per previous floor. Results below are group medians across the nine samples in each cell. The pressure column reports living enemies sampled once per second. These are synthetic combat samples. A person dodging, browsing cards or searching distant rooms will gather XP at different rates.

| Floor | Tier | Kills/min, original | Collected XP/min, original | Living enemies, original |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 0 | 72 | 93 | 5.15 |
| 1 | 4 | 60 | 91 | 16.28 |
| 4 | 0 | 172 | 283 | 13.63 |
| 4 | 4 | 189 | 298 | 21.27 |
| 8 | 0 | 178 | 294 | 13.20 |
| 8 | 4 | 206 | 342 | 17.87 |

In the original simulation at tier 0, the median first 3 XP arrived at 5.98 seconds. Waiting for the first level-5 hand would have taken 25.83 seconds. Floor 1 can summon its monarch after ten captures. The 3-XP hand lets the player shape that encounter. Collection range also matters. At tier 0, the Hammer, Cards and Arc floor-1 medians were 101, 93 and 63 XP/min respectively. The Arc can kill outside shard pickup range. Harder waves increase density and can increase total XP/min for a sufficiently strong build. These tests hold the build fixed so a curve comparison uses identical income.

Reproduce both revisions on Linux with the GLES development headers and a C++17 compiler. From the feature checkout, set `source_tree` to a checkout of commit `0390f4a` or to the current directory. Each row includes timing for the opening 3 and 24 XP milestones.

```sh
source_tree=.
c++ -O2 -std=c++17 -I"$source_tree/include" -I"$source_tree/src" tools/progression_probe.cpp -lGLESv2 -o /tmp/progression-probe
/tmp/progression-probe > /tmp/progression.csv
c++ -O2 -std=c++17 -Iinclude -Isrc tools/verify_progression.cpp -lGLESv2 -o /tmp/verify-progression
/tmp/verify-progression
```

## Full campaign sample

The second probe follows seals, approaches bosses, collects crowns, spends Marks at counters and uses the Arbiter's timed checker throw. It chooses cards from a fixed preference list. The rook never manually dodges or Castles. Menu choices happen immediately, so the times below count active simulated frames. The same program and seeds 19, 74 and 707 ran against both revisions. Invulnerability is a fixture for measuring a complete route. A separate cohort uses ordinary health and damage.

| Tier | Rule set | Protected victories | Median level at victory | Median draft interruptions | Median active seconds |
| ---: | --- | ---: | ---: | ---: | ---: |
| 0 | Original | 3/3 | 19 | 18 | 126.35 |
| 0 | Revised | 3/3 | 19 | 4 | 125.60 |
| 4 | Original | 3/3 | 21 | 20 | 136.02 |
| 4 | Revised | 3/3 | 21 | 5 | 162.18 |

With ordinary health each revision won one of three tier-0 runs and zero of three tier-4 runs. These low-skill scripted routes do not estimate player win rates. Their floor-8 levels are lower than the brief's estimate for typical play. Tier 4 needs human playtesting, particularly the opening two floors. The revised protected bot's median time to clear floor 2 was 24.2 seconds, compared with 14.1 on the original. These runs mix changed draft composition, combat, movement and RNG. They cannot isolate the cause to the XP curve. The campaign test also caught a stalled point-blank Hammer against a stationary monarch. The final guarded tier-4 runs all defeated that boss.

```sh
source_tree=.
c++ -O2 -std=c++17 -I"$source_tree" -I"$source_tree/include" tools/campaign_probe.cpp $(pkg-config --cflags --libs sdl2 glesv2 opusfile) -o /tmp/campaign-probe
/tmp/campaign-probe > /tmp/rookfall-campaign.csv
```

## Saves and rooms

Checkpoint v18 appends the three new upgrade ranks and the short-lived Pile Driver projectile state. A v1–17 checkpoint retains its level, partial XP, currently displayed legal cards and the exact cost of its outstanding level. Paying that cost installs the new curve. Hot-seat and network co-op maintain separate XP, ranks, bans, and receipts for each rook. An online hand reserves that seat’s level until the selected card commits. The other rook and the world keep running, and additional XP carries forward. A single tick processes at most five consecutive automatic level rewards before returning to combat.

Deploy the updated relay alongside the matching game build for online rooms. Protocol 8 keeps these clients together. The updated relay still hosts earlier client versions in separate rooms. Workshop, cloud-slot and profile envelope formats retain their existing layouts.
