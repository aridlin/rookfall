"""Embed the licenses and recording credits in a standalone desktop build."""
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

repo = Path(__file__).resolve().parents[1]
output = Path(sys.argv[1])
sources = [
    ("Recording credits", "public/CREDITS.txt"),
    ("Roboto Condensed", "FONT-LICENSE.txt"),
    ("GLM", "include/glm/LICENSE"),
    ("SDL2", "third_party/SDL2-LICENSE.txt"),
    ("minimp3", "third_party/minimp3-LICENSE.txt"),
    ("stb_vorbis", "third_party/stb_vorbis-LICENSE.txt"),
    ("Opus", "third_party/Opus-LICENSE.txt"),
    ("opusfile", "third_party/opusfile-LICENSE.txt"),
    ("libogg", "third_party/libogg-LICENSE.txt"),
]
notice = "\n\n".join(f"{title}\n{(repo / path).read_text(encoding='utf-8').strip()}"
                   for title, path in sources) + "\n"
manifest = ET.parse(repo / "ports/android/AndroidManifest.xml").getroot()
version = manifest.attrib["{http://schemas.android.com/apk/res/android}versionName"]
parts = ",".join(str(int(part)) for part in version.split(".")) + ",0"
if len(sys.argv) == 3:
    Path(sys.argv[2]).write_text(f'#define ROOKFALL_VERSION "{version}"\n'
                                f'#define ROOKFALL_VERSION_PARTS {parts}\n', encoding="utf-8")
output.write_text(f'#pragma once\n#define ROOKFALL_VERSION "{version}"\n'
                  f"static const char thirdPartyNotices[] = {json.dumps(notice, ensure_ascii=False)};\n",
                  encoding="utf-8")
