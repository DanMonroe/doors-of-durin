"""Build an offline HTML replay. Only a C++17 compiler and Python are needed."""
import json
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
output = root / "Durin-Preview.html"
output.write_text(html)
print(output)
