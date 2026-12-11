#!/usr/bin/env python3
"""Rookfall's optional, loopback-only balancing collector (Python 3.10+)."""
import argparse
from hashlib import blake2b
from contextlib import closing
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import ipaddress
import json
import os
from pathlib import Path
import re
import sqlite3
import sys
import threading
import time

BODY_LIMIT = 32 * 1024
RETENTION_SECONDS = 30 * 24 * 3600
MAX_DATABASE_PAGES = 65536  # 256 MiB at the default 4096-byte page size.
UINT32 = (1 << 32) - 1
UINT64 = (1 << 64) - 1

COUNT_FIELDS = "active_ms paused_ms menu_ms boss_ms xp castles checks healed".split()
VECTOR_LENGTHS = {"pressure": 2, "damage": 8, "boss_damage": 8, "kills": 8,
                  "enemies": 5, "received": 7, "health": 3}
KEYS = set(COUNT_FIELDS) | VECTOR_LENGTHS.keys() | set(
    "schema rules game run seq platform mode players difficulty starter stock kit floor "
    "level build relics outcome resumed synthetic levels drafts".split())


class Rejected(Exception):
    def __init__(self, status=400):
        self.status = status


def require(condition):
    if not condition:
        raise Rejected()


def number(value, lower, upper):
    require(type(value) is int and lower <= value <= upper)


def array(value, lower, upper):
    require(isinstance(value, list) and lower <= len(value) <= upper)


def upgrade(value):
    number(value, 0, 159)
    require(value < 64 or 128 <= value < 160)


def validate(batch, *, synthetic=False):
    require(type(batch) is dict and KEYS <= batch.keys() <= KEYS | {"scope", "player", "enemy_combat"})
    if "player" in batch:
        require(isinstance(batch["player"], str) and re.fullmatch(r"[0-9a-f]{32}", batch["player"]))
    scope = batch.get("scope", "party")
    require(scope in ("party", "guest_choices"))
    number(batch["schema"], 1, 1)
    number(batch["rules"], 1, 65535)
    number(batch["synthetic"], int(synthetic), int(synthetic))
    require(isinstance(batch["game"], str) and
            re.fullmatch(r"[a-zA-Z0-9._+\-]{1,48}", batch["game"]))
    require(isinstance(batch["run"], str) and re.fullmatch(r"[0-9a-f]{32}", batch["run"]))
    require(batch["platform"] in ("linux", "windows", "android", "web"))
    require(batch["mode"] in ("campaign", "endless", "sandbox"))
    require(batch["outcome"] in ("floor", "partial", "suspend", "leave", "victory", "defeat"))
    number(batch["seq"], 0, 10_000_000)
    number(batch["resumed"], 0, 1)
    number(batch["players"], 1, 2)
    number(batch["difficulty"], 0, 20)
    number(batch["starter"], -1, 6)
    number(batch["stock"], 0, 65535)
    number(batch["kit"], 0, 15)
    number(batch["floor"], 1, 10_000_000)
    number(batch["level"], 1, 1_000_000_000)
    number(batch["build"], 0, 127)
    number(batch["relics"], 0, UINT32)
    for name in COUNT_FIELDS:
        number(batch[name], 0, UINT32)
    for name, length in VECTOR_LENGTHS.items():
        array(batch[name], length, length)
        for value in batch[name]:
            number(value, 0, UINT32)
    if scope == "guest_choices":
        require(batch["players"] == 2)
        require(not any(batch[k] for k in COUNT_FIELDS))
        require(not any(any(batch[k]) for k in VECTOR_LENGTHS))
    if "enemy_combat" in batch:
        require(scope == "party")
        combat = batch["enemy_combat"]
        array(combat, 16, 16)
        for row in combat:
            array(row, 3, 3)
            for value in row:
                number(value, 0, UINT32)
        require(sum(row[2] for row in combat) == sum(batch["kills"]))
        require(sum(row[0] for row in combat) <= sum(batch["damage"]))
        require(sum(row[1] for row in combat) <= sum(batch["received"]))
    # These are relationships between counters at the same authority, including co-op.
    require(all(boss <= total for boss, total in zip(batch["boss_damage"], batch["damage"])))
    require(sum(batch["kills"]) == sum(batch["enemies"]))
    require(batch["health"][0] <= batch["health"][1])
    array(batch["levels"], 0, 64)
    for row in batch["levels"]:
        array(row, 3, 3)
        level, interval, automatic = row
        number(level, 1, batch["level"])
        number(interval, -1, UINT32)
        number(automatic, -2, 63)
    array(batch["drafts"], 0, 64)
    for row in batch["drafts"]:
        array(row, 10, 11)
        level, at, build, relics, elapsed, action, selected, offers, held, eligible = row[:10]
        seat = row[10] if len(row) == 11 else 0
        number(seat, int(scope == "guest_choices"), batch["players"] - 1)
        # An open milestone is the next earned level until its choice is confirmed.
        number(level, 1, 1_000_000_000 if scope == "party" and seat else batch["level"] + 1)
        number(at, 0, UINT32)
        number(build, 0, 127)
        number(relics, 0, UINT32)
        number(elapsed, 0, UINT32)
        number(action, 0, 3)
        number(held, 0, UINT64)
        number(eligible, 0, UINT64)
        array(offers, 1, 3)
        seen = set()
        for option in offers:
            array(option, 3, 3)
            key, rank, rarity = option
            upgrade(key)
            number(rank, 0, UINT32 if key >= 128 else 255)
            number(rarity, 0, 2)
            require(key not in seen)
            seen.add(key)
        number(selected, -1, 159)
        if action in (0, 2):
            require(selected in seen)
        else:
            require(selected == -1)


