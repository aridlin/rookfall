"""Embed the licenses and recording credits in a standalone desktop build."""
import json
from pathlib import Path
import sys

repo = Path(__file__).resolve().parents[1]
output = Path(sys.argv[1])
sources = [
    ("Recording credits", "public/CREDITS.txt"),
    ("Roboto Condensed", "FONT-LICENSE.txt"),
    ("GLM", "include/glm/LICENSE"),
    ("SDL2", "third_party/SDL2-LICENSE.txt"),
]
notice = "\n\n".join(f"{title}\n{(repo / path).read_text(encoding='utf-8').strip()}"
                   for title, path in sources) + "\n"
output.write_text(f"#pragma once\nstatic const char thirdPartyNotices[] = {json.dumps(notice, ensure_ascii=False)};\n",
                  encoding="utf-8")
