#!/usr/bin/env python3
"""Development server for Rookfall web, room codes, and private cloud saves."""

import argparse
from collections import defaultdict, deque
from functools import partial
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
from threading import Lock
from time import monotonic

from cloud import CloudError, MAX_BODY as CLOUD_MAX_BODY, cloud, cloud_wire, session_username
from relay import RelayError, relay

PUBLIC = Path(__file__).resolve().parents[2] / "public"
RATE_LOCK = Lock()
attempts = defaultdict(deque)


def rate_limit(address, category, limit, period):
    now = monotonic()
    with RATE_LOCK:
        for key, history in list(attempts.items()):
            while history and now - history[0] > key[2]:
                history.popleft()
            if not history:
                del attempts[key]
        history = attempts[(address, category, period)]
        if len(history) >= limit:
            raise RelayError(HTTPStatus.TOO_MANY_REQUESTS)
        history.append(now)


class Handler(SimpleHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def reply(self, status, value, wire):
        if wire:
            body = value.encode("ascii")
        else:
            body = json.dumps(value, separators=(",", ":")).encode()
        self.send_response(status)
        self.send_header("Content-Type","text/plain; charset=us-ascii" if wire else "application/json")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        if body:
            try:
                self.wfile.write(body)
            except (BrokenPipeError, ConnectionResetError):
                pass

    def do_POST(self):
        route = self.path
        profile = 1
        if route in ("/cloud-slot-2", "/cloud-slot-3", "/cloud-save-2", "/cloud-save-3"):
            profile = int(route[-1])
            route = route[:-2]
        wire = route in ("/room-relay", "/room-input", "/cloud-slot")
        if not wire and route != "/cloud-save":
            self.send_error(HTTPStatus.NOT_FOUND)
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            ceiling = 24 * 1024 if route in ("/room-relay", "/room-input") else CLOUD_MAX_BODY
            if not 0 < length <= ceiling:
                self.close_connection = True
                raise RelayError(HTTPStatus.REQUEST_ENTITY_TOO_LARGE)
            raw = self.rfile.read(length)
            address = self.client_address[0]
            if route in ("/room-relay", "/room-input"):
                data = raw.decode("ascii")
                if data.startswith(("3 H ", "3 J ", "4 H ", "4 J ", "5 H ", "5 J ", "6 H ", "6 J ", "7 H ", "7 J ", "8 H ", "8 J ", "9 H ", "9 J ", "10 H ", "10 J ", "11 H ", "11 J ", "12 H ", "12 J ")):
                    rate_limit(address, "room", 16, 45)
                result = relay(data, lambda token: session_username(self.server.cloud_dir, token))
            elif wire:
                data = raw.decode("ascii")
                if data.startswith("C\n"):
                    rate_limit(address, "cloud", 5, 600)
                result = cloud_wire(data,self.server.cloud_dir,address,profile)
            else:
                if self.headers.get_content_type() != "application/json":
                    raise CloudError(HTTPStatus.UNSUPPORTED_MEDIA_TYPE)
                data = json.loads(raw)
                if not isinstance(data, dict):
                    raise CloudError(HTTPStatus.BAD_REQUEST)
                if data.get("op") == "create":
                    rate_limit(address, "cloud", 5, 600)
                result = cloud(data,self.server.cloud_dir,address,profile)
            self.reply(HTTPStatus.OK,result,wire)
        except (CloudError,RelayError) as error:
            self.reply(error.status,"" if wire else {},wire)
        except (ValueError,UnicodeError):
            self.reply(HTTPStatus.BAD_REQUEST,"" if wire else {},wire)

    def setup(self):
        self.request.settimeout(8)
        super().setup()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bind", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--cloud-dir", type=Path, default=Path(os.environ.get(
        "ROOKFALL_CLOUD_DIR", str(Path.home() / ".local/share/rookfall-cloud")
    )), help="persistent, private cloud slot directory outside public files")
    options = parser.parse_args()
    if options.cloud_dir.resolve().is_relative_to(PUBLIC):
        parser.error("--cloud-dir must be outside the public directory")
    with ThreadingHTTPServer((options.bind, options.port), partial(Handler, directory=PUBLIC)) as server:
        server.daemon_threads = True
        server.cloud_dir = options.cloud_dir
        print(f"Rookfall rooms at http://{options.bind}:{options.port}", flush=True)
        server.serve_forever()


if __name__ == "__main__":
    main()
