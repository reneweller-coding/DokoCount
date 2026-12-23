"""Makes the card pictures in assets/cards from public-domain scans of a Berlin-pattern deck (Joh. Mueller,
Schaffhausen, 1863-1873; Wikimedia Commons, see docs/CARD_SOURCES.md).

    python tools/make_cards.py [--src work/cards_src] [--sheet work/card_sheet.png]
    python tools/make_cards.py --four      (sheet: work/card_sheet_four.png)

With --four only the parts of the four-colour deck are made (assets/cards/four): Kreuz in green, Karo in orange. The
aces, tens and nines are whole pictures, the court cards only their index field, which the program lays over the
figure.

The court cards keep the old figures; their large corner pips give way to an index as on today's Altenburger
Doppelkopf cards (B, D, K, A over a small suit sign). The suit signs are drawn as clean shapes; aces, tens and nines are
set with them. Size 59 x 91 mm at 8 pixels per mm.
"""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = Path( __file__ ).resolve().parent.parent
W, H = 472, 728                     # 59 x 91 mm
PAPER = ( 247, 242, 229 )           # the card's paper
INK = ( 34, 30, 28 )                # black suits and the frame
RED = ( 196, 32, 38 )               # red suits
GREEN = ( 18, 108, 58 )             # Kreuz in the four-colour deck
ORANGE = ( 222, 112, 8 )            # Karo in the four-colour deck
SUITS = "CSHD"
RED_SUITS = "HD"
LETTERS = { "J": "B", "Q": "D", "K": "K", "A": "A", "T": "10", "9": "9" }
COLOURS = { "C": INK, "S": INK, "H": RED, "D": RED }  # the signs' colours; --four changes two of them
FONT = "C:/Windows/Fonts/georgiab.ttf"
RADIUS = 30


def frame_box( img: Image.Image ):
    """The inner rectangle of the printed frame line: scanning in from each side along a few lines, the first dark
    run after the paper."""
    g = np.asarray( img.convert( "L" ) ).astype( int )
    h, w = g.shape

    def first_dark( line, start, step ):
        paper = False
        i = start
        while 0 <= i < len( line ):
            v = line[ i ]
            if v > 175:
                paper = True
            elif paper and v < 120:
                return i
            i += step
        return None

    lefts = [ first_dark( g[ int( h * f ) ], 0, 1 ) for f in ( 0.3, 0.45, 0.6 ) ]
    rights = [ first_dark( g[ int( h * f ) ], w - 1, -1 ) for f in ( 0.3, 0.45, 0.6 ) ]
    tops = [ first_dark( g[ :, int( w * f ) ], 0, 1 ) for f in ( 0.35, 0.65 ) ]
    bottoms = [ first_dark( g[ :, int( w * f ) ], h - 1, -1 ) for f in ( 0.3, 0.7 ) ]
    pick = lambda xs, fn: fn( x for x in xs if x is not None )
    return pick( lefts, min ), pick( tops, min ), pick( rights, max ), pick( bottoms, max )


def paper_balance( img: Image.Image, box ):
    """Scales the colours so that the scan's paper becomes PAPER (the median of the bright pixels near the frame)."""
    a = np.asarray( img ).astype( float )
    x0, y0, x1, y1 = box
    strip = a[ y0 + 8 : y0 + 60, x0 + 8 : x1 - 8 ].reshape( -1, 3 )
    bright = strip[ strip.mean( axis=1 ) > 180 ]
    ref = np.median( bright, axis=0 ) if len( bright ) else np.array( [ 230, 225, 210 ] )
    a = np.clip( a * ( np.array( PAPER ) / ref ), 0, 255 )
    return Image.fromarray( a.astype( np.uint8 ) )


def pip_mask( img: Image.Image, suit: str, region ):
    """The largest connected blob of the suit's colour inside a region: the old corner sign, as a mask."""
    from collections import deque

    x0, y0, x1, y1 = region
    a = np.asarray( img.crop( region ) ).astype( int )
    r, g, b = a[ ..., 0 ], a[ ..., 1 ], a[ ..., 2 ]
    if suit in RED_SUITS:
        mx = np.maximum( np.maximum( r, g ), b )
        mn = np.minimum( np.minimum( r, g ), b )
        m = ( r == mx ) & ( mx > 90 ) & ( ( mx - mn ) > 0.35 * mx ) & ( g < 0.75 * r ) & ( b < 0.75 * r )
    else:
        m = ( r < 95 ) & ( g < 95 ) & ( b < 95 )
    h, w = m.shape
    seen = np.zeros_like( m )
    best = None
    for sy in range( h ):
        for sx in range( w ):
            if m[ sy, sx ] and not seen[ sy, sx ]:
                q = deque( [ ( sy, sx ) ] )
                seen[ sy, sx ] = True
                pts = []
                while q:
                    y, x = q.popleft()
                    pts.append( ( y, x ) )
                    for dy, dx in ( ( 1, 0 ), ( -1, 0 ), ( 0, 1 ), ( 0, -1 ) ):
                        ny, nx = y + dy, x + dx
                        if 0 <= ny < h and 0 <= nx < w and m[ ny, nx ] and not seen[ ny, nx ]:
                            seen[ ny, nx ] = True
                            q.append( ( ny, nx ) )
                if best is None or len( pts ) > len( best ):
                    best = pts
    out = np.zeros( ( h, w ), np.uint8 )
    for y, x in best or []:
        out[ y, x ] = 255
    return Image.fromarray( out )


