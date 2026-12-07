# Movement and combat presentation

The rook reaches its original walking speed of 3.1 board units per second in 62.5 ms. Releasing a full-speed input takes 32 ms and carries the rook 0.05 units. A reversal brakes the old direction in 26 ms before accelerating into the turn. Boots scale speed and acceleration together. The original solo path normalized every nonzero touch input to full speed. Short drags can now creep, and a radial dead zone of 18% gives controller sticks a quiet center. Keyboard and D-pad retain full travel.

The simulation integrates distance during each acceleration or braking interval, including a change partway through a tick. A blocked axis sheds its velocity so the rook can slide along the remaining axis. Castle applies its impulse immediately. Local partners exchange their own walking velocity with the rest of their fighter state. Online prediction replays the same collision and acceleration routine. Checkpoint resume starts grounded travel at rest. The camera looks up to 0.24 units ahead in open space. Steady camera disables this offset.

## Menus and drafts

The pause key holds the current camera view. Registration corners close around the plate in 150 ms while the pause bars come into alignment. Menu buttons keep their touch targets fixed as their printed faces compress on press and settle on release. A short latch click follows focus changes. Once a menu has settled the desktop event loop can sleep.

Minor levels print the granted item beside the HUD and play a quiet latch and tine. The XP strip shows the next draft level. All three major cards are readable and selectable on their first frame. Their dies seat in order at 45 ms intervals. A Royal card has an inverse face, registration marks and an accent pressure line that runs out from the die on impact. The first Royal in a hand gets the higher stinger so a three-relic hand can still be heard clearly. Crown relics each have a separate cut silhouette. In reduced effects mode the lettering, rank stamps, icons and focus indicators remain in their final positions.

To compare, open Pause while walking, immediately navigate two rows and resume. Select a major with the number keys before its motion settles. In dark mode with reduced effects enabled, compare selected and unselected Royal cards, then open a four-weapon Loadout in portrait. The same builds should be identifiable in the Field Index.

The two-browser room smoke starts a Python relay on loopback and uses separate Chromium storage for each rook. Run `node tools/verify-room.cjs` after a web build and `npm ci`. Set `CHROMIUM` to an installed executable to use a system browser. It exercises keyboard movement, Castle, a guest touch drag, local settings during a running room and a milestone selection arriving on both peers.

## Reading an attack

| Action | Visible and audible timing |
| --- | --- |
| Hammer | A short air release leads into the piston strike. A surviving target gets an 82 ms outlined hit-stop in standard effects. A capture gets angular contact marks on the live board. Two rails follow a piece carrying a Pile Driver hit until collision. |
| Chair | A horizontal wind-up exposes the chair's silhouette. Two seat rails trace the actual sweep through the contact tick. Converging impact marks show a Counterweight fold. |
| Cards | A short blade-shaped trail indicates direction between spins. A banked card has a longer accent trail. A fork leaves a branching mark and a clipped double click. |
| Yo-yo | The cord tightens at full reach and the returning section changes ink. The catch begins with a mechanical snap. Inward brackets identify a snare. |
| Rivet | The piston winds up, recoils at release and ejects a collar. A staple-shaped mark identifies a wall pin. |
| Arc Lance | The two-tone contact travels along the beam at its damage cadence. A short electrical chatter sounds on the first pulse and every fourth pulse thereafter. A broken bolt marks an interrupted attack. |
| Bomb | Four marks contract inside the fixed danger radius during the fuse. Bellows draws brackets inward before detonation. The Overclock repeat sends a second pressure ring with its own impact sound. |

Seals, healing, Guard and a broken crown have distinct contact marks. Opening shutters cast two arrows across their arrival lane. The effects share the existing twenty-slot burst ring. Per frame, up to 72 generic rays may draw. Illustrated marks remain legible when the spark budget is exhausted. Additional combat sounds use short layers cut from the recorded sound bank at audio initialization. A 140 ms gate limits simultaneous specialization accents.

Reduced effects suppress animated trails, camera anticipation, moving beam jitter, bomb smoke, recoil lean and the full-screen hammer effect. They preserve the beam, fuse radius, replayed blast radius and attack signatures. Boss strike squares retain a hatched fill and bars. The reduced-effects spark budget is 18 rays.

## Captures and crowns

On a lethal hit, an ordinary chess piece splits along its own artwork into two broken bases and a cap. The gaps open immediately and the pieces clear in 0.32 seconds. Live pieces retain their outlines and attack warnings. Reduced effects holds the pieces apart without spin. A Pile Driver capture still strikes the second target, and its moving metal slug stays visible until that flight ends. Several pieces captured on the same tick share a single three-part clatter. On a lethal Hammer swing, two stepped ink marks line up with the striking face and frame the nearest piece captured by that swing. They hold for 115 ms and leave the fragments, surviving pieces and their wind-ups visible. Reduced effects uses a smaller, stationary pair on every direct Hammer hit. Each rook tracks its own contact. A projectile that captures a different piece on the same tick leaves the Hammer cue intact. If several simulation ticks pass between displayed frames, the next gameplay image still shows the contact pose.

A defeated monarch’s own model breaks into four plates. Its marked squares clear, the crown lifts out of the center, and a second sound marks the 0.65-second point when it can be collected. The floor objective names the defeated monarch before directing the player to the crown. With reduced effects the plates stay flat and the crown stays still. The Arbiter’s puzzle victory keeps its reward at the player. [Before-and-after combat footage, including reduced effects](../media/defeat-comparison.mp4)

## Verification and playtest

`tools/verify-motion.cpp` exercises raw inputs, diagonal travel, reversal and stopping at several integration rates. It compares authoritative travel with predicted travel through a wall slide and a Castle, then checks that the guest's velocity stays independent. See its header for the native build command.

The [Hammer presentation test](../tools/verify-hammer.cpp) renders direct hits, misses, Pile Driver, unrelated captures and both co-op seats. It checks presentation at 10, 20, 30, 60 and 120 Hz, including a room replay that advances eight ticks before its next draw.

For a feel comparison, reverse direction at a winding bishop, then release the stick just inside a doorway. Try the same movement with a half drag on a touchscreen. In Sandbox, fold a group with Counterweight, fire a rivet down the file and watch where it stops. Repeat the encounter in reduced effects and confirm the difference between a fork, a pin, an interrupted charge and a miss without reading the HUD. Listen once on speakers and once on headphones for the separation between Arc chatter, Castle checks and damage to the rook.

The earlier isolated chair pose reused the overhead hammer movement. In the scripted comparison the horizontal pose exposed the chair before contact and showed the redirected file of pieces. Frame inspection also showed overlapping ground dust obscuring the follow-through. The revised dust leaves six chips around an open center and skips airborne pieces. The capture demonstrates timing and visibility in staged fights. Comfort over a full run, physical controller response and the balance of sound on mobile speakers still need human assessment.
