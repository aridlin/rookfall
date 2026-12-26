# Rookfall balancing observations

## Player controls and scope

Balance Data defaults to on when this device has no saved sharing setting. An existing on or off setting carries over.

Use **Settings → Balance Data** to change sharing on this device. Turning it on starts collection with the next eligible run. Turning it off immediately stops recording, discards pending batches and stores an explicit off preference. A request already handed to the operating system may reach the collector. The preference is stored outside cloud saves. The game, Workshop, multiplayer and cloud saves work with sharing off.

A fresh random 128-bit identifier links batches from one continuous run. Resuming a checkpoint or entering Endless starts a new identifier. A second random 128-bit identifier counts repeat observations from the same player. It is shared across devices and save profiles signed into the same cloud account. Signed-out play uses a device-local identifier. Older builds and accounts awaiting their first identity sync can submit without a player ID. The game holds a maximum of seven waiting batches and one active batch, up to 32 KiB each. The browser stores this outbox in local site storage and native builds use the app-data directory. Leaving the game preserves unsent batches for up to seven days. The receiver deduplicates retries using the run and sequence. A full outbox drops the oldest waiting batch. Transport failures back off up to five minutes. Turning sharing off clears the outbox.

The schema contains combat counts, foreground durations, floor and level progression, draft offers, choices, equipped gear, difficulty, Workshop purchase bits, platform and game version. The player ID carries no username, PIN, email, hardware information, cloud key, room code, chat or precise location. In co-op the host can share one observation of the game it simulates. Weapon damage, defeats, XP gained, Castles, interruptions, incoming damage and healing combine both rooks. The host's progression, health and final build describe the primary rook. Couch co-op includes both players' offered hands with each seat's build. An online guest whose device has sharing enabled sends their own levels, offers and decisions under a separate random ID. Guest-choice batches carry zero party counters, and the two devices exchange no telemetry identifiers or preferences. The report never joins the two accounts of a game. Do not divide party XP by primary levels to infer an XP curve. Sandbox, automated benchmarks and debug sessions are excluded by the current client. Campaign and Endless have separate cohorts.

## Local development and deployment

The collector is an independent Python 3.10+ standard-library process bound to loopback, with a private SQLite database. The relay and cloud slot service have no dependency on it. Run from the repository root, using a private path outside every document root.

```sh
python3 ports/telemetry/collector.py --db /tmp/rookfall-local-observations/balance.sqlite --port 8766
```

Android sends balance data to Rookfall’s built-in HTTPS address. A launcher can specify an alternate room or cloud-save server without changing the balance destination.

For a desktop loopback telemetry-only test, use `ROOKFALL_SERVER=http://127.0.0.1:8766/`. To exercise cloud saves and rooms simultaneously, route each endpoint on the same origin to its own service. Use HTTPS for live traffic.

For the existing Apache deployment, install the collector outside the web root and run it under a separate unprivileged account. Give that account a dedicated 0700 state directory and a separate quota or volume. Example systemd service unit, with the installed file at `/opt/rookfall/telemetry/collector.py`:

```ini
[Unit]
Description=Rookfall optional balancing collector
After=network.target

[Service]
DynamicUser=yes
StateDirectory=rookfall-telemetry
StateDirectoryMode=0700
UMask=0077
ExecStart=/usr/bin/python3 /opt/rookfall/telemetry/collector.py --db /var/lib/rookfall-telemetry/balance.sqlite --proxy-peer
NoNewPrivileges=yes
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes
MemoryMax=128M
TasksMax=16
Restart=on-failure

[Install]
WantedBy=multi-user.target
```

Enable Apache `proxy`, `proxy_http` and `headers`. Mount the exact path alongside the game's existing endpoints. Adjust the prefix if the public game lives elsewhere.

```apache
ProxyPassMatch "^/rookfall/telemetry-v1$" "http://127.0.0.1:8766/telemetry-v1" connectiontimeout=1 timeout=5 max=4 retry=1
<LocationMatch "^/rookfall/telemetry-v1$">
    LimitRequestBody 32768
    RequestHeader set X-Rookfall-Source "expr=%{REMOTE_ADDR}"
</LocationMatch>
SetEnvIf Request_URI "^/rookfall/telemetry-v1$" skip_balance_access_log
```

