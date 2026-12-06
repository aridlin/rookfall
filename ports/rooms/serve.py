#!/usr/bin/env python3
"""Serve the Rookfall web build and relay room codes for direct browser matches."""

import argparse
from collections import defaultdict, deque
from functools import partial
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import secrets
from threading import Lock
from time import monotonic

from cloud import CloudError, MAX_BODY as CLOUD_MAX_BODY, cloud

PUBLIC = Path(__file__).resolve().parents[2] / "public"
ROOM_TTL = 180
MAX_ROOMS = 350
MAX_BODY = 24 * 1024
STATE_LOCK = Lock()
rooms = {}
attempts = defaultdict(deque)
cloud_creates = defaultdict(deque)


class RoomError(Exception):
    def __init__(self, status):
        self.status = status


def description(data, kind):
    if not isinstance(data, dict) or data.get("type") != kind:
        raise RoomError(HTTPStatus.BAD_REQUEST)
    sdp = data.get("sdp")
    if not isinstance(sdp, str) or not sdp.startswith("v=0"):
        raise RoomError(HTTPStatus.BAD_REQUEST)
    return {"type": kind, "sdp": sdp}


def limit_cloud_creation(address):
    now = monotonic()
    with STATE_LOCK:
        for ip, history in list(cloud_creates.items()):
            while history and now - history[0] > 600:
                history.popleft()
            if not history:
                del cloud_creates[ip]
        history = cloud_creates[address]
        if len(history) >= 5:
            raise RoomError(HTTPStatus.TOO_MANY_REQUESTS)
        history.append(now)


def signal(data, address):
    action = data.get("op")
    now = monotonic()
    with STATE_LOCK:
        for code, room in list(rooms.items()):
            if now > room["expires"]:
                del rooms[code]
        for client, history in list(attempts.items()):
            while history and now - history[0] > 45:
                history.popleft()
            if not history:
                del attempts[client]
        if action in ("create", "claim"):
            history = attempts[address]
            if len(history) >= 16:
                raise RoomError(HTTPStatus.TOO_MANY_REQUESTS)
            history.append(now)
        if action == "create":
            if len(rooms) >= MAX_ROOMS:
                raise RoomError(HTTPStatus.SERVICE_UNAVAILABLE)
            mode = data.get("mode")
            if type(mode) is not int or not 0 <= mode <= 2:
                raise RoomError(HTTPStatus.BAD_REQUEST)
            offer = description(data.get("offer"), "offer")
            while True:
                code = 100000 + secrets.randbelow(900000)
                if code not in rooms:
                    break
            host = secrets.token_urlsafe(24)
            rooms[code] = {"host": host, "offer": offer, "mode": mode, "expires": now + ROOM_TTL}
            return {"code": code, "token": host}
        code = data.get("code")
        if type(code) is not int or code not in rooms:
            raise RoomError(HTTPStatus.NOT_FOUND)
        room = rooms[code]
        if action == "claim":
            if "answer" in room or now < room.get("claimUntil", 0):
                raise RoomError(HTTPStatus.CONFLICT)
            room["guest"] = secrets.token_urlsafe(24)
            room["claimUntil"] = now + 22
            return {"offer": room["offer"], "mode": room["mode"], "token": room["guest"]}
        token = data.get("token")
        if not isinstance(token, str):
            raise RoomError(HTTPStatus.FORBIDDEN)
        host = secrets.compare_digest(room["host"], token)
        guest = secrets.compare_digest(room.get("guest", ""), token)
        if action == "answer" and guest and now <= room["claimUntil"] and "answer" not in room:
            room["answer"] = description(data.get("answer"), "answer")
            return {}
        if action == "poll" and host:
            return {"answer": room.get("answer")}
        if action == "leave":
            if host:
                del rooms[code]
                return {}
            if guest and "answer" not in room:
                room.pop("guest")
                room.pop("claimUntil")
                return {}
        raise RoomError(HTTPStatus.FORBIDDEN)


class Handler(SimpleHTTPRequestHandler):
    def send_json(self, status, value):
        body = json.dumps(value, separators=(",", ":")).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/room-config":
            self.send_json(HTTPStatus.OK, {"iceServers": self.server.ice_servers})
        else:
            super().do_GET()

    def do_POST(self):
        if self.path not in ("/room-signal", "/cloud-save"):
            self.send_error(HTTPStatus.NOT_FOUND)
            return
        try:
            if self.headers.get_content_type() != "application/json":
                raise RoomError(HTTPStatus.UNSUPPORTED_MEDIA_TYPE)
            length = int(self.headers.get("Content-Length", "0"))
            ceiling = CLOUD_MAX_BODY if self.path == "/cloud-save" else MAX_BODY
            if not 0 < length <= ceiling:
                raise RoomError(HTTPStatus.REQUEST_ENTITY_TOO_LARGE)
            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict):
                raise RoomError(HTTPStatus.BAD_REQUEST)
            if self.path == "/cloud-save":
                if data.get("op") == "create":
                    limit_cloud_creation(self.client_address[0])
                value = cloud(data, self.server.cloud_dir)
            else:
                value = signal(data, self.client_address[0])
            self.send_json(HTTPStatus.OK, value)
        except (RoomError, CloudError) as error:
            self.send_json(error.status, {})
        except (ValueError, UnicodeError):
            self.send_json(HTTPStatus.BAD_REQUEST, {})

    def setup(self):
        self.request.settimeout(8)
        super().setup()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bind", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--ice", default=os.environ.get(
        "ROOKFALL_ICE_SERVERS", '[{"urls":"stun:stun.l.google.com:19302"}]'
    ), help="JSON array of public ICE server configuration")
    parser.add_argument("--cloud-dir", type=Path, default=Path(os.environ.get(
        "ROOKFALL_CLOUD_DIR", str(Path.home() / ".local/share/rookfall-cloud")
    )), help="persistent, private cloud slot directory outside public files")
    options = parser.parse_args()
    if options.cloud_dir.resolve().is_relative_to(PUBLIC):
        parser.error("--cloud-dir must be outside the public directory")
    ice = json.loads(options.ice)
    if not isinstance(ice, list):
        parser.error("--ice must be a JSON array")
    with ThreadingHTTPServer((options.bind, options.port), partial(Handler, directory=PUBLIC)) as server:
        server.ice_servers = ice
        server.cloud_dir = options.cloud_dir
        print(f"Rookfall rooms at http://{options.bind}:{options.port}", flush=True)
        server.serve_forever()


if __name__ == "__main__":
    main()
