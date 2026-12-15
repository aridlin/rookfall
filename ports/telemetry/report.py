#!/usr/bin/env python3
"""Read a local balancing database and print a cohort-separated JSON report."""
import argparse
from collections import Counter, defaultdict
from contextlib import closing
from itertools import groupby
import json
from math import ceil, floor, sqrt
from pathlib import Path
import sqlite3

WEAPONS = ("Hammer", "Chair", "Cards", "Yo-Yo", "Rivet", "Arc", "Bomb", "Other")
TERMINAL = ("victory", "defeat", "leave")

ENEMY_VARIANTS = (
    "Pawn", "Bishop", "Sentry", "Hopper", "Pin Bishop", "Elite Bishop", "Elite Sentry",
    "Iron King", "Glass Regent", "Arbiter", "Gatekeeper", "Hollow Knight", "Kwietek",
    "Sweeper", "Mortar", "Bellman", "Last Recording",
)


def loadouts(mask):
    return " + ".join(WEAPONS[i] for i in range(7) if mask & (1 << i)) or "none"


def set_bits(mask):
    while mask:
        bit = mask & -mask
        yield bit.bit_length() - 1
        mask ^= bit


def percentiles(values):
    values = sorted(values)
    result = {"n": len(values)}
    if values:
        for pct in (10, 50, 90):
            pos = (len(values) - 1) * pct / 100
            left, right = floor(pos), ceil(pos)
            result[f"p{pct}"] = round(values[left] + (pos-left)*(values[right]-values[left]), 2)
    return result


def proportion(numerator, denominator):
    return round(numerator/denominator, 4) if denominator else None


def completion(outcomes):
    n = sum(outcomes.values())
    wins = outcomes["victory"]
    result = {"n": n, "wins": wins, "fraction": proportion(wins, n)}
    if n:
        p = wins/n
        z = 1.96
        width = z*sqrt(p*(1-p)/n + z*z/(4*n*n))
        mid, divisor = p + z*z/(2*n), 1 + z*z/n
        result["wilson95"] = [round(max(0, (mid-width)/divisor), 4), round(min(1, (mid+width)/divisor), 4)]
    return result


def choice_counts(counts):
    return {**counts, "pick_per_offer": proportion(counts["picked"], counts["offered"]),
            "pick_per_offer_on_pick_views": proportion(counts["picked"], counts["offered_on_pick_views"])}


class Floor:
    def __init__(self):
        self.seen = self.xp = self.active = self.kills = self.damage_taken = self.defeats = 0
        self.pressure_sum = self.pressure_n = 0
        self.transition_levels = []
        self.end_levels = []
        self.boss_seconds = []
        self.minimum_hp = []
        self.ending_hp = []
        self.xp_per_completed_floor = []
        self.endpoints = Counter()

    def observe(self, rows, contiguous):
        self.seen += 1
        self.xp += sum(r["xp"] for r in rows)
        self.active += sum(r["active_ms"] for r in rows)
        self.kills += sum(sum(r["kills"]) for r in rows)
        self.damage_taken += sum(sum(r["received"]) for r in rows)
        outcome = rows[-1]["outcome"]
        self.endpoints[outcome] += 1
        self.defeats += int(outcome == "defeat")
        self.pressure_sum += sum(r["pressure"][0] for r in rows)
        self.pressure_n += sum(r["pressure"][1] for r in rows)
        self.end_levels.append(rows[-1]["level"])
        self.minimum_hp.append(min(r["health"][0] for r in rows))
        self.ending_hp.append(rows[-1]["health"][1])
        if rows[-1]["outcome"] in ("floor", "victory"):
            self.transition_levels.append(rows[-1]["level"])
            if contiguous:
                self.xp_per_completed_floor.append(sum(r["xp"] for r in rows))
                boss = sum(r["boss_ms"] for r in rows)
                if boss:
                    self.boss_seconds.append(boss/1000)

    def report(self):
        minutes = self.active / 60000
        return {"observed_runs": self.seen, "xp": self.xp, "active_minutes": round(minutes, 2),
                "xp_per_active_minute": proportion(self.xp, minutes),
                "xp_per_completed_floor": percentiles(self.xp_per_completed_floor),
                "level_at_exit_or_last_seen": percentiles(self.end_levels),
                "level_at_floor_clear": percentiles(self.transition_levels),
                "kills_per_active_minute": proportion(self.kills, minutes),
                "damage_taken_per_active_minute": proportion(self.damage_taken, minutes),
                "minimum_primary_hp": percentiles(self.minimum_hp), "ending_primary_hp": percentiles(self.ending_hp),
                "mean_enemy_pressure": proportion(self.pressure_sum, self.pressure_n),
                "last_observed_outcome": self.endpoints,
                "defeats_per_clear_or_defeat": proportion(self.defeats, self.defeats + len(self.transition_levels)),
                "observed_defeats": self.defeats, "defeats_per_observed_run": proportion(self.defeats, self.seen),
                "boss_engaged_seconds_on_floor_clear": percentiles(self.boss_seconds)}


