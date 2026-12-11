"""Composes DokoCount's title art from one raw picture (tools/title/title_raw.jpg, painted locally with FLUX.2-dev, see
docs/CREDITS.txt): the logo, the Steam library formats, the GitHub and itch.io pictures and the pictures the app shows.

    python tools/make_title.py

Outputs (all written again at each run):
    G:/Tools/Games/_SteamArt/raw/DokoCount_capsule.jpg and _hero.jpg: crops for the shared Steam pipeline; the four
                 Steam pictures (capsule, wide, hero, logo, icon) then come from `python make_steam_art.py compose
                 DokoCount` in G:/Tools/Games/_SteamArt (output: _SteamArt/DokoCount/)
    art/github/  social.png (1280 x 640)
    art/itch/    cover.png (630 x 500)
    assets/title/  title_art.jpg (the picture in the app), logo.png (the logo over it)
The raw picture is 1920 x 1088: the scene lies in its left half, the right half is calm felt where the logo goes.
Only Pillow is needed. The font is Barlow (assets/fonts, SIL OFL 1.1).
"""
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / "tools" / "title" / "title_raw.jpg"
FONT = ROOT / "assets" / "fonts" / "Barlow-Regular.ttf"

CREAM = (246, 238, 220)
GOLD_TOP = (255, 228, 142)
GOLD_BOT = (214, 154, 54)
OUTLINE = (38, 20, 10)


