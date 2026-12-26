"""Exercise the development and hosted room protocols on isolated local data."""
import os
from pathlib import Path
import socket
import subprocess
import sys
from tempfile import TemporaryDirectory
import time
from urllib.error import HTTPError
from urllib.request import urlopen

rooms = Path(__file__).resolve().parents[1] / "ports/rooms"
sys.path.insert(0, str(rooms))
import relay


def verify(post):
    def send(command, expected=200, version=relay.PROTOCOL):
        status, text = post(f"{version} {command}")
        assert status == expected, (version, command.split()[0], status, expected)
        return text

    # Keep a previous-release game alive while current clients play. A
    # mismatched join must leave the seat available to a matching player.
    _, old, old_host, *_ = send("C 0 012344", version=relay.PROTOCOL - 1).split()
    send(f"J {old}", 412)
    old_guest = send(f"J {old}", version=relay.PROTOCOL - 1).split()[2]
    send(f"R {old} {old_guest} 0", version=relay.PROTOCOL - 1)
    send(f"R {old} {old_host} 1", version=relay.PROTOCOL - 1)
    send(f"I {old} {old_guest} 1\n2 75 0", version=relay.PROTOCOL - 1)

    send("C 0 12345", 400)
    send("C 0 12345X", 400)
    for mode in range(6):
        message = f"C {mode} 000000"
        state, code, host, actual, _ = send(message).split()
        assert (state, code, int(actual)) == ("W", "000000", mode)
        send(f"L 0 {host}")
    state, code, host, *_ = send("C 0 012345").split()
    assert code == "012345"
    send("C 1 012345", 409)
    send("J 12345", 400)
    send("J 012345", 412, version=relay.PROTOCOL - 1)  # Different simulation rules.
    guest = send("J 012345").split()[2]
    send(f"R {code} {guest} 0")
    send(f"R {code} {host} 1")
    send(f"I {code} {guest} 1\n2 75 0")
    packet = f"P {code} {host} 2\n1 0 1 2 1"
    reply = send(packet)
    assert reply.endswith("\nA 2 75 0")
    send(f"I {code} {guest} 1\n2 75 0")
    send(f"I {code} {guest} 2\n2 76 0")
    assert send(packet) == reply
    send(packet + " 0 1 2 0", 409)
    # Guest stalls for five seconds. Never discard an unacknowledged frame.
    for serial, first, end in [(3, 2, 76), (4, 76, 151)]:
        frames = "\n".join(map(str, range(first, end)))
        response = send(f"P {code} {host} {serial}\n{frames}")
        assert response.splitlines()[1:] == (["A 2 76 0"] if serial == 3 else [])
    blocked = f"P {code} {host} 5\n151"
    send(blocked, 429)
    assert len(send(f"P {code} {guest} 0 0").splitlines()) == 1
    first = send(f"P {code} {guest} 0 1")
    assert first.splitlines()[1:] == ["F 1 0 1 2 1"]
    assert send(f"P {code} {guest} 0 1") == first
    send(f"P {code} {guest} 1 0")
    send(blocked)
    frames = send(f"P {code} {guest} 1 150").splitlines()[1:]
    assert frames == [f"F {i}" for i in range(2, 152)]
    send(f"L {code} {host}")
    send(f"P {code} {guest} 151", 404)

    send(f"P {old} {old_host} 2", 412)
    assert send(f"P {old} {old_host} 2", version=relay.PROTOCOL - 1).endswith("\nA 2 75 0")
    send(f"L {old} {old_host}", version=relay.PROTOCOL - 1)


def local(message):
    try:
        return 200, relay.relay(message)
    except relay.RelayError as error:
        return error.status, ""


def apache(message):
    endpoint = "room-input" if message.split()[1] == "I" else "room-relay"
    try:
        with urlopen(f"http://{address}/{endpoint}", message.encode(), timeout=3) as reply:
            return reply.status, reply.read().decode()
    except HTTPError as error:
        return error.code, ""


if __name__ == "__main__":
    verify(local)
    with TemporaryDirectory() as data:
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            target = sock.getsockname()
            address = f"127.0.0.1:{target[1]}"
        server = subprocess.Popen(["php", "-S", address, str(rooms / "apache-service.php")],
                                  env=dict(os.environ, ROOKFALL_DATA_DIR=data), stderr=subprocess.DEVNULL)
        try:
            for attempt in range(50):
                try:
                    with socket.create_connection(target):
                        break
                except OSError:
                    time.sleep(.02)
            verify(apache)
        finally:
            server.terminate()
            server.wait()
    print("Both room adapters passed version isolation, legacy rooms, custom codes, duplicate suppression and replay backpressure.")
