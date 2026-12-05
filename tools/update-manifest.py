"""Sign a release manifest after the immutable download directory is ready."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("revision", help="Immutable native directory published on the preview site")
parser.add_argument("assets", type=Path)
parser.add_argument("key", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
if not re.fullmatch(r"native-[0-9a-f]{12}", args.revision):
    parser.error("Expected an immutable native directory")
manifest = Path(__file__).resolve().parents[1] / "ports/android/AndroidManifest.xml"
version = ET.parse(manifest).getroot().attrib["{http://schemas.android.com/apk/res/android}versionName"]
if not re.fullmatch(r"[0-9]{1,4}(\.[0-9]{1,4}){2}", version):
    parser.error("Expected a numeric release version")

rows = ["ROOKFALL-UPDATE-1", version, args.revision]
for name in ("Rookfall-Linux-x64", "Rookfall-Windows-x64.exe", "Rookfall-Android.apk"):
    data = (args.assets / name).read_bytes()
    if not 0 < len(data) <= 32 * 1024 * 1024:
        parser.error(f"Asset outside allowed size range: {name}")
    rows.append(f"{name} {len(data)} {hashlib.sha256(data).hexdigest()}")
payload = ("\n".join(rows) + "\n").encode("ascii")
signature = subprocess.check_output(
    ["openssl", "dgst", "-sha256", "-sign", str(args.key)], input=payload
)
if len(signature) != 384:
    parser.error("Expected a 3072-bit RSA signing key")
args.output.write_bytes(payload + signature)
