#!/usr/bin/env python3
"""Generate res/Spectrum.svg.

Labels are drawn as pixel paths in the ZX Spectrum font that the firmware uses
(zxChars in src/Glyphs.hpp), so the panel needs no font. Positions must match
SpectrumWidget in src/Spectrum.cpp.

Usage: python3 tools/make_panel.py
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GLYPHS = os.path.join(ROOT, "src", "Glyphs.hpp")
OUT = os.path.join(ROOT, "res", "Spectrum.svg")

W = 60.96  # 12 HP
H = 128.5


def load_font():
    text = open(GLYPHS).read()
    body = text[text.index("zxChars[96][8]"):]
    bits = re.findall(r"0b([01]{8})", body)
    assert len(bits) >= 96 * 8, len(bits)
    return [[int(b, 2) for b in bits[i * 8:(i + 1) * 8]] for i in range(96)]


FONT = load_font()


def glyph_cols(ch):
    """Return the leftmost and rightmost used column of a glyph."""
    rows = FONT[ord(ch) - 32]
    used = [c for c in range(8) if any((r >> (7 - c)) & 1 for r in rows)]
    if not used:
        return None
    return min(used), max(used)


def text_path(s, cx, top, px):
    """Pixel-font text centred on cx, with its top at `top`. Returns path data."""
    # tight advance: glyph width plus one pixel; spaces are 4 pixels
    layout = []
    x = 0
    for ch in s:
        cols = glyph_cols(ch)
        if cols is None:
            x += 4
            continue
        lo, hi = cols
        layout.append((ch, x - lo))
        x += (hi - lo + 1) + 1
    width = (x - 1) * px
    left = cx - width / 2
    d = []
    for ch, off in layout:
        rows = FONT[ord(ch) - 32]
        for r, bits in enumerate(rows):
            c = 0
            while c < 8:
                if (bits >> (7 - c)) & 1:
                    start = c
                    while c < 8 and (bits >> (7 - c)) & 1:
                        c += 1
                    x0 = left + (off + start) * px
                    y0 = top + r * px
                    d.append(f"M{x0:.3f} {y0:.3f}h{(c - start) * px:.3f}v{px:.3f}h{-(c - start) * px:.3f}z")
                else:
                    c += 1
    return "".join(d)


def label(s, cx, top, px, fill):
    return f'<path fill="{fill}" d="{text_path(s, cx, top, px)}"/>'


def main():
    els = []
    # panel
    els.append(f'<rect width="{W}" height="{H}" fill="#18181c"/>')

    # title and stripe
    els.append(label("SPECTRUM", W / 2, 3.2, 0.5, "#f0f0f0"))
    stripe_w = 30.0
    colours = ["#e0312d", "#f5c518", "#3fae49", "#22a7d6"]
    for i, col in enumerate(colours):
        x = W / 2 - stripe_w / 2 + i * stripe_w / 4
        els.append(f'<rect x="{x:.3f}" y="8.6" width="{stripe_w / 4:.3f}" height="0.8" fill="{col}"/>')

    # matrix bezel (cells are drawn by the module): 8 x 5.4mm from (8.88, 13.6)
    mx, my, size = 8.88, 13.6, 43.2
    els.append(f'<rect x="{mx - 1.6:.3f}" y="{my - 1.6:.3f}" width="{size + 3.2:.3f}" height="{size + 3.2:.3f}" rx="1.2" fill="#050506" stroke="#2c2c32" stroke-width="0.3"/>')

    # encoders
    fg = "#d8d8dc"
    for x, s in [(12.0, "MODE"), (30.48, "ALT"), (48.96, "VALUE")]:
        els.append(label(s, x, 60.6, 0.32, fg))

    # inputs
    jx = [9.0, 23.32, 37.64, 51.96]
    for x, s in zip(jx, ["CLK", "RST", "CV A", "CV B"]):
        els.append(label(s, x, 82.2, 0.32, fg))

    # outputs on an inverted plate
    els.append(f'<rect x="1.6" y="99.6" width="{W - 3.2:.3f}" height="18.6" rx="1.2" fill="#d8d8dc"/>')
    for x, s in zip(jx, ["PITCH", "GATE", "AUX A", "AUX B"]):
        els.append(label(s, x, 101.6, 0.32, "#18181c"))

    svg = (
        f'<?xml version="1.0" encoding="UTF-8"?>\n'
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">\n'
        + "\n".join(els)
        + "\n</svg>\n"
    )
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write(svg)
    print("wrote", OUT)


if __name__ == "__main__":
    main()
