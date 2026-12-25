"""Build an offline HTML replay. Only a C++17 compiler and Python are needed."""
import json
import xml.etree.ElementTree as ET
from xml.sax.saxutils import quoteattr
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent
frames = {}
parts = {}
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "frames"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    root / "frames.cpp", "-o", exe], check=True)
    with subprocess.Popen([exe], stdout=subprocess.PIPE, text=True) as proc:
        for line in proc.stdout:
            step, state, tab, svg = line.strip().split(" ", 3)
            assert svg.startswith("<svg ") and svg.endswith("</svg>")
            # Share repeated SVG elements, especially the fixed arch.
            frames[f"{step}/{state}/{tab}"] = [
                parts.setdefault(part, len(parts)) for part in svg.split("><")]
        if proc.wait():
            raise RuntimeError("Frame generation failed")
assert len(frames) == 61 * 7 * 4 + 256 * 4 + 8
html = (root / "template.html").read_text()
html = html.replace("/*PARTS*/", json.dumps(list(parts), separators=(',', ':')))
html = html.replace("/*FRAMES*/", json.dumps(frames, separators=(',', ':')))
html = html.replace("/*SETTINGS*/", (root / "settings.js").read_text())
html = html.replace("/*WORKSHOP*/", (root / "workshop.js").read_text())
html = html.replace("/*HEALTH*/", (root / "health.js").read_text())
html = html.replace("<!--CITY-->", (root / "city.html").read_text())
html = html.replace("/*ACTIVITIES*/", (root / "activities.js").read_text())
html = html.replace("/*READINESS*/", (root / "readiness.js").read_text())
html = html.replace("/*PREFERENCES*/", (root / "preferences.js").read_text())
# Keep only the original Illustrator path geometry. No scripts or external assets.
art = ET.parse(root.parents[2] / 'gates-fiverr/gate-of-moria-high-res_black.svg')
paths = art.findall('.//{*}path')
if len(paths) != 111 or art.getroot().get('viewBox') != '0 0 1000 1000':
    raise ValueError('Review exterior artwork groups before rebuilding')
def geometry(start, end):
    return ''.join('<path d=' + quoteattr(p.attrib['d']) + '/>' for p in paths[start:end])
exterior = (root / 'exterior.html').read_text()
for label, start, end in [('STONE', 0, 3), ('EMBLEMS', 3, 13), ('LETTERS', 13, 111)]:
    exterior = exterior.replace('<!--' + label + '-->', geometry(start, end))
html = html.replace('<!--EXTERIOR-->', exterior)
html = html.replace('/*GATEJS*/', (root / 'exterior.js').read_text())
html = html.replace("<!--LEDMAP-->", (root / "led-map.html").read_text())
if (root / 'door-reference.local.jpg').is_file():
    html = html.replace('<!--MAP_PHOTO-->', '<img id="mapPhoto" hidden alt="Installed doors" src="door-reference.local.jpg">')
html = html.replace("/*EFFECT_DESIGNER*/", (root / "designer.js").read_text())
html = html.replace("/*MAP_CHASE*/", (root / "map-chase.js").read_text())
output = root / "Durin-Preview.html"
output.write_text(html)
print(output)