Add `env=!skip_balance_access_log` to the virtual host's existing `CustomLog` directives, combining existing exclusion conditions if applicable. Suppress identifiers and body/header capture on this route in upstream CDN, proxy, error tracing and security logs as well. If a trusted CDN is in front of Apache, configure the usual trusted-client-address handling there. The collector reads the overwritten header only with `--proxy-peer`; its backend port must stay private. Without that option it limits the direct socket peer. Production Apache configuration has to be tested on the deployment host.

The collector permits eight in-flight connections, a four-second socket timeout, 60 requests per peer per minute and 1,200 total per minute. Only the current request holds the incoming address. The rate table stores a keyed 16-byte digest in memory and rotates its random key on the next active minute. Shutdown discards the table. No client address is written to SQLite or application access logs. JSON validation accepts only the schema below. Bodies with unknown keys, oversized arrays, invalid identifiers or content encodings are rejected. SQLite uses bound values and a unique primary key on `(run, seq)`. Retries with identical decoded content get `200 OK`, conflicting content gets `409`, and batches may arrive out of order. An error in this service leaves the other application routes running independently.

A 65,536-page ceiling limits the database to 256 MiB at the default page size. Reserve additional space for SQLite journals. A full store returns 503. On startup and hourly, the collector deletes data older than 30 days by server receipt time and reuses freed pages. `--prune` performs the same cleanup once. Schedule that command independently if the service will sit stopped with its database in place. Apply the same retention to backups, exports and proxy logs or exclude this database from persistent backups. The service has no lookup endpoint or account mapping for individual players.

### Apache shared hosting with PHP

When the hosting account cannot run a loopback service, deploy
`ports/rooms/apache-service.php` alongside `ports/telemetry/apache-collector.php`
and route the exact `telemetry-v1` path to `apache-service.php`. Keep that
rewrite above the online services block so a game release preserves it.

Set `ROOKFALL_TELEMETRY_DIR` to a private, PHP-writable directory outside the
document root. The adapter defaults to `.rookfall-telemetry` alongside the
deployment’s private service data. Deny HTTP access to that directory where
the hosting account has an alias into it. Only the ingestion endpoint needs
to be public.

The PHP adapter enforces the same schema and deduplication contract. It keeps
bounded JSON shards and checks 30-day expiry on the first request of each
active hour. On an idle site, run retention separately if the hosting account
supports scheduled maintenance. Its per-minute rate file holds keyed address
digests and rotates them on the next active minute. The collector stores no
raw addresses in its batches. Pass the private directory to
`report.py` instead of a SQLite file. The reserved `telemetry-smoke` cohort
is always synthetic and excluded from normal reports.

### Production collector

The production game posts to `https://aridlin.pl/rookfall/telemetry-v1`. The
PHP adapter writes directly to the shared host’s private telemetry directory.
Use the private shards as input to `report.py`. After each release, verify a
marked browser gameplay upload and read the matching batch back from private storage.

## Batch contract

Send one JSON object with `POST /telemetry-v1`, content type `application/json` or `text/plain`. The initial schema-1 defaults for `scope` and draft seat are described below. The player identifier and enemy variant table are optional. All remaining fields are required. Durations use integer milliseconds. Counts and numeric flags use JSON integers. A batch closes on floor transition, session end or reaching a buffer limit. Its counters cover only that segment. All array indices use the serialized game identifiers.

