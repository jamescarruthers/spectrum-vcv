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


def load_icons():
    text = open(GLYPHS).read()
    icons = {}
    for name, body in re.findall(r"static const uint8_t (\w+)\[8\] = \{(.*?)\};", text, re.S):
        bits = re.findall(r"0b([01]{8})", body)
        if len(bits) == 8:
            icons[name] = [int(b, 2) for b in bits]
    return icons


ICONS = load_icons()

# Matrix geometry, shared with SpectrumWidget in src/Spectrum.cpp
GRID_X, GRID_Y, CELL = 8.88, 13.6, 5.4

# Menu labels: (mode icons overlaid, LED column, LED row). The positions are the
# LEDs that drawMenu() lights for each mode in the firmware.
MENU = [
    (["iconPitch"], 0, 1),
    (["iconPulses"], 0, 2),
    (["iconPulses", "iconPulsesMode"], 0, 3),
    (["iconGateLen"], 0, 4),
    (["iconSlide"], 0, 5),
    (["iconRatchet"], 0, 6),
    (["iconPulsesMode", "iconRatchet"], 0, 7),
    (["iconuPitch"], 1, 7),
    (["iconJumpBack"], 2, 7),
    (["iconJumpLoop"], 3, 7),
    (["iconEnvelope"], 4, 7),
    (["iconGate"], 5, 7),
    # mode 12 (column 6) has no function
    (["iconScale"], 7, 7),
    (["iconKey"], 7, 6),
    (["iconClock"], 7, 5),
    (["iconRotate"], 7, 4),
    (["iconGateLen"], 7, 3),
    (["iconPlayMode"], 7, 2),
    (["iconPlay"], 7, 1),
]


def icon_path(names, cx, cy, px):
    """Overlay the named 8x8 icons, centre their lit pixels on (cx, cy)."""
    rows = [0] * 8
    for n in names:
        for r, bits in enumerate(ICONS[n]):
            rows[r] |= bits
    lit = [(r, c) for r in range(8) for c in range(8) if (rows[r] >> (7 - c)) & 1]
    r0 = min(r for r, _ in lit)
    r1 = max(r for r, _ in lit)
    c0 = min(c for _, c in lit)
    c1 = max(c for _, c in lit)
    left = cx - (c1 - c0 + 1) * px / 2
    top = cy - (r1 - r0 + 1) * px / 2
    return "".join(
        f"M{left + (c - c0) * px:.3f} {top + (r - r0) * px:.3f}h{px:.3f}v{px:.3f}h{-px:.3f}z"
        for r, c in lit
    )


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

    # matrix bezel (cells are drawn by the module)
    size = 8 * CELL
    pad = 0.8
    els.append(f'<rect x="{GRID_X - pad:.3f}" y="{GRID_Y - pad:.3f}" width="{size + 2 * pad:.3f}" height="{size + 2 * pad:.3f}" rx="0.8" fill="#050506" stroke="#2c2c32" stroke-width="0.3"/>')

    # menu icons around the matrix, each in line with its indicator LED
    fg = "#d8d8dc"
    icon_px = 0.48
    off = pad + 0.6 + 4 * icon_px  # bezel edge to icon centre
    d = []
    for names, col, row in MENU:
        if col == 0:
            cx, cy = GRID_X - off, GRID_Y + (row + 0.5) * CELL
        elif col == 7 and row < 7:
            cx, cy = GRID_X + size + off, GRID_Y + (row + 0.5) * CELL
        else:
            cx, cy = GRID_X + (col + 0.5) * CELL, GRID_Y + size + off
        d.append(icon_path(names, cx, cy, icon_px))
    els.append(f'<path fill="{fg}" d="{"".join(d)}"/>')

    # encoders
    for x, s in [(12.0, "MODE"), (30.48, "ALT"), (48.96, "VALUE")]:
        els.append(label(s, x, 64.6, 0.32, fg))

    # inputs
    jx = [9.0, 23.32, 37.64, 51.96]
    for x, s in zip(jx, ["CLK", "RST", "CV A", "CV B"]):
        els.append(label(s, x, 81.8, 0.32, fg))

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
