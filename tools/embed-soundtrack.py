"""Assemble the compressed tracks directly into each desktop executable."""
from pathlib import Path
import json
import sys

repo = Path(__file__).resolve().parents[1]
output = Path(sys.argv[1])
lines = [
    "#ifdef _WIN32",
    '.section .rdata,"dr"',
    "#else",
    ".section .rodata",
    "#endif",
]
for name in ("lofi", "rush", "breakcore", "jazz", "line", "shop", "kwietek", "dance"):
    path = json.dumps(str(repo / "public" / f"music-{name}.ogg"), ensure_ascii=False)
    label = f"rook_music_{name}"
    lines.extend([
        ".balign 16",
        f".globl {label}",
        f"{label}:",
        f".incbin {path}",
        f".L{name}_end:",
        ".balign 4",
        f".globl {label}_size",
        f"{label}_size:",
        f".long .L{name}_end - {label}",
    ])
lines.extend(["#ifndef _WIN32", '.section .note.GNU-stack,"",%progbits', "#endif"])
output.write_text("\n".join(lines) + "\n", encoding="utf-8")