| Fields | Meaning |
| --- | --- |
| `schema, rules, game` | Wire version 1, balance ruleset and ASCII game version or development label. Rules 6, 7 and 8 identify Classic, Hard and Brutal respectively. Rule 5 predates preset selection. |
| `run, seq, resumed, synthetic` | Per-run 32-digit lowercase hex ID, zero-based sequence, checkpoint-resume flag, fixture flag. HTTP ingestion accepts only `synthetic=0`. |
| `enemy_combat` | Optional party-only table of 16 rows. Each row gives enemy HP lost, party HP lost to that enemy, and defeats. The first 13 rows are Pawn, Bishop, Sentry, Hopper, Pin Bishop, Elite Bishop, Elite Sentry, Iron King, Glass Regent, Arbiter, Gatekeeper, Hollow Knight and Kwietek. Rows 13–15 are Sweeper, Mortar and Bellman. The legacy vectors group these by existing attack archetype. |
| `player` | Optional per-player 32-digit lowercase hex ID. Generated independently of account credentials and the run ID. |
| `scope` | `party` (default for earlier schema-1 batches) or `guest_choices`. Only the latter carries an independent guest's level events and hands. All shared counters, durations, damage arrays and HP summary must be zero in a guest-choice batch. Draft times still measure the local guest's decision and active time since start. |
| `platform, mode, players, difficulty` | Linux/Windows/Android/web as lowercase strings, campaign/Endless/Sandbox as lowercase strings, 1 or 2 players, Ascension tier 0–20. |
| `starter, stock, kit` | Initial weapon slot (−1 if unknown on resume), Workshop purchases enabled by the preset, equipped kit ID (0 for none). Hard masks the seven passive bonuses. Brutal retains only the starter unlock and draft ratings and reports no kit. |
| `floor, level, build, relics, outcome` | One-based floor, level at end, equipped weapon mask, active relic-effect mask (Workshop vitality can supply the Heartwood effect), and `floor`, `partial`, `suspend`, `leave`, `victory` or `defeat`. Suspending a checkpoint is distinct from observed abandonment. |
| `active_ms, paused_ms, menu_ms, boss_ms` | Active play, other foreground waiting, exclusive draft-menu time, time engaged with a boss. Co-op decisions can overlap simulation and their decision times remain available on the draft. |
| `xp, castles, checks, healed, health` | XP earned, Castle uses, interrupted enemies, effective healing, primary rook [minimum HP, ending HP, maximum HP]. |
| `damage, boss_damage, kills` | Eight entries each, in Hammer, Chair, Cards, Yo-Yo, Rivet, Arc, Bomb, other order. Damage is effective HP removed. Boss damage is a subset. |
| `enemies, received, pressure` | Defeats by base enemy kind (pawn, bishop, sentry, hopper, boss), incoming damage by the same five kinds followed by environment and other, and [sum of living enemies in samples, sample count]. |
| `levels` | Up to 64 rows [achieved level, interval in active ms, automatic upgrade ID]. −1 interval marks an unknown first interval on resume. ID −1 records a draft, −2 the saturated-build reward. |
| `drafts` | Up to 64 rows [target level, run-active ms at offer, then-equipped weapon mask, held relic mask, decision ms, action, selected ID, offers, held upgrade mask, eligible mask, seat]. Seat 0 is primary and seat 1 is the partner. Earlier ten-field rows imply seat 0. Guest-choice streams require seat 1. For stackable upgrades a prior rank of 255 means 255 or higher. Each offer is [ID, prior rank, rarity (standard 0, rare 1, Royal 2)]. Action values are pick 0, redraw 1, banish 2, unfinished 3. Unfinished/redraw has selected ID −1. Banish identifies the removed card. A successful banish or redraw records another hand when replacements are offered. Royal Relic IDs start at 128; eligible mask bits then refer to relic IDs before adding 128. |

Changing meanings requires a new schema or balance ruleset. Upgrade titles can change while serialized IDs stay stable. Decode ID tables against the reported game's `src/upgrades.hpp` and `src/relics.hpp`.

## Analysis and reproducible checks

```sh
c++ -std=c++17 -O2 -Iinclude ports/telemetry/client_test.cpp -lGLESv2 -o /tmp/rookfall-balance-test
/tmp/rookfall-balance-test
c++ -std=c++17 -O2 -pthread ports/telemetry/native_preferences_test.cpp -o /tmp/rookfall-balance-prefs
/tmp/rookfall-balance-prefs
# After a web build and npm ci. CHROMIUM can point to an installed Chromium.
node tools/verify-balance-browser.cjs
python3 -m unittest discover -s ports/telemetry -v
python3 ports/telemetry/fixtures.py /tmp/rookfall-fixture.sqlite --runs 24
python3 ports/telemetry/report.py /tmp/rookfall-fixture.sqlite --synthetic --game fixture-v1 --rules 2
# Hard, Ascension 0, solo campaign
python3 ports/telemetry/report.py /var/lib/rookfall-telemetry/balance.sqlite --mode campaign --players 1 --difficulty 0 --rules 7
```

