"""Package the editable R4.6 browser draft using the original project's assets."""
from pathlib import Path
root = Path(__file__).resolve().parent
old = (root.parent / 'Durin-Light-Sound.html').read_text()
def section(start, end):
    i = old.index(start)
    return old[i:old.index(end, i)]
art = section('<svg viewBox', '</svg>') + '</svg>'
art = art.replace('<defs>', '''<defs>
<path id="inscription" d="M235 217 A165 165 0 0 1 565 217"/>''')
art = art.replace('<g id="rim"', '''<text class="runes"><textPath href="#inscription" startOffset="50%">ᛞ ᚢ ᚱ ᛁ ᚾ  ✧  ᛗ ᛖ ᛚ ᛚ ᛟ ᚾ  ✧  ᛞ ᚢ ᚱ ᛁ ᚾ</textPath></text><g id="rim"''')
art = art.replace('WEST-GATE','WEST GATE').replace('ESTIMATE','ANGLE')
html = (root/'panel.html').read_text().replace('<!--ART-->', art)
html = html.replace('/*WLED*/', (root/'wled.js').read_text())
html = html.replace('/*AUDIO*/', section('function silence()', "$('mute').onclick"))
(root.parent/'Durin-R4-Console.html').write_text(html)