def vector_pip( suit: str, size: int = 600 ) -> Image.Image:
    """A suit sign drawn as a clean shape (an alpha mask, size x size): heart and spade from the heart curve, club
    from three circles, diamond with gently curved sides."""
    import math

    img = Image.new( "L", ( size, size ), 0 )
    d = ImageDraw.Draw( img )
    s = size

    def heart( top_down: bool, height: float ):
        pts = []
        for i in range( 400 ):
            t = 2 * math.pi * i / 400
            x = 16 * math.sin( t ) ** 3
            y = 13 * math.cos( t ) - 5 * math.cos( 2 * t ) - 2 * math.cos( 3 * t ) - math.cos( 4 * t )
            px = 0.5 + x / 34.0
            py = ( 12.5 - y ) / 30.0 * height  # point at the bottom
            if top_down:
                py = height - py
            pts.append( ( px * s, py * s ) )
        return pts

    if suit == "H":
        d.polygon( heart( False, 0.98 ), fill=255 )
    elif suit == "S":
        d.polygon( heart( True, 0.80 ), fill=255 )
        d.polygon( [ ( 0.5 * s, 0.55 * s ), ( 0.62 * s, 1.0 * s ), ( 0.38 * s, 1.0 * s ) ], fill=255 )
    elif suit == "C":
        r = 0.205 * s
        for cx, cy in ( ( 0.5, 0.23 ), ( 0.27, 0.53 ), ( 0.73, 0.53 ) ):
            d.ellipse( ( cx * s - r, cy * s - r, cx * s + r, cy * s + r ), fill=255 )
        d.polygon( [ ( 0.5 * s, 0.3 * s ), ( 0.35 * s, 0.55 * s ), ( 0.5 * s, 0.62 * s ), ( 0.65 * s, 0.55 * s ) ], fill=255 )
        d.polygon( [ ( 0.5 * s, 0.5 * s ), ( 0.63 * s, 1.0 * s ), ( 0.37 * s, 1.0 * s ) ], fill=255 )
    else:
        pts = []
        corners = [ ( 0.5, 0.0 ), ( 0.86, 0.5 ), ( 0.5, 1.0 ), ( 0.14, 0.5 ) ]
        for k in range( 4 ):
            ( ax, ay ), ( bx, by ) = corners[ k ], corners[ ( k + 1 ) % 4 ]
            mx, my = ( ax + bx ) / 2, ( ay + by ) / 2
            cx, cy = mx + ( 0.5 - mx ) * 0.18, my + ( 0.5 - my ) * 0.18  # the side bends inwards
            for i in range( 60 ):
                t = i / 60
                x = ( 1 - t ) ** 2 * ax + 2 * ( 1 - t ) * t * cx + t * t * bx
                y = ( 1 - t ) ** 2 * ay + 2 * ( 1 - t ) * t * cy + t * t * by
                pts.append( ( x * s, y * s ) )
        d.polygon( pts, fill=255 )
    return img.crop( img.getbbox() )


def colour_pip( sprite: Image.Image, suit: str, height: int, flip: bool = False ) -> Image.Image:
    """The pip in its colour at a height, as RGBA."""
    w = max( 1, round( sprite.width * height / sprite.height ) )
    alpha = sprite.resize( ( w, height ), Image.LANCZOS )
    if flip:
        alpha = alpha.rotate( 180 )
    pip = Image.new( "RGBA", alpha.size, COLOURS[ suit ] )
    pip.putalpha( alpha )
    return pip


def blank_card() -> Image.Image:
    """Paper with rounded corners and a frame line."""
    card = Image.new( "RGBA", ( W, H ), ( 0, 0, 0, 0 ) )
    d = ImageDraw.Draw( card )
    d.rounded_rectangle( ( 0, 0, W - 1, H - 1 ), RADIUS, fill=PAPER + ( 255, ), outline=( 120, 112, 100, 255 ), width=2 )
    return card


