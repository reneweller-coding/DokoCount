"""Draws the app's icon: two fanned cards (a Kreuz card behind, the Herz-Zehn in front) on the table's green.

    python tools/make_icon.py

Writes assets/icon.png (256 px, the window icon on Windows and Linux), android/res/mipmap-*/ic_launcher.png and
src/app/DokoCount.ico (embedded into the Windows program by src/app/DokoCount.rc). Everything is drawn here; no
picture from elsewhere.
"""
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path( __file__ ).resolve().parent.parent
SIZE = 1024

GREEN = ( 27, 94, 62, 255 )
GREEN_DARK = ( 16, 64, 42, 255 )
PAPER = ( 247, 241, 228, 255 )
EDGE = ( 120, 104, 80, 255 )
RED = ( 196, 32, 40, 255 )
BLACK = ( 28, 28, 28, 255 )
GOLD = ( 226, 182, 82, 255 )


def heart( d, cx, cy, s, fill ):
    """A heart of width about 2s around (cx, cy)."""
    r = s * 0.52
    d.ellipse( [ cx - s, cy - s * 0.75, cx - s + 2 * r, cy - s * 0.75 + 2 * r ], fill=fill )
    d.ellipse( [ cx + s - 2 * r, cy - s * 0.75, cx + s, cy - s * 0.75 + 2 * r ], fill=fill )
    d.polygon( [ ( cx - s * 0.98, cy - s * 0.15 ), ( cx + s * 0.98, cy - s * 0.15 ), ( cx, cy + s * 1.05 ) ], fill=fill )


def club( d, cx, cy, s, fill ):
    """A Kreuz of width about 2s around (cx, cy)."""
    r = s * 0.5
    for ox, oy in ( ( 0, -0.5 ), ( -0.52, 0.18 ), ( 0.52, 0.18 ) ):
        x, y = cx + ox * s, cy + oy * s
        d.ellipse( [ x - r, y - r, x + r, y + r ], fill=fill )
    d.polygon( [ ( cx - s * 0.12, cy - s * 0.2 ), ( cx + s * 0.12, cy - s * 0.2 ), ( cx + s * 0.38, cy + s * 1.0 ),
                 ( cx - s * 0.38, cy + s * 1.0 ) ], fill=fill )


def card( angle, draw_face ):
    """One card on a transparent layer, turned by angle degrees around the bottom centre."""
    layer = Image.new( "RGBA", ( SIZE, SIZE ), ( 0, 0, 0, 0 ) )
    d = ImageDraw.Draw( layer )
    w, h = 420, 600
    x0, y0 = ( SIZE - w ) // 2, 170
    d.rounded_rectangle( [ x0 + 10, y0 + 14, x0 + w + 10, y0 + h + 14 ], 46, fill=( 0, 0, 0, 90 ) )
    d.rounded_rectangle( [ x0, y0, x0 + w, y0 + h ], 46, fill=PAPER, outline=EDGE, width=6 )
    draw_face( d, x0, y0, w, h )
    return layer.rotate( angle, resample=Image.BICUBIC, center=( SIZE // 2, y0 + h + 60 ) )


def main():
    font = ImageFont.truetype( str( ROOT / "assets" / "fonts" / "Barlow-Regular.ttf" ), 120 )

    def back_face( d, x0, y0, w, h ):
        club( d, x0 + w / 2, y0 + h / 2 - 30, 120, BLACK )

    def front_face( d, x0, y0, w, h ):
        d.text( ( x0 + 34, y0 + 18 ), "10", font=font, fill=RED )
        heart( d, x0 + w / 2 + 20, y0 + h / 2 + 40, 140, RED )

    img = Image.new( "RGBA", ( SIZE, SIZE ), ( 0, 0, 0, 0 ) )
    d = ImageDraw.Draw( img )
    d.rounded_rectangle( [ 0, 0, SIZE - 1, SIZE - 1 ], 200, fill=GREEN_DARK )
    d.rounded_rectangle( [ 36, 36, SIZE - 37, SIZE - 37 ], 170, fill=GREEN )
    img.alpha_composite( card( 16, back_face ), ( -40, 0 ) )
    img.alpha_composite( card( -10, front_face ), ( 50, 10 ) )
    # A gold counter: the app counts Augen.
    cx, cy, r = 800, 820, 118
    d = ImageDraw.Draw( img )
    d.ellipse( [ cx - r, cy - r, cx + r, cy + r ], fill=GOLD, outline=GREEN_DARK, width=14 )
    d.rectangle( [ cx - 62, cy - 14, cx + 62, cy + 14 ], fill=GREEN_DARK )
    d.rectangle( [ cx - 14, cy - 62, cx + 14, cy + 62 ], fill=GREEN_DARK )

    img.resize( ( 256, 256 ), Image.LANCZOS ).save( ROOT / "assets" / "icon.png" )
    for name, px in ( ( "mdpi", 48 ), ( "hdpi", 72 ), ( "xhdpi", 96 ), ( "xxhdpi", 144 ), ( "xxxhdpi", 192 ) ):
        folder = ROOT / "android" / "res" / f"mipmap-{name}"
        folder.mkdir( parents=True, exist_ok=True )
        img.resize( ( px, px ), Image.LANCZOS ).save( folder / "ic_launcher.png" )
    work = ROOT / "work" / "icon"
    work.mkdir( parents=True, exist_ok=True )
    img.save( ROOT / "src" / "app" / "DokoCount.ico", sizes=[ ( 16, 16 ), ( 24, 24 ), ( 32, 32 ), ( 48, 48 ), ( 64, 64 ), ( 128, 128 ),
                                               ( 256, 256 ) ] )
    img.resize( ( 512, 512 ), Image.LANCZOS ).save( work / "preview.png" )
    print( "icon written" )


if __name__ == "__main__":
    main()