class Cohort:
    def __init__(self):
        self.runs = self.segments = self.runs_with_player_id = 0
        self.observed_players = set()
        self.outcomes = Counter()
        self.censoring = Counter()
        self.end_levels = []
        self.end_floors = []
        self.starters = defaultdict(Counter)
        self.loadouts = defaultdict(Counter)
        self.floors = defaultdict(Floor)
        self.level_s = []
        self.major_s = []
        self.decision_s = []
        self.first_major_s = []
        self.automatic = Counter()
        self.guest_level_s = []
        self.guest_automatic = Counter()
        self.guest_streams = self.guest_batches = 0
        self.choice_source_views = defaultdict(Counter)
        self.choice_source_options = defaultdict(Counter)
        self.times = Counter()
        self.combat = Counter()
        self.dealt = Counter()
        self.boss_damage = Counter()
        self.kills = Counter()
        self.enemies = Counter()
        self.enemy_combat = defaultdict(Counter)
        self.enemy_combat_batches = 0
        self.received = Counter()
        self.views = Counter()
        self.frequency = Counter()
        self.eligible = Counter()
        self.options = defaultdict(Counter)
        self.by_build = defaultdict(Counter)
        self.by_spec = defaultdict(Counter)

    def observe(self, rows):
        last = rows[-1]
        contiguous = rows[0]["seq"] == 0 and all(b["seq"] == a["seq"] + 1 for a, b in zip(rows, rows[1:]))
        self.observe_choices(rows, contiguous)
        player = last.get("player")
        if player:
            self.observed_players.add(player)
        if last.get("scope", "party") == "guest_choices":
            self.guest_streams += 1
            self.guest_batches += len(rows)
            return
        self.runs += 1
        self.runs_with_player_id += bool(player)
        self.segments += len(rows)
        self.outcomes[last["outcome"]] += 1
        if not contiguous:
            self.censoring["missing_batches"] += 1
        if last["resumed"]:
            self.censoring["resumed"] += 1
        if contiguous and not last["resumed"] and last["outcome"] in TERMINAL:
            end = last["outcome"]
            self.end_levels.append(last["level"])
            self.end_floors.append(last["floor"])
            starter = WEAPONS[last["starter"]] if last["starter"] >= 0 else "unknown"
            self.starters[starter][end] += 1
            self.loadouts[loadouts(last["build"])][end] += 1
        self.frequency[loadouts(last["build"])] += 1
        floors = defaultdict(list)
        for row in rows:
            floors[row["floor"]].append(row)
            self.times.update({k: row[k] for k in ("active_ms", "menu_ms", "paused_ms")})
            self.combat.update({k: row[k] for k in ("castles", "checks", "healed")})
            for k, counter in (("damage", self.dealt), ("boss_damage", self.boss_damage), ("kills", self.kills)):
                counter.update(dict(zip(WEAPONS, row[k])))
            if "enemy_combat" in row:
                self.enemy_combat_batches += 1
                for name, (lost, dealt, defeats) in zip(ENEMY_VARIANTS, row["enemy_combat"]):
                    if lost or dealt or defeats:
                        self.enemy_combat[name].update(hp_lost=lost, hp_dealt=dealt, defeats=defeats)
            self.enemies.update(dict(enumerate(row["enemies"])))
            self.received.update(dict(enumerate(row["received"])))
        for floor_number, batches in floors.items():
            self.floors[floor_number].observe(batches, contiguous and not last["resumed"])

    def observe_choices(self, rows, contiguous):
        previous = {}
        guest = rows[0].get("scope", "party") == "guest_choices"
        intervals = self.guest_level_s if guest else self.level_s
        grants = self.guest_automatic if guest else self.automatic
        for row in rows:
            for _, interval, grant in row["levels"]:
                if interval >= 0:
                    intervals.append(interval/1000)
                if grant >= 0:
                    grants[grant] += 1
            for hand in row["drafts"]:
                level, at, build, relics, elapsed, action, selected, offers, held, eligible = hand[:10]
                seat = hand[10] if len(hand) == 11 else 0
                source = "room_guest" if guest else "couch_partner" if seat else "primary"
                event = ("pick", "redraw", "banish", "unfinished")[action]
                self.choice_source_views[source][event] += 1
                self.views[event] += 1
                if action != 3:
                    self.decision_s.append(elapsed/1000)
                # A Royal Relic promotion and successive redraws are not new milestone levels.
                previous_major = previous.get(seat)
                if contiguous and offers[0][0] < 128 and (not previous_major or previous_major[0] != level):
                    if previous_major is None:
                        if not row["resumed"]:
                            self.first_major_s.append(at/1000)
                    elif at >= previous_major[1]:
                        self.major_s.append((at - previous_major[1])/1000)
                    previous[seat] = (level, at)
                namespace = 128 if offers[0][0] >= 128 else 0
                self.eligible.update(namespace + bit for bit in set_bits(eligible))
                held_ids = tuple(set_bits(held))
                for key, rank, rarity in offers:
                    observation = {"offered": 1, "picked": int(action == 0 and key == selected),
                                   "banished": int(action == 2 and key == selected),
                                   "offered_on_pick_views": int(action == 0)}
                    self.choice_source_options[(source, key)].update(observation)
                    self.options[(key, rank, rarity)].update(observation)
                    self.by_build[(key, build)].update(observation)
                    for existing in held_ids:
                        self.by_spec[(key, existing)].update(observation)

    def report(self):
        plays = sum(self.times.values())
        total_damage = sum(self.dealt.values())
        total_kills = sum(self.kills.values())
        return {
            "runs": self.runs, "batches": self.segments,
            "distinct_player_ids": len(self.observed_players),
            "runs_with_player_id": self.runs_with_player_id, "last_observed_outcome": self.outcomes,
            "independent_guest_choice_streams": self.guest_streams,
            "guest_choice_batches": self.guest_batches,
            "fresh_terminal_sessions": len(self.end_levels),
            "excluded_from_completion": self.runs - len(self.end_levels),
            "coverage_flags": self.censoring, "final_level_fresh_observed_runs": percentiles(self.end_levels),
            "final_floor_fresh_observed_runs": percentiles(self.end_floors),
            "floors": {k: v.report() for k, v in sorted(self.floors.items())},
            "interval_seconds": {"level": percentiles(self.level_s), "major_draft": percentiles(self.major_s),
                                 "first_major": percentiles(self.first_major_s), "decision": percentiles(self.decision_s)},
            "time_ms": self.times, "menu_fraction_foreground": proportion(self.times["menu_ms"], plays),
            "combat": {**self.combat, "enemies_defeated_by_kind": self.enemies,
                       "damage_received_by_source": self.received,
                       "enemy_variant_batches": self.enemy_combat_batches,
                       "by_enemy_variant": self.enemy_combat},
            "weapons": {w: {"damage": self.dealt[w], "boss_damage": self.boss_damage[w],
                            "other_damage": self.dealt[w]-self.boss_damage[w], "kills": self.kills[w],
                            "damage_share": proportion(self.dealt[w], total_damage),
                            "kill_share": proportion(self.kills[w], total_kills)} for w in WEAPONS},
            "draft_views": self.views, "draft_views_by_source": self.choice_source_views,
            "automatic_grants": self.automatic, "guest_automatic_grants": self.guest_automatic,
            "room_guest_level_interval_seconds": percentiles(self.guest_level_s),
            "offers_by_seat_source": [{"source": source, "id": uid, **choice_counts(c)}
                                      for (source, uid), c in sorted(self.choice_source_options.items())],
            "eligible_views_by_id": self.eligible,
            "offers": [{"id": uid, "prior_rank": rank, "rarity": rarity, **choice_counts(c)}
                       for (uid, rank, rarity), c in sorted(self.options.items())],
            "offers_by_equipped_build": [{"id": uid, "build": loadouts(mask), **choice_counts(c)}
                                         for (uid, mask), c in sorted(self.by_build.items())],
            "offers_by_held_upgrade": [{"id": uid, "held_id": existing, **choice_counts(c)}
                                       for (uid, existing), c in sorted(self.by_spec.items())],
            "completion_by_starter": {k: completion(v) for k, v in self.starters.items()},
            "completion_by_final_build": {k: completion(v) for k, v in self.loadouts.items()},
            "last_observed_build_frequency": self.frequency.most_common(),
        }


