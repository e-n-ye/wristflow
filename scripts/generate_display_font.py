"""Build the WristFlow Display Bold digit subset used by the UI-8 watch faces.

UI-1 (12/04) selected Noto Sans SC Bold 700 for the large watch face time.
The source is the pinned Google Fonts variable TTF recorded in
docs/UI-DESIGN.md (SHA-256 below). This script instantiates weight 700,
keeps only the time glyphs and renames the family so the subset is not
confused with the original font (SIL OFL 1.1, see ui/xml/fonts/OFL.txt).

Usage: python scripts/generate_display_font.py <NotoSansSC[wght].ttf>
"""
from pathlib import Path
import hashlib
import sys

import fontTools
from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / "ui/xml/fonts/WristFlowDisplay-Bold.ttf"
SOURCE_SHA256 = "a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da"
FAMILY = "WristFlow Display"
# Digits, colon and hyphen ("--" for an unknown time).
CODEPOINTS = [ord(c) for c in "0123456789:-"]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    source = Path(sys.argv[1])
    digest = hashlib.sha256(source.read_bytes()).hexdigest()
    if digest != SOURCE_SHA256:
        sys.exit(f"unexpected source SHA-256 {digest}")
    font = TTFont(source)
    instantiateVariableFont(font, {"wght": 700}, inplace=True)
    options = subset.Options()
    options.name_IDs = [0, 1, 2, 3, 4, 5, 6, 13, 14]
    options.layout_features = []
    worker = subset.Subsetter(options=options)
    worker.populate(unicodes=CODEPOINTS)
    worker.subset(font)
    names = {1: FAMILY, 2: "Bold", 3: FAMILY + " Bold subset", 4: FAMILY + " Bold",
             6: FAMILY.replace(" ", "") + "-Bold"}
    for record in font["name"].names:
        if record.nameID in names:
            record.string = names[record.nameID].encode(record.getEncoding())
    font.save(TARGET)
    print(f"fontTools {fontTools.version}; {TARGET.relative_to(ROOT)}: {TARGET.stat().st_size} bytes")


if __name__ == "__main__":
    main()