def logo(width=1280, sub=None):
    """The name as a transparent picture: "Doko" in cream, "Count" in gold, a dark outline and a soft shadow.
    Barlow comes in the Regular weight only here, so the strokes are thickened with a stroke of the fill's colour.
    @param width the picture's width
    @param sub a small line below the name, or None
    @return an RGBA image"""
    scale = 2  # drawn at twice the size, then reduced
    size = 330 * scale
    font = ImageFont.truetype(str(FONT), size)
    fat = 9 * scale
    left, right = "Doko", "Count"
    wl = font.getlength(left)
    wr = font.getlength(right)
    gap = 6 * scale
    pad = 60 * scale
    total = wl + gap + wr
    w = int(total) + 2 * pad
    h = int(size * 1.3) + 2 * pad + (90 * scale if sub else 0)
    base = (pad, pad - int(size * 0.12))

    def layer():
        mask = Image.new("L", (w, h), 0)
        d = ImageDraw.Draw(mask)
        d.text(base, left, font=font, fill=255, stroke_width=fat, stroke_fill=255)
        d.text((base[0] + wl + gap, base[1]), right, font=font, fill=255, stroke_width=fat, stroke_fill=255)
        return mask

    mask = layer()
    outline = mask.filter(ImageFilter.MaxFilter(18 * scale + 1))
    shadow = outline.filter(ImageFilter.GaussianBlur(14 * scale))
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    out.paste(Image.new("RGBA", (w, h), (0, 0, 0, 200)), (14 * scale // 2, 20 * scale // 2), shadow)
    out.paste(Image.new("RGBA", (w, h), OUTLINE + (255,)), (0, 0), outline)
    # The fill: cream for the first word, a vertical gold gradient for the second.
    grad = Image.new("RGBA", (w, h))
    gd = ImageDraw.Draw(grad)
    top, bot = pad, pad + int(size * 0.9)
    for y in range(h):
        t = min(1.0, max(0.0, (y - top) / (bot - top)))
        c = tuple(int(GOLD_TOP[i] + (GOLD_BOT[i] - GOLD_TOP[i]) * t) for i in range(3))
        gd.line([(0, y), (w, y)], fill=c + (255,))
    cream = Image.new("RGBA", (w, h), CREAM + (255,))
    split = int(base[0] + wl + gap * 0.5)
    fill = Image.new("RGBA", (w, h))
    fill.paste(cream.crop((0, 0, split, h)), (0, 0))
    fill.paste(grad.crop((split, 0, w, h)), (split, 0))
    out.paste(fill, (0, 0), mask)
    if sub:
        sf = ImageFont.truetype(str(FONT), 62 * scale)
        d = ImageDraw.Draw(out)
        sw = sf.getlength(sub) + 4 * len(sub) * scale
        x = (w - sw) / 2
        y = h - pad - 62 * scale
        for ch in sub:
            d.text((x, y), ch, font=sf, fill=CREAM + (255,), stroke_width=2 * scale, stroke_fill=OUTLINE + (255,))
            x += sf.getlength(ch) + 4 * scale
    out = out.crop(out.getbbox())
    ratio = width / out.width
    return out.resize((width, round(out.height * ratio)), Image.LANCZOS)


def crop(img, box, size):
    """A box of the raw picture (in raw pixels) scaled to a size."""
    return img.crop(box).resize(size, Image.LANCZOS)


def put_logo(canvas, lg, centre, width):
    """Lays the logo on a picture with its middle at a point."""
    lg = lg.resize((width, round(lg.height * width / lg.width)), Image.LANCZOS)
    canvas.alpha_composite(lg, (round(centre[0] - lg.width / 2), round(centre[1] - lg.height / 2)))


def darken_right(canvas, start, strength=0.45):
    """A soft darkening from a fraction of the width to the right edge, so that the logo stands out."""
    w, h = canvas.size
    mask = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(mask)
    x0 = int(w * start)
    for x in range(x0, w):
        d.line([(x, 0), (x, h)], fill=int(255 * strength * (x - x0) / max(1, w - x0)))
    canvas.paste(Image.new("RGB", (w, h), (0, 0, 0)), (0, 0), mask)


PROMPT = (
    "Cozy cinematic still life of a card evening: a dark wooden table with green felt, a fan of playing cards with "
    "ornate old-fashioned court cards, small face-down cards with a dark red patterned back and a few cards lying "
    "around, a paper score pad with a pencil and handwritten tally marks, two glasses of amber drink, warm lamp light "
    "from the upper left casting soft golden glow, deep shadows, shallow depth of field, rich warm colours, the right "
    "half of the image is calm empty dark green felt and shadowed wood with plenty of empty space, no people, no text, "
    "no letters, photorealistic, high detail")
"""FLUX.2-dev, 1920 x 1088, 28 steps, guidance 4.0, seeds 1 to 8; seed 7 is tools/title/title_raw.jpg."""

STEAM_ART = Path("G:/Tools/Games/_SteamArt")


CARDS = ROOT / "assets" / "cards"
# A Doppelkopf hand fanned out (the game's own Berlin-pattern cards): both Kreuz-Damen, Pik-Dame, Herz-Zehn, Karo-Ass,
# and the Buben; after them a few face-down cards. Positions are on the raw picture (1920 x 1088).
HAND = ["DJ", "CJ", "SJ", "DA", "HT", "SQ", "CQ", "CQ"]
FAN_PIVOT = (960, 1150)   # the point the cards turn about (below the picture's edge)
FAN_RADIUS = 540          # from the pivot to a card's middle
FAN_FROM, FAN_TO = -33.0, 24.0   # degrees, left to right
CARD_W = 215
BACKS = [((830, 330), 12, 190), ((1170, 360), -17, 190), ((1150, 330), 8, 190)]


def lit(card, centre, size):
    """A card picture as the lamp (upper left, warm) would light it: warmer and brighter towards the lamp, a little
    darker and more orange overall, so that it sits in the painted scene."""
    w, h = size
    c = card.resize((w, round(w * card.height / card.width)), Image.LANCZOS).convert("RGBA")
    r, g, b, a = c.split()
    dist = ((centre[0] - 100) ** 2 + (centre[1] - 50) ** 2) ** 0.5
    k = max(0.8, min(1.3, 1.5 - dist / 1400.0))
    tint = (1.0 * k, 0.9 * k, 0.74 * k)
    chans = [ch.point(lambda v, t=t: min(255, int(v * t))) for ch, t in zip((r, g, b), tint)]
    return Image.merge("RGBA", (*chans, a))


def lay(canvas, card, centre, angle, width, squash=0.84):
    """Lays a card on the picture: lit, a little squashed (the view is from an angle), turned, with a soft shadow."""
    c = lit(card, centre, (width, 0))
    c = c.resize((c.width, round(c.height * squash)), Image.LANCZOS).rotate(-angle, Image.BICUBIC, expand=True)
    shadow = Image.new("RGBA", c.size, (0, 0, 0, 0))
    shadow.putalpha(c.getchannel("A").point(lambda v: int(v * 0.65)))
    shadow = shadow.filter(ImageFilter.GaussianBlur(7))
    x, y = round(centre[0] - c.width / 2), round(centre[1] - c.height / 2)
    canvas.alpha_composite(shadow, (x + 9, y + 12))
    canvas.alpha_composite(c, (x, y))


def with_cards(raw):
    """The painting (without cards) with the game's own cards laid on it."""
    import math
    canvas = raw.convert("RGBA")
    back = Image.open(CARDS / "back.png")
    for centre, angle, w in BACKS:
        lay(canvas, back, centre, angle, w)
    n = len(HAND)
    for i, name in enumerate(HAND):
        a = FAN_FROM + (FAN_TO - FAN_FROM) * i / (n - 1)
        cx = FAN_PIVOT[0] + FAN_RADIUS * math.sin(math.radians(a))
        cy = FAN_PIVOT[1] - FAN_RADIUS * math.cos(math.radians(a))
        lay(canvas, Image.open(CARDS / (name + ".png")), (cx, cy), a, CARD_W, 0.9)
    return canvas.convert("RGB")


def steam_raws(raw):
    """The two paintings the shared Steam pipeline (G:/Tools/Games/_SteamArt/make_steam_art.py) composes from: a
    portrait crop (shown at 600 x 900) and the wide band (1920 x 620). Then: python make_steam_art.py compose DokoCount"""
    if not STEAM_ART.exists():
        return
    (STEAM_ART / "raw").mkdir(exist_ok=True)
    crop(raw, (520, 0, 520 + 725, 1088), (832, 1248)).save(STEAM_ART / "raw" / "DokoCount_capsule.jpg", quality=95)
    crop(raw, (0, 330, 1920, 950), (1984, 640)).save(STEAM_ART / "raw" / "DokoCount_hero.jpg", quality=95)


def main():
    raw = with_cards(Image.open(RAW).convert("RGB"))
    assert raw.size == (1920, 1088), raw.size
    raw.save(ROOT / "tools" / "title" / "title_composed.jpg", quality=92)
    lg = logo(1280)
    lg_sub = logo(1280, "Doppelkopf zählen lernen")
    for sub in ("github", "itch"):
        (ROOT / "art" / sub).mkdir(parents=True, exist_ok=True)
    (ROOT / "assets" / "title").mkdir(parents=True, exist_ok=True)
    steam_raws(raw)

    # GitHub social preview: the scene at the left, the logo on the calm felt at the right.
    gh = crop(raw, (0, 64, 1920, 1024), (1280, 640)).convert("RGBA")
    darken_right(gh, 0.5, 0.35)
    gh = gh.convert("RGBA")
    put_logo(gh, lg_sub, (1090, 330), 330)
    gh.convert("RGB").save(ROOT / "art" / "github" / "social.png")

    # itch.io cover: the logo on a darkened bottom edge.
    it = crop(raw, (0, 0, 1371, 1088), (630, 500)).convert("RGB")
    fade = Image.new("L", it.size, 0)
    fd = ImageDraw.Draw(fade)
    for y in range(280, 500):
        fd.line([(0, y), (630, y)], fill=int(235 * ((y - 280) / 220) ** 1.3))
    it.paste(Image.new("RGB", it.size, (10, 5, 2)), (0, 0), fade)
    it = it.convert("RGBA")
    put_logo(it, lg, (315, 440), 460)
    it.convert("RGB").save(ROOT / "art" / "itch" / "cover.png")

    # In the app: the picture for the 720 x 700 area and the logo over the felt below it.
    crop(raw, (300, 0, 1380, 1050), (1080, 1050)).save(ROOT / "assets" / "title" / "title_art.jpg", quality=84,
                                                     optimize=True)
    lg.resize((900, round(lg.height * 900 / lg.width)), Image.LANCZOS).save(ROOT / "assets" / "title" / "logo.png",
                                                                          optimize=True)


if __name__ == "__main__":
    main()
