#!/usr/bin/env python3
"""Generate deterministic, clearly labeled test runs in a NEW local database."""
import argparse
import os
from pathlib import Path
from random import Random

from collector import COUNT_FIELDS, VECTOR_LENGTHS, initialize, store, validate


def sample(run_number, floor_number=1):
    return {
        "schema": 1, "scope": "party", "rules": 2, "game": "fixture-v1", "run": f"{run_number:032x}",
        "seq": floor_number-1, "platform": "linux", "mode": "campaign", "players": 1,
        "difficulty": 0, "starter": 0, "stock": 0, "kit": 0, "floor": floor_number, "level": 1,
        "build": 1, "relics": 0, "outcome": "floor", "resumed": 0, "synthetic": 1,
        "health": [5, 6, 6], "active_ms": 60000, "paused_ms": 0, "menu_ms": 0, "boss_ms": 0, "xp": 0,
        "castles": 0, "checks": 0, "healed": 0, "pressure": [0, 0],
        "damage": [0] * 8, "boss_damage": [0] * 8, "kills": [0] * 8,
        "enemies": [0] * 5, "received": [0] * 7, "levels": [], "drafts": [],
    }


def guest_choices(world, run_id):
    """Independent synthetic guest stream for testing attribution and denominators."""
    guest = dict(world, scope="guest_choices", run=run_id, players=2, starter=1, build=2)
    guest.update(dict.fromkeys(COUNT_FIELDS, 0))
    guest.update({key: [0]*n for key, n in VECTOR_LENGTHS.items()})
    guest["drafts"] = [[level, at, 2, relics, elapsed, action, selected, offers, 2, eligible, 1]
                       for level, at, build, relics, elapsed, action, selected, offers, held, eligible, seat
                       in world["drafts"]]
    return guest


def generate(count):
    rng = Random(31337)
    for run in range(count):
        starter = rng.randrange(3)
        build = 1 << starter
        held = 1 << starter
        outcome = ("victory", "defeat", "leave", "suspend")[run % 4]
        floors = 8 if outcome == "victory" else rng.randint(1, 5)
        clock = 0
        level = 1
        for floor in range(1, floors + 1):
            batch = sample(run + 1, floor)
            batch.update(starter=starter, players=2 if run % 5 == 4 else 1, difficulty=run % 3, outcome=outcome if floor == floors else "floor",
                         active_ms=rng.randint(30, 95)*1000, xp=rng.randint(20, 70), healed=rng.randrange(3),
                         castles=rng.randint(4, 8), checks=rng.randint(1, 4), pressure=[rng.randrange(500), 50])
            batch["received"][0] = rng.randrange(10)
            batch["boss_ms"] = rng.randint(5000, 10000)
            batch["damage"][starter] = rng.randint(30, 90)
            batch["boss_damage"][starter] = rng.randint(5, 15)
            batch["kills"][starter] = batch["enemies"][0] = rng.randrange(15)
            for _ in range(3):
                level += 1
                major = level == 2 or level % 5 == 0
                batch["levels"].append([level, batch["active_ms"]//3, -1 if major else 3])
                clock += batch["active_ms"]//3
                if major:
                    offers = [[x, 0, 0 if x < 3 else 1] for x in (2, 5, 11)]
                    selected = rng.choice(offers)[0]
                    elapsed = rng.randint(1250, 6000)
                    batch["drafts"].append([level, clock, build, 0, elapsed, 0, selected, offers, held,
                                            sum(1 << x[0] for x in offers), 0])
                    batch["menu_ms"] += elapsed
                    if selected in (2, 11):
                        build |= 1 << (3 if selected == 11 else 2)
                    held |= 1 << selected
            batch.update(build=build, level=level)
            validate(batch, synthetic=True)
            yield batch
            if batch["players"] == 2:
                guest = guest_choices(batch, f"{100001+run:032x}")
                validate(guest, synthetic=True)
                yield guest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path)
    parser.add_argument("--runs", type=int, default=24)
    args = parser.parse_args()
    if not 1 <= args.runs <= 10000:
        parser.error("--runs must be between 1 and 10000")
    try:
        # Keep test records and identifiers out of the installation's live database.
        fd = os.open(args.database, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
        os.close(fd)
    except FileExistsError:
        parser.error("choose a new path for the synthetic fixture database")
    initialize(args.database)
    for batch in generate(args.runs):
        store(args.database, batch)
    print(f"SYNTHETIC TEST FIXTURES: {args.runs} generated runs in {args.database}")


if __name__ == "__main__":
    main()