def decode(body):
    if not 0 < len(body) <= BODY_LIMIT:
        raise Rejected(413)

    def unique(pairs):
        obj = dict(pairs)
        require(len(obj) == len(pairs))
        return obj

    try:
        batch = json.loads(body.decode("ascii"), object_pairs_hook=unique)
        validate(batch)
    except (ValueError, RecursionError, UnicodeError):
        raise Rejected() from None
    return batch


def database(path):
    conn = sqlite3.connect(path, timeout=1.5)
    conn.execute(f"PRAGMA max_page_count={MAX_DATABASE_PAGES}")
    conn.execute("PRAGMA secure_delete=ON")
    return conn


def initialize(path):
    with closing(database(path)) as conn, conn:
        conn.execute("""CREATE TABLE IF NOT EXISTS batches (
            run TEXT NOT NULL, seq INTEGER NOT NULL, received INTEGER NOT NULL,
            body TEXT NOT NULL, PRIMARY KEY (run,seq)) WITHOUT ROWID""")
        conn.execute("CREATE INDEX IF NOT EXISTS expires ON batches(received)")


def store(path, batch, *, now=None):
    """First accepted content wins, including out-of-order batches and concurrent retries."""
    body = json.dumps(batch, separators=(",", ":"), sort_keys=True, allow_nan=False)
    with closing(database(path)) as conn, conn:
        inserted = conn.execute("INSERT INTO batches VALUES (?,?,?,?) ON CONFLICT(run,seq) DO NOTHING",
                                (batch["run"], batch["seq"], int(time.time()) if now is None else now, body))
        if not inserted.rowcount:
            previous, = conn.execute("SELECT body FROM batches WHERE run=? AND seq=?",
                                     (batch["run"], batch["seq"])).fetchone()
            if previous != body:
                raise Rejected(409)


def expire(path, now=None):
    cutoff = (int(time.time()) if now is None else now) - RETENTION_SECONDS
    # Short transactions keep cleanup from holding the writer for a full retention window.
    with closing(database(path)) as conn:
        while True:
            with conn:
                count = conn.execute(
                    "DELETE FROM batches WHERE (run,seq) IN "
                    "(SELECT run,seq FROM batches WHERE received < ? LIMIT 256)", (cutoff,)).rowcount
            if count < 256:
                return


