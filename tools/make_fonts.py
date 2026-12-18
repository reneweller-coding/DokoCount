"""Makes the static fonts of assets/fonts from the files of Google Fonts (github.com/google/fonts, ofl/).

raylib reads TrueType through stb_truetype, which cannot pick an instance of a variable font. Fraunces exists only
as a variable font there, so this script cuts the static instance the titles use: weight 600 (SemiBold), optical size
72, SOFT 0, WONK 0, and keeps only the characters the app loads (Latin-1 and a few signs of German typography).
Barlow Regular, Medium and SemiBold are static already and are copied as they are.

Usage (needs fontTools: pip install fonttools):

    python tools/make_fonts.py <folder with the downloaded files>

The folder holds "Fraunces[SOFT,WONK,opsz,wght].ttf", Barlow-Regular.ttf, Barlow-Medium.ttf, Barlow-SemiBold.ttf and
the two OFL texts as OFL-Fraunces.txt and OFL-Barlow.txt. The results are checked in; the build does not need this.
"""
import shutil
import sys
from pathlib import Path

from fontTools.subset import Options, Subsetter
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "fonts"

# The characters Ui::load() asks for: Latin-1 and the dashes, quotes, ellipsis, middle dot, times, non-breaking hyphen.
CHARS = list(range(32, 256)) + [0x2011, 0x2013, 0x2014, 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2026,
                                 0x00B7, 0x00D7, 0x2212]


def main() -> None:
    src = Path(sys.argv[1])
    font = TTFont(src / "Fraunces[SOFT,WONK,opsz,wght].ttf")
    static = instancer.instantiateVariableFont(font, {"wght": 600, "opsz": 72, "SOFT": 0, "WONK": 0},
                                               updateFontNames=True)
    options = Options()
    options.layout_features = ["kern", "liga", "lnum"]
    options.name_IDs = ["*"]
    subsetter = Subsetter(options)
    subsetter.populate(unicodes=CHARS)
    subsetter.subset(static)
    static.save(OUT / "Fraunces-SemiBold.ttf")
    shutil.copy(src / "OFL-Fraunces.txt", OUT / "Fraunces-OFL.txt")
    for weight in ("Regular", "Medium", "SemiBold"):
        shutil.copy(src / f"Barlow-{weight}.ttf", OUT / f"Barlow-{weight}.ttf")
    print("fonts written to", OUT)


if __name__ == "__main__":
    main()
