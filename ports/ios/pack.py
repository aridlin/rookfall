"""Bundle the same versioned browser build as a self-contained WKWebView document."""
from base64 import b64encode
import json
from pathlib import Path
import plistlib
import sys
import xml.etree.ElementTree as ET

public = Path(__file__).resolve().parents[2] / "public"
app = Path(sys.argv[1])
app.mkdir(parents=True, exist_ok=True)
manifest = ET.parse(public.parent / "ports/android/AndroidManifest.xml").getroot()
android = "{http://schemas.android.com/apk/res/android}"
info = dict(
    CFBundleExecutable="Rookfall", CFBundleName="Rookfall",
    CFBundleIdentifier="pl.aridlin.rookfall", CFBundlePackageType="APPL",
    CFBundleVersion=manifest.attrib[android+"versionCode"],
    CFBundleShortVersionString=manifest.attrib[android+"versionName"],
    CFBundleInfoDictionaryVersion="6.0", CFBundleDevelopmentRegion="en",
    CFBundleSupportedPlatforms=["iPhoneSimulator" if sys.argv[2]=="iphonesimulator" else "iPhoneOS"],
    CFBundleIconFiles=["Icon", "IconPad"], MinimumOSVersion="16.0",
    UIDeviceFamily=[1, 2], LSRequiresIPhoneOS=True, UILaunchScreen={},
    UIRequiresFullScreen=True, UIStatusBarHidden=True,
    UISupportedInterfaceOrientations=["UIInterfaceOrientation"+s for s in (
        "Portrait", "LandscapeLeft", "LandscapeRight", "PortraitUpsideDown")])
(app / "Info.plist").write_bytes(plistlib.dumps(info))

def encode(path):
    return b64encode(path.read_bytes()).decode("ascii")

# Only MP3 is needed. Decode tracks on first play and keep custom blob URLs intact.
init = r"""
var Module = (() => {
  const songs = SONG_DATA;
  function blob(data, type) {
    const raw = atob(data), bytes = new Uint8Array(raw.length);
    for(let i=0;i<raw.length;i++)bytes[i]=raw.charCodeAt(i);
    return URL.createObjectURL(new Blob([bytes],{type}));
  }
  return {
    locateFile(name) {
      if(name.endsWith(".wasm"))return blob("GAME_WASM","application/wasm");
      return name;
    },
    bundledMusic(source) {
      if(source.startsWith("blob:"))return source;
      const name=source.split("?")[0].replace(/\.ogg$/, ".mp3");
      if(!songs[name])throw new Error("Missing music "+name);
      if(!songs[name].startsWith("blob:"))songs[name]=blob(songs[name],"audio/mpeg");
      return songs[name];
    }
  };
})();
"""
init = init.replace("GAME_WASM", encode(public/"rook-runtime.wasm")).replace(
    "SONG_DATA", json.dumps({p.name: encode(p) for p in sorted(public.glob("music-*.mp3"))}))
html = (public/"index.html").read_text().replace('<link rel="icon" href="icon.svg">', '')
for name in ["rooms.js", "cloud.js", "rook-runtime.js"]:
    tag = f'<script src="{name}"></script>'
    assert html.count(tag)==1
    code = (public/name).read_text()
    if name=="rook-runtime.js":
        assert "bundledMusic" in code and "locateFile" in code
        code = init + code
    # A cloud restore must reopen the bundled game even if the user goes offline.
    if name=="cloud.js":
        code = code.replace("location.reload()", "window.webkit.messageHandlers.restart.postMessage(0)")
    html = html.replace(tag, "<script>"+code.replace("</script", r"<\/script")+"\n</script>")
assert "<script src=" not in html
(app/"game.html").write_text(html)
(app/"CREDITS.txt").write_bytes((public/"CREDITS.txt").read_bytes())

# Load the second game in a fresh document so its Emscripten globals never
# collide with Rookfall's. Keep the same web origin for local storage.
flight = public / "slipstream"
html = (flight / "index.html").read_text()
script = (flight / "slipstream.js").read_text()
assert "locateFile" in script and "slipstream.wasm" in script
assert html.count("new URLSearchParams(location.search)") == 1
html = html.replace("new URLSearchParams(location.search)",
                    "new URLSearchParams('__FLIGHT_PARAMETERS__')")
begin = html.index("function leave()")
end = html.index("var Module =", begin)
html = html[:begin] + "function leave(){window.webkit.messageHandlers.restart.postMessage(0)}\n" + html[end:]
tag = '<script src="slipstream.js"'
assert html.count(tag) == 1
begin = html.index(tag)
end = html.index("</script>", begin) + len("</script>")
loader = """
Module.locateFile = function(name) {
    if (!name.endsWith('.wasm')) return name;
    const raw = atob('FLIGHT_WASM');
    const bytes = new Uint8Array(raw.length);
    for (let i=0; i<raw.length; i++) bytes[i]=raw.charCodeAt(i);
    return URL.createObjectURL(new Blob([bytes], {type:'application/wasm'}));
};
""".replace("FLIGHT_WASM", encode(flight/"slipstream.wasm"))
html = html[:begin] + "<script>" + loader + script.replace("</script", r"<\/script") + "\n</script>" + html[end:]
assert "<script src=" not in html and html.count("__FLIGHT_PARAMETERS__") == 1
(app / "flight.html").write_text(html)