class Rates:
    """Fixed one-minute windows, with bounded process-local storage. Never written to disk."""
    def __init__(self, per_peer=60, total=1200):
        self.per_peer = per_peer
        self.total = total
        self.window = -1
        self.counts = {}
        self.key = b""
        self.used = 0
        self.lock = threading.Lock()

    def accept(self, peer, now=None):
        window = int((time.monotonic() if now is None else now) // 60)
        with self.lock:
            if window != self.window:
                self.window = window
                self.counts.clear()
                self.key = os.urandom(16)
                self.used = 0
            token = blake2b(peer.encode("ascii"), digest_size=16, key=self.key).digest()
            if self.used >= self.total or self.counts.get(token, 0) >= self.per_peer:
                raise Rejected(429)
            self.counts[token] = self.counts.get(token, 0) + 1
            self.used += 1


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass  # No IP, headers, URL or request body in service logs.

    def setup(self):
        self.request.settimeout(4)
        super().setup()

    def do_POST(self):
        status, response = 200, b"OK"
        try:
            if self.path != "/telemetry-v1":
                raise Rejected(404)
            peer = self.client_address[0]
            if self.server.proxy_peer:
                # The local reverse proxy must overwrite this header; see deployment instructions.
                peer = str(ipaddress.ip_address(self.headers.get("X-Rookfall-Source", "")))
            self.server.rates.accept(peer)
            if self.headers.get_content_type() not in ("text/plain", "application/json"):
                raise Rejected(415)
            if "Transfer-Encoding" in self.headers or "Content-Encoding" in self.headers:
                raise Rejected(415)
            lengths = self.headers.get_all("Content-Length", [])
            require(len(lengths) == 1 and re.fullmatch("[0-9]{1,9}", lengths[0]))
            length = int(lengths[0])
            if not 0 < length <= BODY_LIMIT:
                raise Rejected(413)
            deadline = time.monotonic() + 4
            body = bytearray()
            while len(body) < length:
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise Rejected(408)
                self.connection.settimeout(remaining)
                chunk = self.rfile.read1(length - len(body))
                require(chunk)
                body.extend(chunk)
            batch = decode(body)
            if batch["game"] == "telemetry-smoke":
                batch["synthetic"] = 1
            store(self.server.path, batch)
        except Rejected as error:
            status, response = error.status, b""
        except TimeoutError:
            status, response = 408, b""
        except ValueError:
            status, response = 400, b""
        except (sqlite3.Error, OSError):
            status, response = 503, b""
        self.send_response(status)
        self.send_header("Content-Length", str(len(response)))
        self.send_header("Content-Type", "text/plain")
        self.send_header("Cache-Control", "no-store")
        if status in (429, 503):
            self.send_header("Retry-After", "60")
        self.end_headers()
        if response:
            self.wfile.write(response)


class Server(ThreadingHTTPServer):
    daemon_threads = True
    request_queue_size = 16

    def __init__(self, port, path, proxy_peer=False):
        super().__init__(("127.0.0.1", port), Handler)
        self.path = path
        self.proxy_peer = proxy_peer
        self.rates = Rates()
        self.slots = threading.BoundedSemaphore(8)

    def process_request(self, request, address):
        if self.slots.acquire(blocking=False):
            try:
                super().process_request(request, address)
            except Exception:
                self.slots.release()
                raise
        else:
            self.shutdown_request(request)

    def process_request_thread(self, request, address):
        try:
            super().process_request_thread(request, address)
        finally:
            self.slots.release()

    def handle_error(self, request, client_address):
        # A dropped network connection should never log an identifying address.
        pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--db", type=Path, required=True)
    parser.add_argument("--port", type=int, default=8766)
    parser.add_argument("--proxy-peer", action="store_true", help="use a header overwritten by the LOCAL proxy")
    parser.add_argument("--prune", action="store_true", help="remove expired batches and exit")
    args = parser.parse_args()
    public = Path(__file__).resolve().parents[2] / "public"
    if args.db.resolve().is_relative_to(public):
        parser.error("keep the database outside the public directory")
    os.umask(0o077)
    args.db.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    initialize(args.db)
    expire(args.db)
    if args.prune:
        return
    stop = threading.Event()

    def maintain():
        while not stop.wait(3600):
            try:
                expire(args.db)
            except sqlite3.Error:
                # Disk/busy failures retry next hour without touching the game services.
                print("Telemetry retention sweep failed; retrying next hour.", file=sys.stderr)

    with Server(args.port, args.db, args.proxy_peer) as server:
        threading.Thread(target=maintain, daemon=True).start()
        try:
            server.serve_forever()
        finally:
            stop.set()


if __name__ == "__main__":
    main()
