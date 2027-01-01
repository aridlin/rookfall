# Rookfall

After a solo win, walk forward through the dark tunnel to find Aurelia, or turn right for the ordinary ending. You can turn back before reaching her. The desktop game keeps the same window and display mode as the camera pulls back to Sova’s desk. Finishing the run unlocks **Slipstream** on the title screen. Select it to open the Slipstream menu, where you can start a new run, continue a saved flight, or choose **Rookfall** to return. All Rookfall release packages include both campaigns. [Slipstream](https://github.com/aridlin/Slipstream) is also available on its own with a separate save.

For a preview, use `--preview-ending` on desktop, or enter `aurelia` in the console at the title or in a solo dungeon. Use WASD, arrows, a stick or a drag to walk. Enter, Space or a tap completes the current line, then advances the conversation on the next press. Press Escape to return without recording a victory.

[![Rookfall. Your move. Bring a hammer.](public/rookfall-share.jpg)](https://aridlin.pl/rookfall/)

The king locked the service gate. You brought a pneumatic hammer.

Pick a chess piece and fight your way down a dungeon watched by a ceiling camera. Castle straight through a formation, chain jumps as a knight or turn a pawn into a queen with one well-timed parry. Your weapons fire automatically. You decide where to stand, when to strike and how to get the crown out of the room.

**[Play in your browser](https://aridlin.pl/rookfall/)** · **[Linux executable](https://github.com/aridlin/rookfall/releases/latest/download/Rookfall-Linux-x64)** · **[Windows EXE](https://github.com/aridlin/rookfall/releases/latest/download/Rookfall-Windows-x64.exe)** · **[Android APK](https://github.com/aridlin/rookfall/releases/latest/download/Rookfall-Android.apk)** · **[Watch the gameplay demo with sound](media/demo.mp4)** · **[Watch multiplayer gameplay](https://github.com/aridlin/rookfall/releases/download/v0.10.0/rookfall-multiplayer-preview.mp4)**

[![Gameplay from the current demo showing the Iron King encounter](media/iron-king.png)](media/demo.mp4)

<p>
  <img src="media/selfie.png" alt="The ceiling-mounted CCTV spider and the rook posing for a selfie" width="49%">
  <img src="media/draft.png" alt="Illustrated upgrade choices showing their rarity" width="49%">
</p>

[![Original and milestone draft on the same seeded board](media/milestone-draft.png)](media/milestone-comparison.mp4)

[Watch the 23-second progression and combat comparison](media/milestone-comparison.mp4) · [Watch a crowd capture and the Iron King’s defeat](media/defeat-comparison.mp4) · [Motion, sound and reduced-effects controls](docs/motion-and-feedback.md)

[Four side-room discoveries](media/exploration.png)

[![The Arbiter's chess board, shown in a recorded match](media/arbiter.png)](media/arbiter.mp4)

[![The soundtrack dropdown in the game's Settings](media/soundtrack.png)](media/demo.mp4)

[![The expanded workshop](media/workshop-gear.png)](media/demo.mp4) · [Achievement log](media/achievements.png) · [Adventure Line](media/adventure-line.png) · [Pomeranian fetching a seal](media/pomeranian.png) · [KuKirin](media/kukirin.png)

[Weapon model gallery](https://github.com/aridlin/rookfall/releases/download/v0.10.0/rookfall-weapon-skins.png) · [Unlockable skins](media/skins.png) · [Dark Mode](media/dark-mode.png) · [Sandbox mod menu](media/sandbox.png)

[Relic Counter](media/relic-counter.png) · [Shop relics](media/shop-relics.png) · [Weapon skins](media/weapon-skins.png) · [Accessibility mode](media/accessibility.png) · [Hallway camera](media/hallway-camera.png) · [Spider leg in frame](media/spider-feed.png) · [Workshop in portrait](media/workshop-portrait.png)

[Archives](media/archives.png) · [Foundry](media/foundry.png) · [Garrison](media/garrison.png) · [Second relic shelf](media/relic-stock.png) · [Gear loadout](media/loadout.png)

The Git hook records the staged game when its source, assets, or capture tools change and commits the new media alongside the update. Each revision of this README shows its own screenshots.

## Starting a run

Choose a difficulty after selecting a piece and weapon. All three are available from the first solo or local co-op game. Continuing a checkpoint or retrying keeps the choice. Online rooms, practice and daily incidents use Classic rules.

| Difficulty | Starting equipment and pressure | Solo Brass |
| --- | --- | --- |
| Classic | All equipped Workshop bonuses. Standard waves and repairs. | Base rate |
| Hard | Leave passive bonuses behind. Keep your kit, Kiko and equipped solo heirloom. Enemies flank from floor one, waves arrive 25% more often and elites appear from floor two. | +25% |
| Brutal | Start without free equipment or automatic healing between floors. Waves arrive 50% more often. Elites can join the first floor. | +50% |

Your purchases, choice of starting weapon and Brass Rating stay available. Ascension adds its usual reward on top. Repairs drop every 10, 12 or 15 captures, respectively. An earned Amber Vial restores three HP between floors on every difficulty.

## Weapon combinations

A draft card marks combinations that the pick will activate. Open **Pause → Loadout** to check your active pairs. Each player needs both ingredients in their own build.

- **Hammer + Yo-Yo** readies the hammer on the first hit of the return trip.
- **Chair + Rivet Gun** pins enemies briefly when a sweep shoves them against a wall.
- **Throwing Cards + Arc Lance** guides an outer card toward the beam target after its first bounce, when there is a clear path.
- **Bomb + Castling Guard** cuts the guard cooldown by two seconds when the initial blast interrupts an attack.

## The roster

Start a solo campaign as the Rook. Open **Roster** to inspect each piece, see how close you are and choose a piece for your next run. Each row gives you two ways to unlock a piece. Captures add up across runs, including defeats.

| Piece | Challenge | Lifetime captures |
| --- | --- | --- |
| Knight | Defeat a dungeon boss | 20 |
| Bishop | Solve the Arbiter's trial | 100 |
| Pawn | Win a side chamber trial | 250 |
| Queen | Win a campaign | 600 |

Win a solo campaign with a piece to earn its crown and heirloom. Equip one heirloom in **Roster** to start future solo campaigns with it, even when playing a different piece. Your active run keeps its original loadout. Multiplayer keeps the full roster available and uses its own starting rules.

## Play

Move with WASD, the arrow keys, or a touch drag. The spider feed stays north-up. The camera spider crawls across the ceiling at a limited speed and uses open doorways to get around walls. You can sometimes see a leg at the edge of the feed and hear a quiet metallic tick as it plants. Attacks fire automatically. Pick up shards to level up. The first draft opens at level 2. At levels 5, 10, 15 and every fifth level after that, choose a new weapon or a specialization. Between drafts, a short receipt shows which part of your current build improved while you kept moving. Every ten captures can leave a repair cross if none is already waiting. Walk over a cross to recover one health, or build up Patch Kit to make each cross restore more. Press Escape or tap the pause icon to pause or save and quit. Continue resumes a run on the same device and browser or app installation.

On desktop and Android, **Quit** on the main menu closes the game.

Adjust the camera under **Settings → Video → Field of View**. Drag the slider or use Left and Right for one-degree steps. Press Enter on the slider to reset it to 65° in landscape or 79° in portrait. Each device remembers its own adjustment.

Enable **Accessibility** in Settings for a softer gray dither on the dungeon floor and walls. The mode still uses your chosen dither size, removes the full-screen hammer flash, and steadies the camera. Draft cards appear in place, the targeting marks remain visible, and combat uses fewer particles.

Use **Left Shift**, **Space** or the on-screen ability button for your piece. The **Rook** castles immediately in your movement direction. On touch, tap Castle to use your last movement direction or drag from it to aim. The meter refills in 3.4 seconds. Tower sentries lock onto a straight lane one floor down. Move aside during the wind-up, then attack while they recover. Cracks deepen as a piece loses health. Elite pieces have accent diamonds at their feet. Elite towers hold their line through ordinary hits. Castle into their wind-up to break their stance.

A seal or crown that has been on the floor for 30 seconds gains a direction arrow. After 60 seconds the Adventure Line paints the route across floors and walls. In incidents those delays are 6 and 12 seconds. To start a route immediately, press **M**, select a reachable tile with the arrow keys, press **Enter**, then close the map with **M**. Press **E** on the map to clear the pin. The paint stays put as you walk or double back. It redraws if you stray about a tile and a half away or lose a clear path back to the stripe. Taking a crown offers three rotating **Royal Relics**. Choose one to carry through the rest of the run.

As the **Knight**, press **Space**, **Left Shift** or **Jump** to hop. Tap again just before landing or shortly afterwards to carry speed into the next jump. Three moving landings start a flourish. Each spin deals 1 base damage to nearby enemies. The poke strikes the nearest visible enemy for 8. When a draft opens, wait 0.4 seconds and press again to confirm your choice. The jump is always available, but only a charged jump checks enemies and stuns them on landing. A midair Hammer hit sends a shockwave across the floor. In solo play, approach the miniature at the Relic Counter to ride the **Spillway**. Your first clear at each shop pays 50 zł.

- **Bishop — Blink.** Jump through a line of enemies. Diagonals take you farther. Move to line up a second cut and press again within 2.6 seconds to rewind to the floor mark. The return cut deals 4 base damage. Walls shorten the line.
- **Pawn — Parry.** Brace just before a hit. A miss still shoves nearby enemies. A block unleashes a larger counterattack and promotes you to a faster queen with double weapon damage for five seconds. The parry leaves automatic Guard ready.
- **Queen — Orbit.** A rook, knight and bishop circle you for 2.65 seconds. Move to swing them out wide, stop to protect your flanks or press again to recall them early. Their inward spiral hits harder.

**Crown Rush** charges after three captures with up to 3.25 seconds between each one. The three bars below your ability fill as you go. Once charged, your next ability spends it. A rook cuts straight lanes, a bishop cuts diagonals, and a queen strikes in eight directions. A pawn cuts two forward diagonals when its parry ends. A knight lands with four branching L-shaped strikes. Walls stop the cuts. After a strike, captures start counting again in three seconds.

Your first draft favors a specialization for your starting weapon, a second weapon and either a guard or a critical-hit upgrade. If you have three health or less, you get the guard whenever it is available. Redraws and banishes use the full legal pool. After a solo defeat, the bottom card starts the next run as a different piece.

In a solo campaign, look for **Bunt Black** on one of floors 4–6. On your first visit, defeat the floor boss to earn his trust. Time stops while you choose between two random deals. **Borrowed Time** rewinds up to five seconds on a lethal hit once per floor. Each rescue costs one maximum HP for the rest of the run and stops working at one maximum HP. Leaving and coming back keeps the same offers. Press **E** or tap the speech bubble to advance the conversation.

After a defeat, look for a CCTV monitor on the next run. Interact with it to fight a copy of your last build and reclaim an upgrade. Each save profile keeps its own history.

From floor two onward, solo runs can experience a blackout, a lockdown, a civil war, a flood or a camera failure. Watch the countdown and the cue below it when the event starts.

Buy **KuKirin** or **Kiko™** at the Relic Counter. KuKirin replaces Castle with a fast ride. Hold a direction to turn the scooter, and let go to keep the current heading. If a wall stops it, steer away to get moving again. Kiko™ fetches nearby XP shards, dropped seals, and repair packs when the rook is hurt. Buy Kiko™ in the Workshop for 70 Brass to start future runs with him. Toggle either owned item from **Pause → Loadout**. Switching off KuKirin returns you to walking and recharges Castle.

Captures, collected seals, and crowns earn **złoty** during the run. The **Relic Counter** opens after every fourth floor if you continue. Each visit rolls ten different items, five per shelf. The roll stays fixed when you save and resume that visit. Look for combinations. Ivory Knuckle launches close targets for Punch Die to slam. Exit Stamp sprays cards when you collect a seal or detonate a bomb. Pocket Mortar launches a shell on seal pickup if you haven't equipped Bomb. These relics don't take up weapon slots. In co-op the player who collects a seal triggers their own relics. Approach corner items from the aisle and step onto the outer part of a striped landing to choose a route. Złoty stays with the run and Brass stays with the Workshop.

Open **Index** from the main menu or pause menu to look up upgrade effects, relics, and dungeon rules. The first seal, boss dodge, and nearby discovery get in-world hints that disappear once you complete the action.

Dash into a non-boss piece to **check** it. The piece takes damage, gets stunned and slides back. As the rook, hold a direction to bounce through up to three pieces. Catch it during its attack to interrupt it. Listen for the double clack and look for **CHECK** beside the impact. A successful check halves the recharge.

Each weapon earns its own kills. **Pause → Loadout** tracks progress, and **Index → Evolutions** compares the two forms. Reaching the quota pauses combat for a choice that lasts for the run. Use the arrows and Enter, press 1 or 2, or tap a model. Each form changes the weapon’s appearance and attacks.

In the Foundry, cut the power for a safer floor and a blackout on the next one, or speed up the presses for extra XP. At a Last Recording, recruit your previous build for the floor or fight it to reclaim an upgrade.

The Bestiary shows enemy tells and combat totals for the run and profile. From the title screen, open **Index → Enemies**, choose one of the 16 entries and select **Practice** to face it alone without risking your save. After defeat, **Replay** shows up to the last 12 seconds on the current solo floor. Pause, step through a warning or jump to the last hit and open the attacker’s entry.

**Incidents** opens seven standalone sealed floors, one per evolved weapon. The daily challenge rotates at midnight UTC and adds a bonus to its loadout. Attempts, clears and best clear times belong to the current profile. Retrying preserves the seed and leaves your campaign save untouched.

New floors are built from hand-shaped chambers laid out by three route blueprints. The Archives favor split sightlines, the Foundry mixes tight approaches with broad rooms, and the Garrison opens up firing lanes. Vaults sit at the ends of side branches, and each district has a shortcut and dedicated spaces for the Mint, trial, and boss fights. The room-first approach draws on Sébastien Bénard’s account of building Dead Cells. [The Level Design of Dead Cells](https://deepnight.net/tutorial/the-level-design-of-dead-cells-a-hybrid-approach/)

A standard run has eight floors through difficulty +3, nine at +4 through +7, and ten at +8 and above. Seals drop every five captures on the first floor and take up to eight captures apiece deeper down. Claim the Hollow Knight's crown to win, earn 40 base Brass, and choose whether to finish or enter endless mode. Each ascension tier adds 10% to Brass from mints, stashes and the final crown, up to 3× at +20. The bonus is calculated on the cumulative run total and rounded to the nearest whole Brass. Winning at your highest unlocked difficulty opens the next + tier. Open the tier button beside the starting weapon to see floor count, enemy health, arrival rate, and the next unlock before choosing a difficulty.

A rook normally carries three weapons. **Grand Arsenal** opens a fourth slot and immediately equips the weapon shown on its card. Each weapon has a fork. A Hammer with Aftershock strikes the impact point again, while Pile Driver sends the first piece down the file into another piece or a wall. A Chair with Counterweight folds the crowd into a lane for a piercing Rivet Gun. See the equipped forks in **Pause → Loadout**. Three banishes per run let you replace an offer and remove it from later hands. [All seven weapon paths and Royal interactions](docs/combat-builds.md)

Counterplay rearms weapons, Bomb and Guard on a successful Castle check. Overclock repeats attacks and lengthens the Castle recharge. Crown Breaker interrupts the monarch at health thresholds. Boss crowns still offer Royal Relics from a separate pool. Quiet Bell adds a silence around the rook when its Guard blocks a hit. [Level timing, balance controls and checkpoint compatibility](docs/progression.md)

Listen for the **Mint Convoy** bell on floor four of the solo campaign. Follow the route on your map and take down both escort rooks to collect **48 zł**. For a shortcut, step on the brake lever before the cart reaches it. Take down either escort during the five-second stop. If the convoy gets through, the Gatekeeper arrives with breakable armour.

Each floor has a **Brass Mint**, marked on the minimap. Hold the pressure plate for five seconds to mint four base Brass. When one half is marked, move to the other before the die falls. Leaving the plate winds it back.

The first new run opens with a skippable CCTV tape. Explore the outer chambers to find a repair workshop, a dead letter office, and other oddities. Press E or tap the on-screen prompt to inspect or use a find.

Starting on floor two, look for a **Trial** plate in a side chamber. Press E or tap the prompt to stake one health. Capture 10 pieces in 14 seconds on early floors or 12 in 16 seconds from floor five. Higher difficulty tiers raise the target. Reinforcements arrive during the trial, and a win awards the XP cost of your current level. The next level follows the regular milestone rules.

Explore the corner rooms for a **Brass Stash** and a **Field Cache** on each floor. Press E or tap the nearby prompt. The stash holds two base Brass. The field cache restores one health or awards two XP if your health is full.

On floor three, **the Arbiter** challenges you to three chess positions drawn from 24 mate-in-one and 24 mate-in-two puzzles. Play White and find checkmate in one or two moves. Tap a piece and its destination or use the arrow keys and Enter. Press H or tap Hint for help. Completed rounds are saved.

The ceiling camera also carries a **selfie stick**. Press C during a run or choose Selfie Camera from Pause. Cycle the pose with Left/Right or tap its name, then press Enter on Snap or tap the shutter to save the picture. The dungeon waits while the spider gets the shot. Desktop saves PNGs in Pictures/Rookfall. The browser downloads the PNG, Android 10 and later adds it to the photo library, and Android 8–9 opens the system save dialog.

**Brass** carries across runs. Earn four per mint, two per brass stash, and 40 for clearing the final floor. Spend four to redraw a major hand, or save for permanent gear. The Workshop carries permanent gear and starter kits, including the Steel Yo-Yo, the Field Medkit, and the Crown Vise. Gear applies to new runs. The Workshop's Awards log keeps unlocked achievements across runs. Its Run Log keeps the most recent five victories, defeats, and finished Endless sessions.

Level 3 Throwing Cards and Marked Cards unlock **Bank Shot**. The first wall rebound marks a card with an accent corner. It hits harder and can hit a piece it already passed through.

Choose lo-fi, The Rush, breakcore, jazz, or Off under Music in Settings. Breakcore is the default. Selecting a track plays it immediately so you can audition it. The standalone downloads include the soundtrack, shop music, and Adventure Line cue for offline play. The Workshop and Relic Counter share a looping CC0 shop theme encoded at 12 kb/s Opus. The four soundtrack choices use 24 kb/s Ogg Opus. The browser loads just the selected track and uses MP3 on browsers without Ogg Opus support. To use a personal MP3 for the Adventure Line, open **Settings → Music → Import Line Music** on Windows, Android, or in the browser. On Linux choose **Open Line Music Folder** and put the file there as `adventurelinemusic.mp3`. Replacing an imported track on Linux or Android takes effect after a restart. The bundled Adventure Line track, **The Long Way Up – Ascent**, loops while the route is active, even with regular music set to Off. The regular soundtrack and Adventure Line cue resume from their own playback positions when the game switches between them. Master Audio still mutes the game. [Track credits and licenses](public/CREDITS.txt)

The browser checks for a new build while on the title screen. Standalone desktop builds check signed updates at launch using aridlin.pl and GitHub Releases. They select the newest valid version and can download it from either host. They stage files under the Rookfall app-data directory and replace the executable for the next launch when its folder is writable. On Windows the replacement waits for the game to close. Linux updates use system curl and OpenSSL. Set `ROOKFALL_DISABLE_UPDATES=1` to skip desktop update checks. Android checks both feeds at launch and offers the APK download for installation through Android.

Publish the signed `update-v1.bin` from `tools/update-manifest.py` alongside all three native binaries in the latest stable GitHub release. The tag must be `v<version>`. Serve the same manifest at `/rookfall/update-v1.bin` and retain the versioned download directory for clients released before 0.23.1.

Use arrows or WASD to move through menus, Tab or Shift+Tab to cycle through controls, and Enter or Space to activate the selected control. Select the starting weapon to cycle it. With the piece name focused, Left and Right cycle pieces. Press F3 for frame timings, or enable the graph under Settings. Open the **Accent** or **Dither** row to choose a value. Use Up/Down and Enter or tap an option, and use Escape or tap outside to close the list. On desktop, the **Display** dropdown and F11 switch between a resizable window and a borderless window inside the desktop work area. On Wayland, the compositor maximizes the borderless window. **Frame Rate / Uncapped** requests presentation without sync.

## Appearance and Sandbox

Open **Workshop → Skins** to preview the standard rook and factory weapons, plus achievement-locked rook styles and six or seven alternate models per weapon. Each weapon has three combat achievements that unlock a matching set of three new models. Kiko™ has three unlockable coats. Each unlock shows the achievement it requires. Settings include **Dark Mode** and **Mouse Look**. Mouse Look pulls the aim toward the cursor while the spider follows its normal ceiling path. It recenters if the rook is about to leave the frame. Pieces have a fifth, near-overhead view.

Beat the final difficulty (+20) to open **Sandbox** from the main menu. Open **Pause → Mod Menu** during a Sandbox run to grant upgrades or relics, add Marks, spawn pieces, skip floors, or toggle invulnerability. Sandbox runs have their own session and preserve your campaign save and progression.

Normal enemies file out through wall doors. Watch for the door to lift and its warning light to come on before the wave enters.

Castle and Guard show their recharge as bars and as separate rings around the rook. Guard appears when Castling Guard or Quiet Bell is equipped. Dark Mode uses a white Hammer impact frame.

The **Arc Lance** runs alongside your other weapons. Its beam prioritizes bosses, elite bishops, and other threats in sight. Moving behind a wall, leaving its range, or castling breaks the current lock. Bridge Coil jumps to a second nearby piece. Hot Focus boosts later pulses.

The **Bomb** is a manual weapon with a wide blast and a nine-second base cooldown. It aims for the largest group the blast can reach. Double-tap Space or press Q on desktop, or double-tap the play area on touch. The first Space press castles right away. Press again within 300 ms to throw a ready Bomb. Use Q to throw without dashing. On touch, tap the Bomb HUD with a second finger to throw while holding your movement drag.

Piece Duel takes place in a perspective room with dungeon walls and doors.

Press **T**, use the Taunt button, or tap with three fingers to honk and bow during a run.

## Trailer capture

At the title, hold the backtick key and type `papaj`. Release it, then tap it to open the debug console. From the title, use `evolve 1` through `evolve 7` to try the weapon forms. Use `mains` or `recording` and press E to inspect a floor decision.

Start OBS, type `trailer`, and press Enter. The sequence stages all 12 gameplay shots from the trailer, with three eight-second takes of each. Each take resets the scene and begins after a 3–2–1 countdown, with a brief on-screen marker and a shutter sound if audio is on. Let OBS run continuously for about 6 minutes and 36 seconds. Play the shots yourself and press Escape to cancel. Capture takes use a temporary sandbox run.

To rerun one shot, enter `trailer <shot>`. The shot names in trailer order are `opener`, `selfie`, `hammer`, `capture`, `draft`, `corridor`, `arbiter`, `checker`, `standoff`, `impact`, `relics`, and `coop`. The two co-op shots stage a local second rook, controlled with the arrow keys and right Shift or a second controller. The static end card is added during editing.

Enter `help` for the console command list. `sandbox` starts a temporary run. Inside it, `heal` restores health, `god` toggles invulnerability, `marks` adds 100 marks, `boss` summons the floor boss, `next` advances a floor, and `give <weapon>` grants or ranks up a weapon. The weapon names are `hammer`, `chair`, `cards`, `spool`, `rivet`, `arc`, and `bomb`. `exit` returns to the title.

On mobile, tap the title-screen rook with four fingers. Swipe over the rook left, right, up, then down and tap it once more. After unlocking it, four fingers toggles the console. Use the on-screen keyboard or a connected keyboard.

Additional sandbox commands include `spawn` for a reinforcement wave, `clear` to remove ordinary pieces and queued reinforcements, `refill` to restore cooldowns, `draft` to open an upgrade draft, and `seals` to fill the floor quota.

## Build

The game uses C++17 and a three-tone GPU renderer. The dungeon, directional chess sprites, weapon geometry, and menus come from the same source on all four targets. The browser host supplies a canvas. SDL2 handles desktop platform services, and Android uses a native activity.

| Target | Build |
| --- | --- |
| Linux | Follow the [combined Linux build](https://github.com/aridlin/Slipstream/blob/c13176b2e9466d46a752cdada30d9c6a61662a12/tooling/rookfall-linux.md) with this checkout as ROOK_SITE. |
| Browser | Run `./build.sh web` in Emscripten 7.0.0. Build the [flight runtime](https://github.com/aridlin/Slipstream/blob/v0.4.7/tooling/web/README.md) and copy its dist contents to `public/slipstream/`. Serve `public/` over HTTP. |
| Windows x64 | In the pinned Slipstream tree, prepare its Windows SDK and run `bash tooling/rookfall-win-bundled.sh /path/to/rookfall-0.24.0 /path/to/this/repo /path/to/release /path/to/scratch`. |
| Android | Follow [Android instructions](ports/android/README.md) with ANDROID_OUT set to the destination for release artifacts. |
| iOS | After both browser builds, run `bash ports/ios/build.sh device` on macOS with Xcode. Sign the unsigned package before installation. |

The file `SLIPSTREAM_REVISION` pins the companion source revision. The desktop bundlers use an unmodified Rookfall v0.24.0 tree as input for the story generator and this checkout for release metadata. The older `./build.sh native` path builds only the dungeon development host.

Native builds fetch checksum-pinned Opus, opusfile and libogg source archives on first build. For an offline build, point `ROOK_AUDIO_ARCHIVES` to the absolute path of a directory containing `opus-1.5.2.tar.gz`, `opusfile-0.12.tar.gz` and `libogg-1.3.5.tar.gz`.

The Linux download embeds SDL and uses glibc 2.29 or newer and the system's OpenGL ES driver. Make it executable after downloading with `chmod +x Rookfall-Linux-x64`, then run `./Rookfall-Linux-x64`. Use `--version` to identify a desktop build and `--licenses` to read its bundled third-party notices.

Buy **Brass Rating** in the Workshop for 36 Brass to see contextual ratings in solo upgrade drafts. It weighs recent health loss, healing, crowd pressure, and build synergies separately from rarity.

## Multiplayer

In **Online Rooms**, choose a host mode for a random code, or open **Host Code / Random**, enter six digits, press **Set**, then choose the mode. Leading zeroes count. A code in use stays with its current host. To go back to random codes, open **Host Code** and press **Random** with the keypad empty.

Both devices retry brief interruptions automatically. Leave the game open while it reconnects. Leaving the room or closing the page ends the match.

- **Dungeon Co-op** gives each rook its own health, XP, upgrades, relics, and equipped rook skin. Online cameras follow their own players. Signed-in cloud usernames appear in rooms and matches. Own movement and Castle are predicted locally and reconciled with the host. An edge arrow points to a teammate outside the feed. Choose a starter in the lobby without changing the title screen selection. Each player keeps their Workshop gear and can choose XP upgrades while the other player keeps going. Escape opens local settings, with a separate Leave Room button. A downed rook rallies on the next floor if their partner makes it there. The dungeon, seals, and floor progression are shared. Co-op runs preserve your solo campaign.
- **Piece Duel** is first to three rounds. Choose Pawn, Bishop, Pin Bishop, Sentry, Hopper, or Iron King. Space triggers the dungeon enemy’s own attack. Watch the wind-up, marked path, and recovery.
- **Checker Siege** has two 3D boards. Build and improve six chess towers, then spend Marks to send Scout, Stack, or Crown checkers through the opposing defenses. Sends also raise recurring income. Choose **Split-screen Checker Siege** to play on one device.
- The **Enemies** section of the Index opens by default and animates enemy attacks. **Settings → Accessibility → Chess Dumbass Mode** starts the Arbiter encounter with a timed checker throw. Misses cost 1 HP. Online co-op uses the host’s setting.

Both online players must ready up before play starts. Use WASD and Space for P1. Use arrow keys and right Shift for P2 in local matches. In Piece Duel or Checker Siege, use Q/Enter for the secondary action, E/L to change piece or tower, and R/O to select checker type. On a standard controller, use the stick or D-pad to move, A for the primary action, B for the secondary action or Back, X to change piece or tower, Y to select checker type, and Start to pause or leave. In an online room, each player can use the P1 controls on their own device.

### Run rooms and cloud saves

Update the room and cloud services before distributing clients using room protocol 29 and the RFP9 profile with per-weapon kills, forms and floor decisions. Both players need the same room protocol. Protocol 28 rooms remain playable by matching clients. Once a slot has migrated, older clients cannot overwrite it.

Build the web runtime with `./build.sh web`, then run:

```sh
python3 ports/rooms/serve.py --cloud-dir /path/to/private/rookfall-saves
```

Open `http://127.0.0.1:8765/` in a browser. In **Multiplayer → Online Rooms**, select a mode to get a six-digit code. Enter it in **Join by Code** on the other client. Browser, Linux, Windows, and Android use the same room relay. The downloads use the public Rookfall service by default. Install the same release on both devices before joining a room.

Desktop builds use the `ROOKFALL_SERVER` environment variable to override the service address. Use `http://127.0.0.1:8765/` for a loopback test. Android uses the `rookfall_server` launch intent extra for alternate room and cloud-save services. Balance data goes to Rookfall’s own collector. Linux uses the system libcurl runtime for cloud features.

To self-host, use HTTPS and keep the cloud slot directory on persistent storage outside the web root. On Apache with PHP, route `room-relay`, `cloud-slot`, and `cloud-save` to `ports/rooms/apache-service.php`. Set `ROOKFALL_DATA_DIR` to a private, PHP-writable directory. The room relay and cloud saves use the same origin. The standalone Python server is intended for development and private testing.

In **Settings → Online → Cloud Save**, register a username (3–20 letters, digits, or underscores) and a 4–12 digit PIN. Sign in with the same details on another device. Saves upload automatically, and the game checks for newer cloud progress on the title screen. If local and cloud progress diverge, **Restore Cloud Save** applies the cloud version and keeps a local backup. If this device has a recovery-key slot linked, **Register & Import** copies that backup into the account. To erase your run and progression, use **Settings → Online → Reset Save** from the title screen. A signed-in reset syncs to your other devices.

## Optional balance data

Balance Data defaults to on when this device has no saved sharing setting. An existing on or off setting carries over. Use **Settings → Balance Data** to change the setting on this device. Turning it off immediately stops recording, clears queued observations and saves your choice. The game works offline. A random run ID links floor summaries, damage, XP and the cards you saw and chose. The collector keeps batches for 30 days. [Privacy, collector setup and balance reports](ports/telemetry/README.md)

## Benchmark on Linux

With EGL, GLES, SDL2 and the Opusfile development package, compile the benchmark with `c++ -O2 -std=c++17 -Iinclude $(pkg-config --cflags opusfile) bench.cpp -lEGL -lGLESv2 -lSDL2 -lopusfile -o bench`. Run `./bench /dev/dri/card0 baseline.csv` for the seeded 720p campaign, or `./bench /dev/dri/card0 crowded.csv graph stress` for the 1080p crowded-room benchmark with the in-game graph. Set the DRM path to the device under test. Mesa software rendering can be exercised with `LIBGL_ALWAYS_SOFTWARE=1 ./bench surfaceless crowded.csv stress`. On multi-vendor GLVND systems, select the Mesa vendor JSON with `__EGL_VENDOR_LIBRARY_FILENAMES` and confirm that the benchmark prints llvmpipe.

The benchmark reports CPU simulation and submission separately from elapsed time through GPU completion. It skips 120 warm-up frames and records per-frame timings and draw counts in the optional CSV. Use `graph arsenal` for the four-weapon stress case and `short` for 480 timed frames. [Paired profiling results](docs/frame-timings.md) · [Regression checks, fixtures and playtest scenarios](docs/milestone-verification.md)

On desktop, launch the executable with `--frame-log rookfall-frames.csv` to capture frame stalls. The local CSV records any gameplay frame gap or input, simulation, draw, presentation, or save operation that took at least 50 ms.

Use `--frame-trace rookfall-frames.csv` for sustained low FPS. It records every gameplay frame, including time spent waiting for display sync, and reports the active graphics renderer and window backend to stderr. Close the game normally to flush the trace.

## Update the preview

Install FFmpeg, activate Emscripten 7.0.0, and run `npm ci` and `npx playwright install chromium`. Enable automatic captures once per clone with `git config core.hooksPath .githooks`. Normal commits that change the game then record a seeded run through the first promotion, verify combat and audio, and stage the screenshots and video with the source. Documentation-only commits reuse the previous recording.

If Emscripten or Chromium lives outside your shell path, set `git config rookfall.emsdk /path/to/emsdk` or `git config rookfall.chrome /path/to/chrome`. To record manually, run `./build.sh web` and `npm run capture`.

On Apache, the versioned preview can use [the compression config](tools/apache-compression.conf) as its `.htaccess`. Provide `rook-runtime.js.gz` and `rook-runtime.wasm.gz` alongside the original files. The browser loads the ordinary runtime URLs with either encoding.

The sound effects use recorded CC0 samples embedded as 32 kHz mono IMA ADPCM. The four CC0 soundtrack choices use 24 kb/s Opus. [Recording credits](public/CREDITS.txt) · [Sample bank recipe](tools/bake-recordings.py) · [Roboto Condensed font license](FONT-LICENSE.txt) · [GLM license](include/glm/LICENSE)
