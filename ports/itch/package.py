"""Add the itch.io launch page to an existing standalone Rookfall web release."""
from argparse import ArgumentParser
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

here = Path(__file__).resolve().parent
parser = ArgumentParser()
parser.add_argument("release", type=Path)
parser.add_argument("poster", type=Path)
parser.add_argument("font_directory", type=Path, help="Barlow Condensed directory with OFL.txt")
parser.add_argument("output", type=Path)
args = parser.parse_args()
with ZipFile(args.release) as source:
    names = set(source.namelist())
    if not {"index.html", "profiles.js", "rook-runtime.wasm", "rook-runtime.js"} <= names or "play.html" in names:
        parser.error("Expected the standalone web release without a trailer")
    with ZipFile(args.output, "x", ZIP_DEFLATED, compresslevel=9) as target:
        for name in sorted(names - {"icon.svg"}):
            target.writestr("play.html" if name == "index.html" else name, source.read(name))
        target.write(here / "index.html", "index.html")
        target.write(here.parents[1] / "public/icon.svg", "icon.svg")
        target.write(args.poster, "trailer.jpg")
        target.write(args.font_directory / "BarlowCondensed-ExtraBold.ttf", "barlow.ttf")
        target.write(args.font_directory / "OFL.txt", "BARLOW-LICENSE.txt")
    with ZipFile(args.output) as result:
        for name in names - {"icon.svg"}:
            assert source.read(name) == result.read("play.html" if name == "index.html" else name)
