"""Private, versioned cloud slots for the Rookfall browser build."""

from hashlib import scrypt, sha256
from http import HTTPStatus
import json
import os
from pathlib import Path
import re
import secrets
from tempfile import NamedTemporaryFile
from threading import Lock
from time import time


class CloudError(Exception):
    def __init__(self, status):
        self.status = status


TOKEN = re.compile(r"[A-Za-z0-9_-]{43}")
USERNAME = re.compile(r"[a-z0-9_]{3,20}")
PIN = re.compile(r"[0-9]{4,12}")
SESSION_AGE = 90 * 86400
AUTH_LIMITS = {}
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
        profile_versions = (0x31504652, 0x32504652, 0x33504652, 0x34504652, 0x35504652, 0x36504652, 0x37504652, 0x38504652, 0x39504652)
        if (version not in profile_versions and not 1 <= version <= 99
                or len(raw) != int.from_bytes(raw[4:8], "little")
                or (version in (0x38504652, 0x39504652) and len(raw) < 720)
                or (version == 0x37504652 and len(raw) < 500)
                or (version == 0x36504652 and len(raw) < 496)
                or len(raw) > 64000):
            raise CloudError(HTTPStatus.BAD_REQUEST)
        digest = 2166136261
        for byte in raw[12:]:
            digest = ((digest ^ byte) * 16777619) & 0xFFFFFFFF
        if digest != int.from_bytes(raw[8:12], "little"):
            raise CloudError(HTTPStatus.BAD_REQUEST)
    return {"save": save, "prefs": prefs}


def required_format(snapshot):
    prefix = snapshot["save"][:8] if snapshot else ""
    return {"52465035": 5, "52465036": 6, "52465037": 7, "52465038": 8, "52465039": 9}.get(prefix, 4)


def has_lifetime_stats(snapshot):
    return required_format(snapshot) >= 5


def compatible_record(record, data):
    version = data.get("format", 4)
    if version not in (4, 5, 6, 7, 8, 9) or version < required_format(record["snapshot"]):
        raise CloudError(HTTPStatus.PRECONDITION_FAILED)
    return record


def preserve_lifetime_stats(record, snapshot):
    if required_format(record["snapshot"]) > required_format(snapshot):
        raise CloudError(HTTPStatus.PRECONDITION_FAILED)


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


def account_path(directory, username):
    return directory / ("account-" + sha256(username.encode()).hexdigest())


def limit_auth(bucket, subject, limit):
    now = time()
    for key, history in list(AUTH_LIMITS.items()):
        if history[-1] <= now - 600:
            del AUTH_LIMITS[key]
    history = [at for at in AUTH_LIMITS.get((bucket, subject), []) if at > now - 600]
    if len(history) >= limit:
        raise CloudError(HTTPStatus.TOO_MANY_REQUESTS)
    AUTH_LIMITS[bucket, subject] = history + [now]


def read_account_profile(account, profile):
    if profile == 1:
        return {"revision": account["revision"], "snapshot": account["snapshot"]}
    return account.get("profiles", {}).get(str(profile), {"revision": 0, "snapshot": None})


def write_account_profile(account, profile, record):
    if profile == 1:
        account.update(record)
    else:
        account.setdefault("profiles", {})[str(profile)] = record