def draw_index( card: Image.Image, label: str, suit: str, pip: Image.Image ):
    """The corner index, top left and turned bottom right: the letter over a small suit sign."""
    font = ImageFont.truetype( FONT, 58 if len( label ) == 1 else 50 )
    colour = COLOURS[ suit ]
    corner = Image.new( "RGBA", ( 84, 150 ), ( 0, 0, 0, 0 ) )
    d = ImageDraw.Draw( corner )
    tw = d.textlength( label, font=font )
    d.text( ( ( 84 - tw ) / 2, 2 ), label, font=font, fill=colour )
    small = colour_pip( pip, suit, 44 )
    corner.alpha_composite( small, ( ( 84 - small.width ) // 2, 74 ) )
    card.alpha_composite( corner, ( 14, 18 ) )
    card.alpha_composite( corner.rotate( 180 ), ( W - 14 - 84, H - 18 - 150 ) )


def court_card( scan: Image.Image, suit: str, rank: str, sprite: Image.Image ) -> Image.Image:
    """A court card: the old figure inside its frame, the corner sign replaced by the index."""
    box = frame_box( scan )
    img = paper_balance( scan.convert( "RGB" ), box )
    x0, y0, x1, y1 = box
    inner = img.crop( ( x0 + 5, y0 + 5, x1 - 4, y1 - 4 ) )
    # Cover the old corner signs (top left, bottom right) with paper.
    iw, ih = inner.size
    for region, flip in ( ( ( 0, 0, int( iw * 0.42 ), int( ih * 0.24 ) ), False ),
                          ( ( int( iw * 0.58 ), int( ih * 0.76 ), iw, ih ), True ) ):
        m = pip_mask( inner, suit, region ).filter( ImageFilter.MaxFilter( 13 ) )
        patch = Image.new( "RGB", m.size, PAPER )
        piece = inner.crop( region )
        piece.paste( patch, ( 0, 0 ), m )
        inner.paste( piece, region[ :2 ] )
    card = blank_card()
    # The frame inset on the new card leaves a margin for the index column.
    fx0, fy0, fx1, fy1 = 26, 26, W - 26, H - 26
    fitted = inner.resize( ( fx1 - fx0, fy1 - fy0 ), Image.LANCZOS )
    mask = Image.new( "L", fitted.size, 0 )
    ImageDraw.Draw( mask ).rounded_rectangle( ( 0, 0, fitted.width - 1, fitted.height - 1 ), 18, fill=255 )
    card.paste( fitted, ( fx0, fy0 ), mask )
    ImageDraw.Draw( card ).rounded_rectangle( ( fx0, fy0, fx1, fy1 ), 18, outline=INK + ( 255, ), width=2 )
    # A paper field under the index so it reads clearly over the figure.
    field = Image.new( "RGBA", ( 92, 158 ), PAPER + ( 235, ) )
    fm = Image.new( "L", field.size, 0 )
    ImageDraw.Draw( fm ).rounded_rectangle( ( 0, 0, 91, 157 ), 16, fill=235 )
    field.putalpha( fm )
    card.alpha_composite( field, ( 10, 14 ) )
    card.alpha_composite( field.rotate( 180 ), ( W - 10 - 92, H - 14 - 158 ) )
    draw_index( card, LETTERS[ rank ], suit, sprite )
    return card


def pip_card( suit: str, rank: str, sprite: Image.Image ) -> Image.Image:
    """Ace, ten or nine: pips in the classic places."""
    card = blank_card()
    ImageDraw.Draw( card ).rounded_rectangle( ( 26, 26, W - 26, H - 26 ), 18, outline=INK + ( 255, ), width=2 )
    if rank == "A":
        big = colour_pip( sprite, suit, 260 )
        card.alpha_composite( big, ( ( W - big.width ) // 2, ( H - big.height ) // 2 ) )
    else:
        size = 92
        cols = ( 0.33, 0.67 )
        rows = ( 0.2, 0.4, 0.6, 0.8 )
        places = [ ( c, r ) for c in cols for r in rows ]
        places += [ ( 0.5, 0.3 ), ( 0.5, 0.7 ) ] if rank == "T" else [ ( 0.5, 0.5 ) ]
        for cx, cy in places:
            pip = colour_pip( sprite, suit, size, flip=cy > 0.5 )
            card.alpha_composite( pip, ( int( W * cx - pip.width / 2 ), int( H * cy - pip.height / 2 ) ) )
    draw_index( card, LETTERS[ rank ], suit, sprite )
    return card


def index_field( suit: str, rank: str, sprite: Image.Image ) -> Image.Image:
    """The index field of a court card alone, 92 x 158, to lie at (10, 14) and turned at the other corner."""
    card = Image.new( "RGBA", ( W, H ), ( 0, 0, 0, 0 ) )
    ImageDraw.Draw( card ).rounded_rectangle( ( 10, 14, 101, 171 ), 16, fill=PAPER + ( 255, ) )
    draw_index( card, LETTERS[ rank ], suit, sprite )
    return card.crop( ( 10, 14, 102, 172 ) )


def make_four( sheet_path: str ):
    """The parts of the four-colour deck, and a sheet that lays them over the deck as the program does."""
    COLOURS.update( C=GREEN, D=ORANGE )
    cards = ROOT / "assets" / "cards"
    out = cards / "four"
    out.mkdir( parents=True, exist_ok=True )
    gap = 16
    sheet = Image.new( "RGB", ( 6 * ( W + gap ) + gap, 4 * ( H + gap ) + gap ), ( 22, 92, 58 ) )
    for row, suit in enumerate( SUITS ):
        sprite = vector_pip( suit )
        for col, rank in enumerate( "ATKQJ9" ):
            name = suit + rank
            card = Image.open( cards / f"{name}.png" ).convert( "RGBA" )
            if suit in "CD":
                part = index_field( suit, rank, sprite ) if rank in "JQK" else pip_card( suit, rank, sprite )
                part.save( out / f"{name}.png", optimize=True )
                if rank in "JQK":
                    card.alpha_composite( part, ( 10, 14 ) )
                    card.alpha_composite( part.rotate( 180 ), ( W - 10 - 92, H - 14 - 158 ) )
                else:
                    card = part
            sheet.paste( card, ( gap + col * ( W + gap ), gap + row * ( H + gap ) ), card )
    sheet.resize( ( sheet.width // 3, sheet.height // 3 ), Image.LANCZOS ).save( sheet_path )
    print( f"12 parts in {out}, sheet {sheet_path}" )


def back_card( scan: Image.Image ) -> Image.Image:
    """The back: the scan's pattern inside the card's corners."""
    box = frame_box( scan ) if False else None
    g = np.asarray( scan.convert( "L" ) )
    ys, xs = np.where( g < 200 )
    pattern = scan.convert( "RGB" ).crop( ( xs.min() + 20, ys.min() + 20, xs.max() - 20, ys.max() - 20 ) )
    card = blank_card()
    fitted = pattern.resize( ( W - 36, H - 36 ), Image.LANCZOS )
    mask = Image.new( "L", fitted.size, 0 )
    ImageDraw.Draw( mask ).rounded_rectangle( ( 0, 0, fitted.width - 1, fitted.height - 1 ), 22, fill=255 )
    card.paste( fitted, ( 18, 18 ), mask )
    return card


def main():
    parser = argparse.ArgumentParser( description=__doc__.splitlines()[ 0 ] )
    parser.add_argument( "--src", default=str( ROOT / "work" / "cards_src" ) )
    parser.add_argument( "--sheet", default=str( ROOT / "work" / "card_sheet.png" ) )
    parser.add_argument( "--four", action="store_true", help="only the parts of the four-colour deck" )
    options = parser.parse_args()
    if options.four:
        make_four( str( ROOT / "work" / "card_sheet_four.png" ) )
        return
    src = Path( options.src )
    out = ROOT / "assets" / "cards"
    out.mkdir( parents=True, exist_ok=True )

    sprites = { suit: vector_pip( suit ) for suit in SUITS }

    cards = {}
    for suit in SUITS:
        for rank in "JQK":
            cards[ suit + rank ] = court_card( Image.open( src / f"{suit}{rank}.png" ), suit, rank, sprites[ suit ] )
        for rank in "AT9":
            cards[ suit + rank ] = pip_card( suit, rank, sprites[ suit ] )
    cards[ "back" ] = back_card( Image.open( src / "back.png" ) )
    for name, card in cards.items():
        card.save( out / f"{name}.png", optimize=True )

    # The sheet for the approval: four rows of the suits, A 10 K D B 9, and the back.
    gap = 16
    order = "AT" + "KQJ" + "9"
    sheet = Image.new( "RGB", ( 7 * ( W + gap ) + gap, 4 * ( H + gap ) + gap ), ( 22, 92, 58 ) )
    for row, suit in enumerate( SUITS ):
        for col, rank in enumerate( order ):
            sheet.paste( cards[ suit + rank ], ( gap + col * ( W + gap ), gap + row * ( H + gap ) ), cards[ suit + rank ] )
    sheet.paste( cards[ "back" ], ( gap + 6 * ( W + gap ), gap ), cards[ "back" ] )
    sheet.save( options.sheet )
    sheet.resize( ( sheet.width // 2, sheet.height // 2 ), Image.LANCZOS ).save(
        str( Path( options.sheet ).with_suffix( "" ) ) + "_small.jpg", quality=88 )
    print( f"{len( cards )} pictures in {out}, sheet {options.sheet}" )


if __name__ == "__main__":
    main()
