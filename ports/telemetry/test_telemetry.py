"""Integration tests use a temporary SQLite file and a loopback HTTP listener."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import closing
from copy import deepcopy
from http.client import HTTPConnection
import json
from pathlib import Path
import sqlite3
from tempfile import TemporaryDirectory
import threading
import unittest

from collector import BODY_LIMIT, RETENTION_SECONDS, Rates, Rejected, Server, decode, expire, initialize, store
from fixtures import generate, guest_choices, sample
from report import report


class Contract(unittest.TestCase):
    def setUp(self):
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "samples.sqlite"
        initialize(self.path)
        self.body = dict(sample(1), synthetic=0, level=2, levels=[[2, 10000, -1]],
                         drafts=[[2, 10000, 1, 0, 1800, 0, 2, [[2, 0, 0]], 1, 4]])

    def n(self):
        with closing(sqlite3.connect(self.path)) as conn:
            return conn.execute("SELECT COUNT(*) FROM batches").fetchone()[0]

    def test_optional_player_id(self):
        player = "0123456789abcdef" * 2
        identified = dict(self.body, player=player)
        self.assertEqual(identified, decode(json.dumps(identified).encode()))
        for invalid in ("", "A" * 32, "someone@example.com", 0, None):
            with self.subTest(invalid=invalid), self.assertRaises(Rejected):
                decode(json.dumps(dict(self.body, player=invalid)).encode())
        store(self.path, identified)
        store(self.path, dict(identified, run="a" * 32))
        store(self.path, dict(self.body, run="b" * 32))
        stats, = report(self.path)["cohorts"]
        self.assertEqual((stats["runs"], stats["runs_with_player_id"], stats["distinct_player_ids"]), (3, 2, 1))

    def test_enemy_variant_combat(self):
        combat = [[0, 0, 0] for _ in range(16)]
        combat[5] = [3, 2, 1]
        identified = dict(self.body, enemy_combat=combat)
        identified["damage"] = [3] + [0] * 7
        identified["received"] = [0, 2] + [0] * 5
        identified["kills"] = [1] + [0] * 7
        identified["enemies"] = [0, 1, 0, 0, 0]
        self.assertEqual(identified, decode(json.dumps(identified).encode()))
        store(self.path, identified)
        stats, = report(self.path)["cohorts"]
        self.assertEqual(stats["combat"]["by_enemy_variant"], {
            "Elite Bishop": {"hp_lost": 3, "hp_dealt": 2, "defeats": 1}})
        recorded = [[0, 0, 0] for _ in range(16)] + [[3, 2, 1]]
        body = dict(identified, seq=identified["seq"]+1, enemy_combat=recorded)
        store(self.path, decode(json.dumps(body).encode()))
        stats, = report(self.path)["cohorts"]
        self.assertEqual(stats["combat"]["by_enemy_variant"]["Last Recording"],
                         {"hp_lost": 3, "hp_dealt": 2, "defeats": 1})
        for variant in ([], combat[:-1], recorded + [[0, 0, 0]], combat[:5] + [[3, 3, 1]] + combat[6:]):
            with self.assertRaises(Rejected):
                decode(json.dumps(dict(identified, enemy_combat=variant)).encode())

    def test_strict_contract(self):
        self.assertEqual(self.body, decode(json.dumps(self.body).encode()))
        pending = deepcopy(self.body)
        pending.update(level=1, levels=[])
        pending["drafts"][0][5:7] = [3, -1]
        self.assertEqual(pending, decode(json.dumps(pending).encode()))
        for update in ({"schema": True}, {"mode": "debug"}, {"game": "me@example"},
                       {"synthetic": 1}, {"boss_damage": [2]*8}, {"kills": [1]*8}, {"health": [2,0,6]}, {"levels": [[2, 1, -3]]}, {"levels": [[2, 1, 3]]*65},
                       {"room": 123456}, {"build": 128}, {"damage": [-1]*8},
                       {"drafts": [[2, 0, 1, 0, 0, 2, 1, [[2, 0, 0]], 1, 4]]}):
            with self.subTest(update=update), self.assertRaises(Rejected):
                decode(json.dumps(dict(self.body, **update)).encode())
        for data in (b"[]", b" "* (BODY_LIMIT + 1), b"["*4000, b'{"a":1,"a":2}', b'null'):
            with self.assertRaises(Rejected):
                decode(data)

    def test_idempotence_and_cleanup(self):
        now = 1800000000
        with ThreadPoolExecutor(max_workers=8) as pool:
            list(pool.map(lambda _: store(self.path, self.body, now=now), range(24)))
        self.assertEqual(self.n(), 1)
        with self.assertRaises(Rejected) as conflict:
            store(self.path, dict(self.body, xp=100))
        self.assertEqual(conflict.exception.status, 409)
        # Reordering the queue is safe, and replay cannot extend retention.
        store(self.path, dict(self.body, seq=2), now=now+1000)
        store(self.path, dict(self.body, seq=1), now=now+1000)
        store(self.path, self.body, now=now+1000)
        expire(self.path, now + RETENTION_SECONDS + 1)
        self.assertEqual(self.n(), 2)

    def test_rate(self):
        rates = Rates(per_peer=1, total=2)
        rates.accept("one", now=10)
        rates.accept("two", now=10)
        for peer in ("one", "three"):
            with self.assertRaises(Rejected) as limited:
                rates.accept(peer, now=11)
            self.assertEqual(limited.exception.status, 429)
        rates.accept("one", now=61)

    def test_http(self):
        server = Server(0, self.path)
        thread = threading.Thread(target=server.serve_forever)
        thread.start()
        self.addCleanup(server.server_close)
        self.addCleanup(thread.join)
        self.addCleanup(server.shutdown)

        def post(data, route="/telemetry-v1", content="text/plain"):
            with closing(HTTPConnection("127.0.0.1", server.server_port, timeout=2)) as conn:
                conn.request("POST", route, data, {"Content-Type": content})
                result = conn.getresponse()
                return result.status, result.read()

        payload = json.dumps(self.body)
        self.assertEqual(post(payload), (200, b"OK"))
        self.assertEqual(post(payload, content="application/json"), (200, b"OK"))
        self.assertEqual(post(json.dumps(dict(self.body, active_ms=1)))[0], 409)
        self.assertEqual(post(b"{" * (BODY_LIMIT+1))[0], 413)
        self.assertEqual(post(b"[]")[0], 400)
        self.assertEqual(post(payload, route="/cloud-save")[0], 404)
        self.assertEqual(post(payload, content="application/octet-stream")[0], 415)
        self.assertEqual(self.n(), 1)
        server.rates = Rates(per_peer=0)
        self.assertEqual(post(payload)[0], 429)

    def test_analysis_denominators(self):
        first = deepcopy(self.body)
        offers = [[2, 0, 0], [5, 0, 1]]
        first["drafts"] = [[2, 10000, 1, 0, 500, 1, -1, offers, 1, 36],
                           [2, 10000, 1, 0, 1000, 0, 2, offers, 1, 36]]
        first.update(outcome="partial", boss_ms=8000, xp=4)
        second = dict(first, seq=1, level=5, levels=[[5, 4000, -1]], boss_ms=2000, xp=2,
                      outcome="victory", drafts=[[5, 50000, 5, 0, 200, 0, 5, offers, 5, 36]])
        for row in (first, second, dict(first, run="2"*32, resumed=1, outcome="defeat", levels=[], drafts=[]),
                    dict(first, run="3"*32, seq=2, outcome="victory", levels=[], drafts=[])):
            store(self.path, row)
        cohort, = report(self.path)["cohorts"]
        card = next(x for x in cohort["offers"] if x["id"] == 2)
        self.assertEqual((card["picked"], card["offered"], card["offered_on_pick_views"]), (1, 3, 2))
        self.assertEqual(cohort["interval_seconds"]["major_draft"]["p50"], 40)
        self.assertEqual(cohort["floors"][1]["boss_engaged_seconds_on_floor_clear"]["p50"], 10)
        self.assertEqual(cohort["floors"][1]["xp_per_completed_floor"]["p50"], 6)
        self.assertEqual(cohort["completion_by_starter"]["Hammer"]["n"], 1)
        self.assertEqual(cohort["coverage_flags"], {"resumed": 1, "missing_batches": 1})
        self.assertEqual(cohort["excluded_from_completion"], 2)
        self.assertEqual(report(self.path, game="absent")["cohorts"], [])
        self.assertEqual(report(self.path, rules=3)["cohorts"], [])

    def test_preset_and_ascension_separation(self):
        for rules, stock, kit in ((6, 65535, 13), (7, 65281, 13), (8, 32769, 0)):
            for tier in (0, 20):
                row = dict(self.body, run=f"{rules * 100 + tier:032x}", rules=rules,
                           difficulty=tier, stock=stock, kit=kit)
                store(self.path, decode(json.dumps(row).encode()))
        cohorts = report(self.path)["cohorts"]
        self.assertEqual([(c["rules"], c["difficulty"], c["runs"]) for c in cohorts],
                         [(r, t, 1) for r in (6, 7, 8) for t in (0, 20)])
        self.assertEqual(report(self.path, rules=8, difficulty=20)["cohorts"], [cohorts[-1]])
        with self.assertRaises(Rejected):
            decode(json.dumps(dict(self.body, rules=8, kit=-1)).encode())

    def test_mode_party_separation(self):
        for i, (mode, players) in enumerate((("campaign", 1), ("campaign", 2), ("endless", 1))):
            store(self.path, dict(self.body, run=f"{i:032x}", mode=mode, players=players))
        campaigns = report(self.path)["cohorts"]
        self.assertEqual([(c["players"], c["runs"]) for c in campaigns], [(1, 1), (2, 1)])
        self.assertEqual(campaigns[1]["combat_and_xp_scope"], "both rooks combined")
        self.assertEqual(campaigns[1]["party_build_level_health_scope"], "primary rook")
        endless, = report(self.path, mode="endless")["cohorts"]
        self.assertEqual((endless["runs"], endless["mode"]), (1, "endless"))

    def test_guest_observations(self):
        party = deepcopy(self.body)
        party.update(players=2, xp=100, outcome="victory")
        # Early schema-1 batches retain their implicit party scope / primary seat.
        del party["scope"]
        store(self.path, decode(json.dumps(party).encode()))
        first = party["drafts"][0]
        other = guest_choices(dict(party, drafts=[[*first, 0]]), "e"*32)
        store(self.path, decode(json.dumps(other).encode()))
        couch = deepcopy(party)
        couch.update(run="f"*32, outcome="leave", xp=50)
        # Player two can have a higher level than player one in the same game.
        couch["drafts"] = [[*first, 0], [25, *first[1:], 1]]
        store(self.path, decode(json.dumps(couch).encode()))
        cohort, = report(self.path, players=2)["cohorts"]
        self.assertEqual((cohort["runs"], cohort["batches"], cohort["fresh_terminal_sessions"]), (2, 2, 2))
        self.assertEqual(cohort["independent_guest_choice_streams"], 1)
        self.assertEqual((cohort["floors"][1]["xp"], cohort["floors"][1]["observed_runs"]), (150, 2))
        self.assertEqual(cohort["last_observed_outcome"], {"victory": 1, "leave": 1})
        self.assertEqual(cohort["draft_views_by_source"],
                         {"primary": {"pick": 2}, "couch_partner": {"pick": 1}, "room_guest": {"pick": 1}})
        self.assertEqual(cohort["room_guest_level_interval_seconds"]["n"], 1)
        self.assertEqual(cohort["interval_seconds"]["level"]["n"], 2)
        for override in ({"players": 1}, {"xp": 2}, {"damage": [1]*8}, {"drafts": [first]},
                         {"drafts": [[*first, 0]]}, {"health": [2, 3, 5]}):
            with self.subTest(override=override), self.assertRaises(Rejected):
                decode(json.dumps(dict(other, **override)).encode())

    def test_synthetic_isolation(self):
        for row in generate(8):
            store(self.path, row)
        self.assertEqual(report(self.path)["cohorts"], [])
        result = report(self.path, synthetic=True)
        self.assertEqual(result["data"], "SYNTHETIC TEST FIXTURES")
        self.assertEqual(sum(r["runs"] for r in result["cohorts"]), 8)


if __name__ == "__main__":
    unittest.main()
