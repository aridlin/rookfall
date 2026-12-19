"""Authenticated, bounded input relay for browser and native players."""

from collections import deque
from dataclasses import dataclass, field
from hashlib import sha256
from http import HTTPStatus
from secrets import randbelow, randbits, token_urlsafe
from threading import Lock
from time import monotonic

PROTOCOL = 27
SUPPORTED_PROTOCOLS = tuple(str(version) for version in range(3, PROTOCOL + 1))
LOCK = Lock()
ROOMS = {}


class RelayError(Exception):
    def __init__(self, status):
        self.status = status


@dataclass
class Room:
    mode: int
    seed: int
    protocol: int = PROTOCOL
    ready: int = 0
    input_seq: int = 0
    guest_ack: int = 0
    host_poll: int = 0
    host_digest: bytes = b""
    host_reply: str = ""
    host: str = field(default_factory=lambda: token_urlsafe(24))
    guest: str = ""
    names: list[str] = field(default_factory=lambda: ["", ""])
    created: float = field(default_factory=monotonic)
    seen: list[float] = field(default_factory=lambda: [monotonic(), monotonic()])
    frames: deque = field(default_factory=lambda: deque(maxlen=150))
    inputs: deque = field(default_factory=lambda: deque(maxlen=140))


def waiting_room_owned_by(code, name):
    with LOCK:
        room = ROOMS.get(code)
        return bool(room and not room.guest and room.names[0] == name and monotonic() - room.created < 180)


def valid_action(parts):
    if len(parts) != 3:
        return False
    op, code, value = parts
    if op == 1:
        return 0 <= code <= 22 and 0 <= value <= 3
    if op == 2:
        return 0 <= code < 184 and value == 0
    if op == 11:
        return code in (0, 1) and 0 < value <= 1000000000
    if op == 10:
        return 0 <= code < 65536 and 0 <= value < 112
    if op == 8:
        return 0 < code <= 1000000000 and 0 <= value < 80802
    if op == 9:
        return 0 <= code <= 6 and 0 < value <= 1000000
    if op == 7:
        return 0 <= code < 10 and 0 <= value < 5
    if op in (3, 5, 6):
        return abs(code) <= 100 and abs(value) <= 100
    return op == 4 and code == value == 0


def status(room, code, seat):
    token = room.host if seat == 0 else room.guest
    state = "P" if room.guest else "W"
    if room.protocol >= 14 and room.guest and room.ready != 3:
        state = "ABC"[room.ready]
    reply = f"{state} {code:06d} {token} {room.mode} {room.seed}"
    return reply + " " + " ".join(name or "-" for name in room.names) if any(room.names) else reply


