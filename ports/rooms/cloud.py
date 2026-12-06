"""Private, versioned cloud slots for the Rookfall browser build."""

from hashlib import sha256
from http import HTTPStatus
import json
import os
from pathlib import Path
import re
import secrets
from tempfile import NamedTemporaryFile
from threading import Lock


class CloudError(Exception):
    def __init__(self, status):
        self.status = status


TOKEN = re.compile(r"[A-Za-z0-9_-]{43}")
PROFILE = re.compile(r"[0-9a-f]{24,131072}")
LOCK = Lock()
MAX_BODY = 140 * 1024


def validate_snapshot(data):
    if not isinstance(data, dict):
        raise CloudError(HTTPStatus.BAD_REQUEST)
    save = data.get("save")
    prefs = data.get("prefs")
    if (not isinstance(save, str) or (save and (not PROFILE.fullmatch(save) or len(save) % 2))
            or not isinstance(prefs, list) or len(prefs) != 12
            or any(item is not None and (not isinstance(item, str) or
                                        not re.fullmatch(r"-?\d{1,10}", item)) for item in prefs)):
        raise CloudError(HTTPStatus.BAD_REQUEST)
    if save:
        raw = bytes.fromhex(save)
        version = int.from_bytes(raw[:4], "little")
        profile_versions = (0x31504652, 0x32504652, 0x33504652, 0x34504652)
        if (version not in profile_versions and not 1 <= version <= 99
                or len(raw) != int.from_bytes(raw[4:8], "little")
                or len(raw) > 64000):
            raise CloudError(HTTPStatus.BAD_REQUEST)
        digest = 2166136261
        for byte in raw[12:]:
            digest = ((digest ^ byte) * 16777619) & 0xFFFFFFFF
        if digest != int.from_bytes(raw[8:12], "little"):
            raise CloudError(HTTPStatus.BAD_REQUEST)
    return {"save": save, "prefs": prefs}


def atomic_write(path, data):
    temporary = None
    try:
        with NamedTemporaryFile("w", dir=path.parent, encoding="utf-8", delete=False) as out:
            temporary = Path(out.name)
            json.dump(data, out, separators=(",", ":"))
            out.flush()
            os.fsync(out.fileno())
        temporary.replace(path)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def cloud(data, directory):
    kind = data.get("op")
    with LOCK:
        directory.mkdir(mode=0o700, parents=True, exist_ok=True)
        if kind == "create":
            save = validate_snapshot(data.get("snapshot"))
            if not save["save"]:
                raise CloudError(HTTPStatus.BAD_REQUEST)
            token = secrets.token_urlsafe(32)
            path = directory / sha256(token.encode()).hexdigest()
            atomic_write(path, {"revision": 1, "snapshot": save})
            return {"token": token, "revision": 1}
        token = data.get("token")
        if not isinstance(token, str) or TOKEN.fullmatch(token) is None:
            raise CloudError(HTTPStatus.NOT_FOUND)
        path = directory / sha256(token.encode()).hexdigest()
        if not path.is_file():
            raise CloudError(HTTPStatus.NOT_FOUND)
        record = json.loads(path.read_text(encoding="utf-8"))
        if kind == "load":
            return record
        if kind == "upload":
            revision = data.get("revision")
            if type(revision) is not int or revision != record["revision"]:
                raise CloudError(HTTPStatus.CONFLICT)
            save = validate_snapshot(data.get("snapshot"))
            if not save["save"]:
                raise CloudError(HTTPStatus.BAD_REQUEST)
            record = {"revision": revision + 1, "snapshot": save}
            atomic_write(path, record)
            return {"revision": record["revision"]}
        raise CloudError(HTTPStatus.BAD_REQUEST)


def cloud_wire(body, directory):
    lines = body.splitlines()
    if not lines:
        raise CloudError(HTTPStatus.BAD_REQUEST)
    fields = lines[0].split()
    if not fields:
        raise CloudError(HTTPStatus.BAD_REQUEST)
    action = fields[0]
    if action == "C" and len(fields) == 1 or action == "U" and len(fields) == 3:
        if len(lines) != 3:
            raise CloudError(HTTPStatus.BAD_REQUEST)
        prefs = [None if item == "-" else item for item in lines[2].split()]
        data = {"op": "create" if action == "C" else "upload", "snapshot": {"save": lines[1], "prefs": prefs}}
        if action == "U":
            data.update(token=fields[1], revision=int(fields[2]))
        result = cloud(data, directory)
        return (f"{result['token']} " if action == "C" else "") + str(result["revision"])
    if action == "R" and len(fields) == 2 and len(lines) == 1:
        result = cloud({"op": "load", "token": fields[1]}, directory)
        snapshot = result["snapshot"]
        return f"{result['revision']}\n{snapshot['save']}\n" + " ".join(
            value if value is not None else "-" for value in snapshot["prefs"]
        )
    raise CloudError(HTTPStatus.BAD_REQUEST)