def authenticate(data, directory, peer, profile):
    username, pin = data.get("username"), data.get("pin")
    if not isinstance(username, str) or not USERNAME.fullmatch(username) or not isinstance(pin, str) or not PIN.fullmatch(pin):
        raise CloudError(HTTPStatus.BAD_REQUEST)
    register = data["op"] == "register"
    limit_auth(data["op"], peer, 8 if register else 20)
    path = account_path(directory, username)
    if register:
        if path.is_file():
            raise CloudError(HTTPStatus.CONFLICT)
        legacy = data.get("legacy")
        snapshot = None
        if legacy is not None:
            if profile != 1 or not isinstance(legacy, str) or not TOKEN.fullmatch(legacy):
                raise CloudError(HTTPStatus.BAD_REQUEST)
            legacy_path = directory / sha256(legacy.encode()).hexdigest()
            if not legacy_path.is_file():
                raise CloudError(HTTPStatus.NOT_FOUND)
            snapshot = json.loads(legacy_path.read_text(encoding="utf-8"))["snapshot"]
        elif data.get("snapshot") is not None:
            snapshot = validate_snapshot(data["snapshot"])
            if not snapshot["save"]:
                raise CloudError(HTTPStatus.BAD_REQUEST)
        salt = secrets.token_bytes(16)
        digest = scrypt(pin.encode(), salt=salt, n=16384, r=8, p=2).hex()
        account = {"salt": salt.hex(), "pin": digest, "revision": 0, "snapshot": None, "sessions": {}}
        if snapshot is not None:
            write_account_profile(account, profile, {"revision": 1, "snapshot": snapshot})
    else:
        limit_auth("username", username, 8)
        if not path.is_file():
            raise CloudError(HTTPStatus.UNAUTHORIZED)
        account = json.loads(path.read_text(encoding="utf-8"))
        digest = scrypt(pin.encode(), salt=bytes.fromhex(account["salt"]), n=16384, r=8, p=2).hex()
        if not secrets.compare_digest(account["pin"], digest):
            raise CloudError(HTTPStatus.UNAUTHORIZED)
    if "player" not in account:
        account["player"] = secrets.token_hex(16)
    now = int(time())
    sessions = [(key, expiry) for key, expiry in account["sessions"].items() if expiry > now]
    secret = secrets.token_urlsafe(32)
    account["sessions"] = dict(sessions[-15:])
    account["sessions"][sha256(secret.encode()).hexdigest()] = now + SESSION_AGE
    atomic_write(path, account)
    revision = read_account_profile(account, profile)["revision"]
    return {"token": f"{username}.{secret}", "revision": revision, "player": account["player"],
            "restore": revision > 0 and (not register or data.get("legacy") is not None)}


def session_username(directory, token):
    if "." not in token:
        return ""
    username, secret = token.split(".", 1)
    if not USERNAME.fullmatch(username) or not TOKEN.fullmatch(secret):
        return ""
    path = account_path(directory, username)
    with LOCK:
        if not path.is_file():
            return ""
        sessions = json.loads(path.read_text(encoding="utf-8"))["sessions"]
    return username if sessions.get(sha256(secret.encode()).hexdigest(), 0) > time() else ""


def account_command(data, directory, username, secret, profile):
    path = account_path(directory, username)
    if not path.is_file():
        raise CloudError(HTTPStatus.UNAUTHORIZED)
    account = json.loads(path.read_text(encoding="utf-8"))
    session = sha256(secret.encode()).hexdigest()
    if account["sessions"].get(session, 0) <= time():
        raise CloudError(HTTPStatus.UNAUTHORIZED)
    record = read_account_profile(account, profile)
    if data["op"] == "identity":
        if "player" not in account:
            account["player"] = secrets.token_hex(16)
            atomic_write(path, account)
        return {"player": account["player"]}
    if data["op"] == "load":
        return compatible_record(record, data)
    if data["op"] == "logout":
        del account["sessions"][session]
    elif data["op"] == "upload":
        if type(data.get("revision")) is not int or data["revision"] != record["revision"]:
            raise CloudError(HTTPStatus.CONFLICT)
        snapshot = validate_snapshot(data.get("snapshot"))
        if not snapshot["save"]:
            raise CloudError(HTTPStatus.BAD_REQUEST)
        preserve_lifetime_stats(record, snapshot)
        record = {"revision": record["revision"] + 1, "snapshot": snapshot}
        write_account_profile(account, profile, record)
    else:
        raise CloudError(HTTPStatus.BAD_REQUEST)
    atomic_write(path, account)
    return {"revision": record["revision"]}