def relay(body, account_name=None):
    lines = body.splitlines()
    if not lines or len(lines) > 85:
        raise RelayError(HTTPStatus.BAD_REQUEST)
    head = lines[0].split()
    if len(head) < 3 or head[0] not in SUPPORTED_PROTOCOLS:
        raise RelayError(HTTPStatus.PRECONDITION_FAILED)
    version, operation, key, *tail = head
    version = int(version)
    if version >= 25 and operation == "J" and (len(key) != 6 or not key.isdigit()):
        raise RelayError(HTTPStatus.BAD_REQUEST)
    number = int(key)
    now = monotonic()
    custom = operation == "C" and version >= 25
    if custom:
        if not tail or len(tail[0]) != 6 or not tail[0].isdigit():
            raise RelayError(HTTPStatus.BAD_REQUEST)
        requested = int(tail.pop(0))
    opening = operation in ("H", "J") or custom
    name = ""
    if opening:
        if len(lines) != 1 or len(tail) > (1 if version >= 10 else 0):
            raise RelayError(HTTPStatus.BAD_REQUEST)
        if tail and account_name is not None:
            name = account_name(tail[0])
    with LOCK:
        for code, room in list(ROOMS.items()):
            if (room.guest and now - min(room.seen) > 18) or (not room.guest and now - room.created > 180):
                del ROOMS[code]
        if operation == "H" or custom:
            if not 0 <= number <= (2 if version==3 else 5):
                raise RelayError(HTTPStatus.BAD_REQUEST)
            if custom and requested in ROOMS:
                raise RelayError(HTTPStatus.CONFLICT)
            if len(ROOMS) >= 300:
                raise RelayError(HTTPStatus.SERVICE_UNAVAILABLE)
            code = requested if custom else 100000 + randbelow(900000)
            while code in ROOMS:
                code = 100000 + randbelow(900000)
            room = Room(number, randbits(32), version)
            room.names[0] = name
            ROOMS[code] = room
            return status(room, code, 0)
        room = ROOMS.get(number)
        if room is None:
            raise RelayError(HTTPStatus.NOT_FOUND)
        if room.protocol != version:
            raise RelayError(HTTPStatus.PRECONDITION_FAILED)
        if operation == "J":
            if room.guest:
                raise RelayError(HTTPStatus.CONFLICT)
            room.guest = token_urlsafe(24)
            room.names[1] = name
            room.seen = [now, now]
            return status(room, number, 1)
        if not tail or tail[0] not in (room.host, room.guest) or not tail[0]:
            raise RelayError(HTTPStatus.FORBIDDEN)
        seat = int(tail[0] == room.guest)
        room.seen[seat] = now
        if operation == "I" and version >= 4 and seat == 1 and len(tail) == 2:
            batch = int(tail[1])
            if batch <= room.input_seq:
                return "OK"
            if batch != room.input_seq + 1 or not 1 <= len(lines) - 1 <= 32:
                raise RelayError(HTTPStatus.BAD_REQUEST)
            actions = lines[1:]
            if not all(valid_action(tuple(map(int, line.split()))) for line in actions):
                raise RelayError(HTTPStatus.BAD_REQUEST)
            if len(room.inputs) + len(actions) > 140:
                raise RelayError(HTTPStatus.TOO_MANY_REQUESTS)
            room.inputs.extend(actions)
            room.input_seq = batch
            return "OK"
        if operation == "L":
            del ROOMS[number]
            return "OK"
        if operation == "R" and version >= 14 and room.guest and len(tail) == 2 and len(lines) == 1:
            room.ready |= 1 << seat
            operation = "P"
        capacity = 150
        if version >= 25 and seat == 1:
            if len(lines) != 1:
                raise RelayError(HTTPStatus.BAD_REQUEST)
            if len(tail) == 3:
                capacity = int(tail.pop())
            if not 0 <= capacity <= 150:
                raise RelayError(HTTPStatus.BAD_REQUEST)
        if operation != "P" or len(tail) != 2:
            raise RelayError(HTTPStatus.BAD_REQUEST)
        if not room.guest or (version >= 14 and room.ready != 3):
            return status(room, number, seat)
        sequence = int(tail[1])
        previous = room.frames[-1][0] if room.frames else 0
        if seat == 0:
            # A host poll consumes guest actions. Replaying a lost reply must
            # return those same actions without committing the frames again.
            if version >= 25:
                digest = sha256(body.encode()).digest()
                if sequence == room.host_poll and digest == room.host_digest:
                    return room.host_reply
                if sequence < 1 or (room.host_poll and sequence != room.host_poll + 1):
                    raise RelayError(HTTPStatus.CONFLICT)
                if previous + len(lines) - 1 > room.guest_ack + room.frames.maxlen:
                    raise RelayError(HTTPStatus.TOO_MANY_REQUESTS)
            staged = []
            for line in lines[1:]:
                count, *events = map(int, line.split())
                if count != previous + 1 or len(events) % 4 or len(events) > 120:
                    raise RelayError(HTTPStatus.BAD_REQUEST)
                for i in range(0, len(events), 4):
                    if events[i] not in (0, 1) or not valid_action(events[i+1:i+4]):
                        raise RelayError(HTTPStatus.BAD_REQUEST)
                staged.append((count, line))
                previous = count
            room.frames.extend(staged)
            pending = list(room.inputs)
            room.inputs.clear()
            reply = "\n".join([status(room, number, seat), *("A " + event for event in pending)])
            if version >= 25:
                room.host_poll, room.host_digest, room.host_reply = sequence, digest, reply
            return reply
        if sequence < 0 or (room.frames and sequence < room.frames[0][0] - 1):
            raise RelayError(HTTPStatus.CONFLICT)
        if version >= 25:
            if sequence > previous:
                raise RelayError(HTTPStatus.BAD_REQUEST)
            room.guest_ack = max(room.guest_ack, sequence)
        events = []
        for line in lines[1:]:
            action = tuple(map(int, line.split()))
            if not valid_action(action):
                raise RelayError(HTTPStatus.BAD_REQUEST)
            events.append(line)
        room.inputs.extend(events)
        return "\n".join([status(room, number, seat), *("F " + line for index, line in room.frames if sequence < index <= sequence + capacity)])
