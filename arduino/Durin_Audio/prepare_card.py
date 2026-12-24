"""Convert the two existing console effects to a new, flat SD-card archive."""
import base64
from pathlib import Path
import re
import subprocess
import sys
import zipfile

demo = Path(__file__).resolve().parents[2] / "bench/Durin-Light-Sound.html"
match = re.search(r"atob\(kind==='grind'\?'([^']+)':'([^']+)'\)", demo.read_text())
if not match:
    sys.exit("Expected the original demo's two PCM clips")
files = {}
for name, encoded in zip(("GRIND.MP3", "SETTLE.MP3"), match.groups()):
    pcm = base64.b64decode(encoded, validate=True)
    if not pcm or len(pcm) % 2:
        sys.exit("Invalid source clip")
    files[name] = subprocess.run([
        "ffmpeg", "-v", "error", "-f", "s16le", "-ar", "22050", "-ac", "1",
        "-i", "pipe:0", "-c:a", "libmp3lame", "-b:a", "96k", "-id3v2_version",
        "0", "-write_xing", "0", "-f", "mp3", "pipe:1"
    ], input=pcm, stdout=subprocess.PIPE, check=True).stdout
with zipfile.ZipFile(sys.argv[1] if len(sys.argv)>1 else "Durin-Audio.zip", "x") as output:
    for name, content in files.items():
        output.writestr(name, content)