Output is JSON. The fixture generator creates a new file, labels every payload synthetic, and uses a fixed random seed. It generates party sessions as well as independent guest-choice observations to exercise co-op reporting. The report excludes synthetic rows by default. `--synthetic` displays only fixtures. Each output cohort has one game version, ruleset, mode, party size and difficulty.

- Inspect `floors` for XP per active minute, per-clear XP/exit-level distributions, damage received, pressure, observed defeat frequency and boss engagement time. Floor-clear distributions combine partial batches from the same floor. Boss durations cover cleared, fully observed fresh floors and omit zero-engagement observations. Use observed defeats, the explicit per-floor outcome counts and health distributions alongside them. The defeat fraction among clears and defeats excludes voluntary departures and censored attempts.
- Use `interval_seconds` for the median, 10th and 90th percentiles and sample counts. Major intervals deduplicate repeated views at a single milestone and exclude Royal Relic menus. Foreground fractions exclude background time. Pauses and selection have separate counters. The primary rook's level intervals and automatic grants and the online guest's equivalents are reported separately. Milestone intervals follow the same seat across offers.
- Compare `offers`, `offers_by_equipped_build` and `offers_by_held_upgrade` using pre-choice equipment. Use `offers_by_seat_source` to distinguish primary, couch-partner and independently shared room-guest choices. Guest-only streams never enter the run, floor, duration, combat or completion denominators. Every view is an exposure, including redraw, banish and unfinished views. `pick_per_offer` includes those views in its denominator. `pick_per_offer_on_pick_views` restricts the denominator to views where someone chose a card. Multiple views from the same run are correlated. `eligible_views_by_id` shows how often an upgrade was available for consideration.
- `weapons` reports effective damage, boss damage, other damage, kills and their shares. `last_observed_build_frequency` lists common and rare equipment combinations with counts. Eligibility, pre-existing synergies, floor reached, Workshop equipment and player strategy can all change these distributions.
- `completion_by_starter` and `completion_by_final_build` report victories divided by observed fresh terminal sessions, including departures in the denominator, with sample counts and 95% Wilson intervals. Suspensions, resumed sessions, missing sequences and sessions without terminal batches are censored. The report prints the count excluded from completion. Confidence intervals are descriptive and assume independent sessions. The report counts distinct observed IDs and how many runs include an ID. Older runs without an ID cannot be assigned to distinct players. Final builds are survivor-selected. Selection and completion associations cannot establish upgrade power or causality. Device sharing preferences, installation defaults, offline loss, client restarts and fabricated submissions affect every cohort. A shift in the mix of new and upgraded installations can change the sample across releases.

## Client CPU probe

From the repository root on Linux, select an available CPU for both measurements. The recorded run used CPU 4 and GCC 14.2 with `-O2`.

```sh
c++ -std=c++17 -O2 -Iinclude tools/bench_telemetry.cpp -lGLESv2 -o /tmp/rookfall-bench-telemetry
taskset -c 4 /tmp/rookfall-bench-telemetry
```

The probe compares sharing enabled and disabled across 24 matched pairs in three seeded floor-four fights. After two warm-ups, each setting runs 18,000 fixed steps per pair, or 432,000 measured steps per setting. The first setting alternates within each seed. The fight includes enemies, XP pickups, levels and draft choices. Every pair finished with byte-identical run checkpoints. The median paired increase was **0.036 µs per step (1.54%)**. A descriptive 95% paired bootstrap interval spans −0.004 to +0.083 µs. This single-thread process CPU measurement excludes rendering, audio, disk I/O, network I/O and worker scheduling. [Raw paired measurements](../../tools/fixtures/telemetry-cpu.csv)

Batch measurements time the client's context capture, JSON encoding and enqueue operation across seven blocks of 256 submits each. A sampled floor with six level events and two hands produced 829–830 bytes and took a median **2.20 µs per batch** across blocks. A synthetic batch filled with 64 level events and 64 hands produced 6,114 bytes and took **22.89 µs per batch**. The probe checks that the transport received zero posts. [Raw batch measurements](../../tools/fixtures/telemetry-batch-cpu.csv)
