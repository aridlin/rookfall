# Building a weapon

A new weapon comes with its own attack. A specialization changes how to use it. Choosing either side of a fork closes the other for that fighter. Most equipped weapons share an attack cycle. The Arc Lance sustains its own lock, and the Bomb stays under manual control.

| Weapon | First path | Other path | Position to try |
| --- | --- | --- | --- |
| Pneumatic Hammer | Aftershock repeats at the original impact point after 0.38 seconds. | Pile Driver strikes one piece. The moving piece, including a freshly captured one, can hit one other piece or strike a wall. | Bring two files together in a doorway. Attack the near pawn with a heavier piece behind it. |
| Steel Chair | Wide Hinge protects the full circle. A second rank extends the edge. | Counterweight folds both wings toward the same point ahead of the rook. | Fold approaching pieces into the line of a Bored Barrel or Straight Flush. |
| Throwing Cards | Split Deck forks the centre card at its first surviving bank. Each rank adds two angled cards to that bank. | Straight Flush concentrates the volley and gives each card another pierce. | Use a side wall for Split Deck. Aim through a file in open rooms with Straight Flush. Marked Cards at Cards III still unlocks the stronger bank that can hit a piece again. |
| Steel Yo-Yo | Long String widens the return catch and hooks marginal contacts toward the tether, along a longer throw. | Short Reel traps pieces near the drum when it turns. | Step sideways before the return to cut a second lane. Ratchet Return strengthens the pull and works with either fork. |
| Rivet Gun | Bored Barrel punctures up to three pieces in order. | Pneumatic Bolt seats a surviving piece against a wall behind it, holding it for 1.45 seconds. | Drive a piece near a wall or fold several into an open file. Monarchs cannot be stapled. |
| Arc Lance | Bridge Coil hits a second nearby piece through a clear line. | Hot Focus breaks an ordinary piece's committed attack on each fifth uninterrupted pulse. That pulse also gains damage. | Crowd two pieces together for Bridge Coil. Keep a threatening piece in sight for a full second with Hot Focus. |
| Bomb | Bellows Bomb pulls nearby pieces toward the landing site 0.32 seconds before the blast, increasing exposure to its stronger centre. | Percussion Fuse senses a nearby visible enemy wind-up at 0.16 seconds, detonates immediately, checks braced pieces and returns over half the reload. | Throw into a pack slightly before it closes or wait for the bishop to sight its line. |

## Royal choices

* **Grand Arsenal** commissions the named fourth weapon the moment it is selected. Counterweight requests a Rivet Gun. Piercing and bridging specializations can request a Chair. A snare or bellows can request an Arc Lance. The armory skips locked, banished and already equipped weapons. The fourth slot and issued weapon belong to the selecting rook.
* **Crown Breaker** breaks the monarch's board attack and buys 1.65 seconds before its next telegraph timer can expire when damage crosses half health. Rank II breaks at two thirds and one third. This also applies if the boss was between attacks. The existing Workshop Crown Vise grants this ability on entry. The King's Brand relic still supplies direct boss damage.
* **Counterplay** rearms ordinary weapons, Bomb and an equipped Guard when a Castle checks a wind-up. **Overclock** trades 30 percent more Castle recovery time for paired attacks. While a target stays in reach, tools repeat after their impact, and the yo-yo finishes its return first. Alternate Arc pulses gain damage and Bombs produce a smaller second blast 0.42 seconds after detonation.
* **Quiet Bell**, a crown relic, retains its rechargeable Guard. When Guard actually blocks a hit, the bell silences nearby visible wind-ups and leaves the player room to move. Castling into a tell and timing a block remain different ways to disrupt a crowd.

## Bounds and tuning

Pile Driver tracks one moving body per fighter for at most 0.42 seconds. Only the original body can deliver a secondary hit. Its saved index and lifetime resume with the checkpoint. A Split Deck volley marks just its centre card at launch. Child cards inherit its remaining lifetime and contacts, and never fork. Each fighter has the existing 48-card pool. A full pool drops excess children. Forced movement, staples, hooks and extra hits use the same dungeon clearance and damage paths as ordinary attacks. Checkpoints retain existing upgrade IDs, current ranks, and in-flight Bank Shot state.

The shared simulation owns weapon timing, force and geometry in `src/simulation.hpp` and `src/arsenal.hpp`. The catalog owns ranks, dependencies, mutually exclusive choices and commission priority in `src/upgrades.hpp`. The tests use campaign attack routines against reproducible arrangements.

```sh
c++ -std=c++17 -O2 -Iinclude -Isrc tools/verify_combat.cpp -lGLESv2 -o /tmp/rookfall-combat-test
/tmp/rookfall-combat-test
```

A recursive domino hammer and an electrical conductor on every death would both have rewarded the same dense pack while multiplying damage events. The single driven body and sustained beam lock give the two weapons different targets and predictable upper bounds. Forking every card made open-room and banked shots look alike at the projectile cap. Forking only the centre visibly rewards the wall angle. A fourth slot alone would have consumed an entire milestone while doing nothing until a later draft. Issuing the displayed weapon makes its value immediate.
