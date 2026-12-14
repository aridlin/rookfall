"""Check the sprite font and the catalogs currently covered by localization."""
from pathlib import Path
import re

src = Path(__file__).resolve().parents[1] / "src"
def read(name):
    return (src / name).read_text(encoding="utf-8")

font = re.search(r'extraGlyphs\[\]=U"([^"]+)"', read("font.hpp"))[1]
allowed = set(map(chr, range(32, 91))) | set(font + "™")
words = {}
for path in [src / "language.hpp", *sorted(src.glob("locale_*.hpp"))]:
    for row in read(path.name).splitlines():
        if not row.strip().startswith('{"'):
            continue
        key, *values = re.findall(r'"([^"]*)"', row)
        assert len(values) == 3 and all(values), row
        assert key not in words, f"duplicate translation: {key}"
        for value in values:
            assert not set(value) - allowed, (key, set(value) - allowed)
        words[key] = values

# Keep checks tied to the source tables so added rows cannot silently fall back.
catalogs = [
    ("app.cpp", "fieldNotes"),
    ("achievements.hpp", "awards"),
    ("profile.hpp", "stockItems"),
    ("upgrades.hpp", "catalog"),
    ("evolutions.hpp", "evolutions"),
    ("relics.hpp", "relics"),
    ("incident.hpp", "incidents"),
]
for path, name in catalogs:
    table = read(path).split(name + "[]={", 1)[1].split("};", 1)[0]
    entries = re.findall(r'"([^"]+)","([^"]+)"', table)
    assert entries, name
    for title, detail in entries:
        assert title in words or title in {"KIKO™", "KUKIRIN"}, title
        assert detail in words, detail
    print(name, len(entries))
skins = read("skins.hpp").split("static int themeSwatch", 1)[0]
styles = set(re.findall(r'\{"([^"]+)",', skins))
assert styles and styles - words.keys() == {"2011", "KINGER"}, styles - words.keys()
print("cosmetic names", len(styles))
menus = read("app.cpp").split("float ph=screen==Screen::SaveProfiles?", 1)[1]
panels = menus.split("if(screen==Screen::SaveProfiles){",1)[1].split("}else if(screen==Screen::Workshop){",1)[0]
labels = set(re.findall(r'"([A-Z][A-Z .?!/0-9&-]+)"', panels + read("social_ui.hpp")))
missing = labels - words.keys() - {"P1  WASD / SPACE / Q / E / R"}
assert not missing, missing
print("account and settings labels", len(labels))
def section(name, begin, end):
    return read(name).split(begin,1)[1].split(end,1)[0]

encounters = [
    section("app.cpp", "constexpr WhiteOption whiteOptions", "};"),
    section("app.cpp", "static void whiteDialog(", "static void whiteFreeze("),
    section("app.cpp", "static void collectionOverlay(){", "static void render(){"),
    section("app.cpp", "static void checkFeedback(", "static void hud(){"),
    section("app.cpp", "if(whitePrompt)button(", "else if(court.defeated"),
    section("app.cpp", "static const char* currentFloorName(){", "}"),
    section("floor_art.hpp", "floorNames[]={", "};"),
    section("landmarks.hpp", "landmarkNames[]={", "};"),
    section("court.hpp", "bossName()const{", "};"),
    read("dungeon_map.hpp"),
    read("black_dialogue.hpp"),
]
for source in encounters:
    assert source
    labels = set(re.findall(r'"([A-Z0-9+][A-Z .?!/0-9&+,%Ł\'-]+)"', source))
    missing = labels - words.keys() - {"EL LIL KWIETEK","BUNT BLACK","E / BUNT BLACK"}
    assert not missing, missing
print("Encounter labels, landmarks, map and floor names verified")
print(f"{len(words)} unique keys, three translations each, all glyphs available")
