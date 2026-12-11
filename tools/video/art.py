#!/usr/bin/env python3
"""The pictures a video needs besides the recorded frames: captions, the end card, thumbnails.

Everything is drawn with Pillow from the game's own font (assets/fonts/Barlow-Regular.ttf) and the game's own cards
(assets/cards/*.png, the French suits in the Berlin pattern drawn for the game).
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

FELT = (15, 64, 40)
FELT_DARK = (9, 40, 26)
GOLD = (232, 190, 90)
LIGHT = (236, 240, 230)
SOFT = (186, 210, 192)


def font(assets, size):
    return ImageFont.truetype(str(Path(assets) / "fonts" / "Barlow-Regular.ttf"), size)


def _text(draw, xy, text, fnt, fill, anchor="mm", stroke=0, stroke_fill=(0, 0, 0)):
    draw.text(xy, text, font=fnt, fill=fill, anchor=anchor, stroke_width=stroke, stroke_fill=stroke_fill)


def caption(assets, text, path, size=(1920, 1080), where="bottom"):
    """A caption as a transparent full-frame picture. where: 'bottom' (a pill at the foot of the screen) or 'side'
    (in the left pillar next to a portrait screen, set large and in lines)."""
    w, h = size
    img = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    if where == "side":
        fnt = font(assets, 78)
        limit = int(w * 0.30)
        lines, line = [], ""
        for word in text.split():
            trial = (line + " " + word).strip()
            if d.textlength(trial, font=fnt) > limit and line:
                lines.append(line)
                line = word
            else:
                line = trial
        lines.append(line)
        step = 96
        top = h / 2 - step * len(lines) / 2
        cx = w * 0.17
        # a gold rule above, as in the game's headings
        d.rectangle([cx - 120, top - 34, cx + 120, top - 28], fill=GOLD)
        for i, ln in enumerate(lines):
            _text(d, (cx, top + step * (i + 0.5)), ln, fnt, LIGHT, stroke=3, stroke_fill=(5, 30, 18))
    else:
        # The landscape screens leave a felt strip of 73 px at the foot (the app's split view is 1440x700 of
        # a 16:9 frame): the pill lives there, so that it covers nothing of the game.
        fnt = font(assets, 44)
        tw = d.textlength(text, font=fnt)
        pad = 34
        box = [w / 2 - tw / 2 - pad, h - 68, w / 2 + tw / 2 + pad, h - 12]
        d.rounded_rectangle(box, 28, fill=(8, 36, 24, 235), outline=GOLD + (255,), width=3)
        _text(d, (w / 2, (box[1] + box[3]) / 2 - 2), text, fnt, LIGHT)
    img.save(path)


def felt_background(size, seed=3):
    """The dark green cloth with a soft light in the middle and a little grain (as the game's table)."""
    w, h = size
    img = Image.new("RGB", size, FELT_DARK)
    glow = Image.new("RGB", size, FELT)
    mask = Image.new("L", size, 0)
    ImageDraw.Draw(mask).ellipse([w * 0.1, h * 0.05, w * 0.9, h * 0.95], fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(min(w, h) * 0.18))
    img = Image.composite(glow, img, mask)
    rnd = random.Random(seed)
    grain = Image.effect_noise(size, 14).convert("L")
    img = Image.blend(img, Image.merge("RGB", (grain, grain, grain)), 0.035)
    return img


def card(assets, code, height):
    im = Image.open(Path(assets) / "cards" / f"{code}.png").convert("RGBA")
    return im.resize((round(im.width * height / im.height), height), Image.LANCZOS)


def fan(assets, codes, height, spread=26, step=0.62):
    """The cards as a fan, returned as a transparent picture."""
    cards = [card(assets, c, height) for c in codes]
    cw = cards[0].width
    n = len(cards)
    pad = height
    w = int(cw + (n - 1) * cw * step) + pad
    img = Image.new("RGBA", (w, height + pad // 2), (0, 0, 0, 0))
    for i, c in enumerate(cards):
        angle = (i - (n - 1) / 2) * spread / max(1, n - 1) * -1
        tile = Image.new("RGBA", (c.width + 80, c.height + 80), (0, 0, 0, 0))
        shadow = Image.new("RGBA", tile.size, (0, 0, 0, 0))
        shadow.paste((0, 0, 0, 150), (46, 52), c.split()[3])
        tile.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(9)))
        tile.alpha_composite(c, (40, 40))
        tile = tile.rotate(angle, resample=Image.BICUBIC, expand=True)
        x = int(pad / 2 + i * cw * step) - 40
        y = int(pad / 4 + abs(i - (n - 1) / 2) * 14) - 40
        img.alpha_composite(tile, (max(0, x), max(0, y)))
    return img


def end_card(assets, path, size=(1920, 1080)):
    """The closing picture: the name, what it is, where it runs."""
    w, h = size
    img = felt_background(size).convert("RGBA")
    f = fan(assets, ["CQ", "SQ", "HJ", "DK", "HA"], int(h * 0.29))
    img.alpha_composite(f, ((w - f.width) // 2, int(h * 0.03)))
    d = ImageDraw.Draw(img)
    _text(d, (w / 2, h * 0.585), "DokoCount", font(assets, 200), LIGHT, stroke=4, stroke_fill=(5, 30, 18))
    _text(d, (w / 2, h * 0.725), "Doppelkopf zählen lernen", font(assets, 74), GOLD)
    d.rectangle([w / 2 - 260, h * 0.785, w / 2 + 260, h * 0.785 + 4], fill=GOLD)
    _text(d, (w / 2, h * 0.855), "Windows  ·  Linux  ·  Steam Deck  ·  Android", font(assets, 60), LIGHT)
    _text(d, (w / 2, h * 0.935), "Alle Figuren sind erfunden", font(assets, 36), SOFT)
    img.convert("RGB").save(path)


def thumbnail(assets, frame_path, path, sub, crop, size=(1280, 720)):
    """A thumbnail: the name very large on the felt, the cards of the game, and a piece of a recorded frame as a
    framed inset (crop: (x0, y0, x1, y1) in the frame's pixels, about 16:9)."""
    w, h = size
    img = felt_background(size, seed=5).convert("RGBA")
    # the cards, fanned behind the inset
    f = fan(assets, ["CQ", "SQ", "HJ", "DK", "HA"], 330, spread=24, step=0.55)
    f = f.resize((int(f.width * 0.8), int(f.height * 0.8)), Image.LANCZOS)
    img.alpha_composite(f, (w - f.width + 30, 0))
    # the inset: a piece of the real screen, in a rounded frame with a shadow
    shot = Image.open(frame_path).convert("RGB").crop(crop)
    iw = 590
    ih = int(iw * shot.height / shot.width)
    shot = shot.resize((iw, ih), Image.LANCZOS).convert("RGBA")
    mask = Image.new("L", shot.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, iw - 1, ih - 1], 26, fill=255)
    x, y = w - iw - 40, h - ih - 40
    shadow = Image.new("RGBA", size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle([x + 6, y + 12, x + iw + 6, y + ih + 12], 26, fill=(0, 0, 0, 170))
    img.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(14)))
    img.paste(shot, (x, y), mask)
    ImageDraw.Draw(img).rounded_rectangle([x, y, x + iw, y + ih], 26, outline=GOLD + (255,), width=5)
    d = ImageDraw.Draw(img)
    big = font(assets, 190)
    _text(d, (50, h * 0.2), "Doko", big, LIGHT, anchor="lm", stroke=7, stroke_fill=(4, 24, 14))
    _text(d, (50, h * 0.455), "Count", big, GOLD, anchor="lm", stroke=7, stroke_fill=(4, 24, 14))
    _text(d, (58, h * 0.66), sub, font(assets, 46), LIGHT, anchor="lm", stroke=3, stroke_fill=(4, 24, 14))
    img.convert("RGB").save(path, quality=93)
