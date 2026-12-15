"""Offline RFP5 → RFP6 → RFP7 → RFP8 → RFP9 checks for both room adapters and both client protocols."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "ports" / "rooms"))
import cloud


def fixture(version, length):
    data = bytes(length - 12)
    digest = 2166136261
    for byte in data:
        digest = ((digest ^ byte) * 16777619) & 0xFFFFFFFF
    return (struct.pack("<III", 0x30504652 + (version << 24), length, digest) + data).hex()


def check(call):
    old, latest = fixture(5, 204), fixture(6, 496)
    prefs = " ".join(["-"] * 12)
    token, revision = call(f"C\n{old}\n{prefs}").split()
    assert call(f"R5 {token}").splitlines()[1] == old
    assert call(f"R6 {token}").splitlines()[1] == old
    assert call(f"U {token} {revision}\n{fixture(6, 492)}\n{prefs}") == 400
    assert call(f"U {token} {revision}\n{latest}\n{prefs}") == "2"
    assert call(f"R5 {token}") == 412
    assert call(f"R {token}") == 412
    assert call(f"U {token} 2\n{old}\n{prefs}") == 412
    assert call(f"R6 {token}").splitlines()[1] == latest
    assert call({"op": "load", "token": token, "format": 5}) == 412
    assert call({"op": "load", "token": token, "format": 6})["snapshot"]["save"] == latest
    assert call(f"R7 {token}").splitlines()[1] == latest
    current = fixture(7, 500)
    assert call(f"U {token} 2\n{fixture(7, 496)}\n{prefs}") == 400
    assert call(f"U {token} 2\n{current}\n{prefs}") == "3"
    assert call(f"R6 {token}") == 412
    assert call(f"U {token} 3\n{latest}\n{prefs}") == 412
    assert call(f"R7 {token}").splitlines()[1] == current
    assert call({"op": "load", "token": token, "format": 6}) == 412
    assert call({"op": "load", "token": token, "format": 7})["snapshot"]["save"] == current

    newest = fixture(8, 720)
    assert call(f"U {token} 3\n{fixture(8, 584)}\n{prefs}") == 400
    assert call(f"U {token} 3\n{newest}\n{prefs}") == "4"
    assert call(f"R7 {token}") == 412
    assert call(f"U {token} 4\n{current}\n{prefs}") == 412
    assert call(f"R8 {token}").splitlines()[1] == newest
    assert call({"op": "load", "token": token, "format": 8})["snapshot"]["save"] == newest

    forms = fixture(9, 720)
    assert call(f"U {token} 4\n{fixture(9, 719)}\n{prefs}") == 400
    assert call(f"U {token} 4\n{forms}\n{prefs}") == "5"
    assert call(f"R8 {token}") == 412
    assert call(f"U {token} 5\n{newest}\n{prefs}") == 412
    assert call(f"R9 {token}").splitlines()[1] == forms
    assert call({"op": "load", "token": token, "format": 8}) == 412
    assert call({"op": "load", "token": token, "format": 9})["snapshot"]["save"] == forms


with tempfile.TemporaryDirectory() as folder:
    def python_call(data):
        try:
            return (cloud.cloud if isinstance(data, dict) else cloud.cloud_wire)(data, Path(folder))
        except cloud.CloudError as exc:
            return exc.status

    def php_call(data):
        script = """
        require 'ports/rooms/apache-service.php';
        $request = json_decode(stream_get_contents(STDIN), true);
        try {
            echo json_encode(is_array($request)
                ? cloudSave($argv[1], $request)
                : cloudWire($argv[1], $request, 1));
        } catch (RequestError $e) {echo $e->getCode();}
        """
        return json.loads(subprocess.check_output(
            ["php", "-r", script, folder], cwd=ROOT, input=json.dumps(data).encode()))

    check(python_call)
    check(php_call)
    print("Both services accepted RFP5 to RFP9 migration and blocked malformed saves and older client overwrites.")