def cloud(data, directory, peer="local", profile=1):
    kind = data.get("op")
    with LOCK:
        directory.mkdir(mode=0o700, parents=True, exist_ok=True)
        if kind in ("register", "login"):
            return authenticate(data, directory, peer, profile)
        if kind == "create" and profile == 1:
            save = validate_snapshot(data.get("snapshot"))
            if not save["save"]:
                raise CloudError(HTTPStatus.BAD_REQUEST)
            token = secrets.token_urlsafe(32)
            path = directory / sha256(token.encode()).hexdigest()
            atomic_write(path, {"revision": 1, "snapshot": save})
            return {"token": token, "revision": 1}
        token = data.get("token")
        if isinstance(token, str) and "." in token:
            username, secret = token.split(".", 1)
            if USERNAME.fullmatch(username) and TOKEN.fullmatch(secret):
                return account_command(data, directory, username, secret, profile)
        if profile != 1 or not isinstance(token, str) or TOKEN.fullmatch(token) is None:
            raise CloudError(HTTPStatus.NOT_FOUND)
        path = directory / sha256(token.encode()).hexdigest()
        if not path.is_file():
            raise CloudError(HTTPStatus.NOT_FOUND)
        record = json.loads(path.read_text(encoding="utf-8"))
        if kind == "load":
            return compatible_record(record, data)
        if kind == "upload":
            revision = data.get("revision")
            if type(revision) is not int or revision != record["revision"]:
                raise CloudError(HTTPStatus.CONFLICT)
            save = validate_snapshot(data.get("snapshot"))
            if not save["save"]:
                raise CloudError(HTTPStatus.BAD_REQUEST)
            preserve_lifetime_stats(record, save)
            record = {"revision": revision + 1, "snapshot": save}
            atomic_write(path, record)
            return {"revision": record["revision"]}
        raise CloudError(HTTPStatus.BAD_REQUEST)


def cloud_wire(body, directory, peer="local", profile=1):
    lines = body.splitlines()
    if not lines:
        raise CloudError(HTTPStatus.BAD_REQUEST)
    fields = lines[0].split()
    if not fields:
        raise CloudError(HTTPStatus.BAD_REQUEST)
    if fields[0] == "F" and len(lines) == 1:
        from social import social_wire
        return social_wire(fields, directory, peer)
    action = fields[0]
    if action in ("A", "S"):
        if not 3 <= len(fields) <= (4 if action == "A" else 3):
            raise CloudError(HTTPStatus.BAD_REQUEST)
        if len(lines) != 1 and not (action == "A" and len(fields) == 3 and len(lines) == 3):
            raise CloudError(HTTPStatus.BAD_REQUEST)
        data = {"op": "register" if action == "A" else "login", "username": fields[1], "pin": fields[2]}
        if len(fields) == 4:
            data["legacy"] = fields[3]
        if len(lines) == 3:
            data["snapshot"] = {"save": lines[1], "prefs": [None if x == "-" else x for x in lines[2].split()]}
        result = cloud(data, directory, peer, profile)
        return f"{result['token']} {result['revision']} {int(result['restore'])} {result['player']}"
    if action == "I" and len(fields) == 2 and len(lines) == 1:
        return cloud({"op": "identity", "token": fields[1]}, directory, peer, profile)["player"]
    if action == "X" and len(fields) == 2 and len(lines) == 1:
        return str(cloud({"op": "logout", "token": fields[1]}, directory, peer, profile)["revision"])
    if action == "C" and len(fields) == 1 or action == "U" and len(fields) == 3:
        if len(lines) != 3:
            raise CloudError(HTTPStatus.BAD_REQUEST)
        prefs = [None if item == "-" else item for item in lines[2].split()]
        data = {"op": "create" if action == "C" else "upload", "snapshot": {"save": lines[1], "prefs": prefs}}
        if action == "U":
            data.update(token=fields[1], revision=int(fields[2]))
        result = cloud(data, directory, peer, profile)
        return (f"{result['token']} " if action == "C" else "") + str(result["revision"])
    if action in ("R", "R5", "R6", "R7", "R8", "R9") and len(fields) == 2 and len(lines) == 1:
        result = cloud({"op": "load", "token": fields[1], "format": 4 if action == "R" else int(action[1])},
                       directory, peer, profile)
        snapshot = result["snapshot"]
        if snapshot is None:
            return str(result["revision"])
        return f"{result['revision']}\n{snapshot['save']}\n" + " ".join(
            value if value is not None else "-" for value in snapshot["prefs"]
        )
    raise CloudError(HTTPStatus.BAD_REQUEST)