def grouped_records(path):
    if path.is_dir():
        for shard in sorted(path.glob("batch-*.json")):
            stored = json.loads(shard.read_text())
            rows = sorted((body for _, body in stored.values()), key=lambda body: (body["run"], body["seq"]))
            # A run always hashes to one shard. PHP preserves large JSON integers
            # as decimal strings, so restore those fields before reading masks.
            for _, run_rows in groupby(rows, lambda body: body["run"]):
                party = list(run_rows)
                for body in party:
                    for draft in body["drafts"]:
                        draft[8] = int(draft[8])
                        draft[9] = int(draft[9])
                yield party
        return
    with closing(sqlite3.connect(path.resolve().as_uri() + "?mode=ro", uri=True)) as conn:
        records = conn.execute("SELECT run, body FROM batches ORDER BY run,seq")
        for _, run_rows in groupby(records, lambda row: row[0]):
            yield (json.loads(body) for _, body in run_rows)


def report(path, *, game=None, rules=None, mode="campaign", players=None, difficulty=None, synthetic=False):
    cohorts = defaultdict(Cohort)
    for run_rows in grouped_records(path):
        groups = defaultdict(list)
        for data in run_rows:
            if data["synthetic"] != int(synthetic):
                continue
            context = tuple(data[k] for k in ("game", "rules", "mode", "players", "difficulty"))
            filters = (game, rules, mode, players, difficulty)
            if all(value is None or value == actual for value, actual in zip(filters, context)):
                groups[(context, data.get("scope", "party"))].append(data)
        for (context, _scope), rows in groups.items():
            cohorts[context].observe(rows)
    return {"data": "SYNTHETIC TEST FIXTURES" if synthetic else "shared gameplay observations",
            "cohorts": [{"game": g, "rules": r, "mode": m, "players": p, "difficulty": d,
                         "combat_and_xp_scope": "both rooks combined" if p == 2 else "solo",
                         "party_build_level_health_scope": "primary rook" if p == 2 else "solo",
                         "draft_scope": "observed seats, pre-choice contexts" if p == 2 else "solo",
                         **v.report()}
                        for (g, r, m, p, d), v in sorted(cohorts.items())]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path, help="SQLite database or private PHP collector directory")
    parser.add_argument("--game")
    parser.add_argument("--rules", type=int)
    parser.add_argument("--mode", choices=("campaign", "endless", "sandbox"), default="campaign")
    parser.add_argument("--players", type=int, choices=(1, 2))
    parser.add_argument("--difficulty", type=int)
    parser.add_argument("--synthetic", action="store_true", help="show ONLY synthetic fixtures")
    args = parser.parse_args()
    print(json.dumps(report(args.database, game=args.game, rules=args.rules, mode=args.mode,
                            players=args.players, difficulty=args.difficulty, synthetic=args.synthetic), indent=2))


if __name__ == "__main__":
    main()
