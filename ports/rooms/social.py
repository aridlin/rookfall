"""Private friend relationships and opt-in public profile totals."""

import json
import struct
from http import HTTPStatus
from time import time

import cloud
import relay

RELATIONSHIP_LIMIT = 64
PRESENCE_SECONDS = 75
INVITE_SECONDS = 180


def public_totals(account):
    totals = [0] * 7
    for slot in (1, 2, 3):
        snapshot = cloud.read_account_profile(account, slot)["snapshot"]
        if not cloud.has_lifetime_stats(snapshot):
            continue
        save = bytes.fromhex(snapshot["save"])
        if len(save) < 204:
            continue
        ms, captures, _, _, started, wins, defeats, floor, best = struct.unpack_from("<3Q6I", save, 156)
        totals[0] += min(ms, 10**15)
        totals[1] += started
        totals[2] += wins
        totals[3] += defeats
        totals[4] += min(captures, 10**15)
        totals[5] = max(totals[5], min(floor, 10**7))
        totals[6] = max(totals[6], min(best, 10**9))
    totals[0] //= 1000
    return totals


def social_wire(fields, directory, peer):
    if len(fields) not in (3, 4, 5):
        raise cloud.CloudError(HTTPStatus.BAD_REQUEST)
    _, action, token, *args = fields
    expected = {"beat": 0, "list": 0, "view": 1, "publish": 1, "request": 1,
                "accept": 1, "remove": 1, "invite": 2, "dismiss": 1}
    if expected.get(action) != len(args):
        raise cloud.CloudError(HTTPStatus.BAD_REQUEST)
    user = cloud.session_username(directory, token)
    if not user and (token != "-" or action != "view"):
        raise cloud.CloudError(HTTPStatus.UNAUTHORIZED)
    if action not in ("beat", "list"):
        with cloud.LOCK:
            cloud.limit_auth("social", user or peer, 48)
    if action == "publish":
        if args[0] not in ("0", "1"):
            raise cloud.CloudError(HTTPStatus.BAD_REQUEST)
    elif args and not cloud.USERNAME.fullmatch(args[0]):
        raise cloud.CloudError(HTTPStatus.BAD_REQUEST)
    target = args[0] if args else ""
    if action == "invite" and (len(args[1]) != 6 or not args[1].isdigit()):
        raise cloud.CloudError(HTTPStatus.BAD_REQUEST)
    now = int(time())
    path = directory / "social-v1.json"
    with cloud.LOCK:
        state = json.loads(path.read_text(encoding="utf-8")) if path.is_file() else {}
        connections = state.setdefault("connections", {})
        presence = state.setdefault("presence", {})
        sharing = state.setdefault("sharing", {})
        invites = state.setdefault("invites", {})
        list_for_user = connections.get(user, {})
        relation = list_for_user.get(target)
        if action in ("request", "accept", "remove", "invite", "dismiss"):
            if target == user or not cloud.account_path(directory, target).is_file():
                raise cloud.CloudError(HTTPStatus.NOT_FOUND)
        if action == "request" and relation is None:
            incoming = connections.get(target, {})
            if len(list_for_user) >= RELATIONSHIP_LIMIT or len(incoming) >= RELATIONSHIP_LIMIT:
                raise cloud.CloudError(HTTPStatus.CONFLICT)
            connections.setdefault(user, {})[target] = "O"
            connections.setdefault(target, {})[user] = "I"
        elif action == "accept":
            if relation not in ("I", "F"):
                raise cloud.CloudError(HTTPStatus.CONFLICT)
            connections[user][target] = connections[target][user] = "F"
        elif action == "remove":
            for a, b in ((user, target), (target, user)):
                connections.get(a, {}).pop(b, None)
                invites.get(a, {}).pop(b, None)
                if not connections.get(a):
                    connections.pop(a, None)
        elif action == "publish":
            if target == "1":
                sharing[user] = True
            else:
                sharing.pop(user, None)
        elif action == "invite":
            if relation != "F":
                raise cloud.CloudError(HTTPStatus.CONFLICT)
            if not relay.waiting_room_owned_by(int(args[1]), user):
                raise cloud.CloudError(HTTPStatus.NOT_FOUND)
            invites.setdefault(target, {})[user] = [args[1], now + INVITE_SECONDS]
        elif action == "dismiss":
            invites.get(user, {}).pop(target, None)

        # A heartbeat records only an expiry and carries no room or gameplay data.
        if user and (action == "beat" or action not in ("list", "view")):
            presence[user] = now + PRESENCE_SECONDS
        if action != "view" and (action != "list"):
            state["presence"] = {name: expiry for name, expiry in presence.items() if expiry > now}
            state["invites"] = {name: live for name, sent in invites.items()
                                if (live := {sender: item for sender, item in sent.items() if item[1] > now})}
            cloud.atomic_write(path, state)
        if action == "beat":
            return "OK"

        out = [f"F {user or '-'} {int(bool(sharing.get(user)))}"]
        for name, status in sorted(connections.get(user, {}).items()):
            out.append(f"E {status} {name} {int(status == 'F' and presence.get(name, 0) > now)}")
            invite = invites.get(user, {}).get(name)
            if status == "F" and invite and invite[1] > now:
                out.append(f"E J {name} {invite[0]}")
        if action == "view":
            account = cloud.account_path(directory, target)
            if not account.is_file() or (user != target and target not in sharing):
                out.append(f"P {target} 0")
            else:
                totals = public_totals(json.loads(account.read_text(encoding="utf-8")))
                out.append(f"P {target} 1 " + " ".join(map(str, totals)))
        return "\n".join(out)
