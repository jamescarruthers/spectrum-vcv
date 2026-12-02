#!/usr/bin/env python3
"""Generate res/Spectrum.svg, res/Encoder.svg and res/Encoder_bg.svg.

The panel follows the Nobots panel style: a light panel with black artwork,
a dotted band across the top, bold geometric capitals, hatching behind the
outputs, a zigzag band at the bottom and the compact N logo
(tools/art/nobots_n_logo.svg, taken from the Octopodes panel artwork).

Rack's SVG renderer has no text, patterns or clipping, so every letter, dot
and hatch line is drawn as a plain shape. Labels use Jost (tools/fonts, SIL
Open Font License), an open substitute for the house typeface Brother 1816.
The mode icons around the matrix come from the firmware (src/Glyphs.hpp).

Positions must match SpectrumWidget in src/Spectrum.cpp.

Needs fontTools:  pip install fonttools
Usage:            python3 tools/make_panel.py
"""
import math
import os
import re

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GLYPHS = os.path.join(ROOT, "src", "Glyphs.hpp")
FONT = os.path.join(ROOT, "tools", "fonts", "Jost.ttf")
LOGO = os.path.join(ROOT, "tools", "art", "nobots_n_logo.svg")
RES = os.path.join(ROOT, "res")

W = 60.96  # 12 HP
H = 128.5

INK = "#1d1d1b"
PANEL = "#ececea"
PANEL_EDGE = "#dadad7"

# Matrix geometry, shared with SpectrumWidget in src/Spectrum.cpp
GRID_X, GRID_Y, CELL = 8.88, 13.6, 5.4
KNOB_Y = 73.0
KNOB_X = [12.0, 30.48, 48.96]
JACK_X = [9.0, 23.32, 37.64, 51.96]
IN_Y, OUT_Y = 93.6, 111.0


def f(v):
    return f"{v:.3f}".rstrip("0").rstrip(".")


# ---------------------------------------------------------------------------
# Type
# ---------------------------------------------------------------------------

_font = TTFont(FONT)
_font = instancer.instantiateVariableFont(_font, {"wght": 600})
_glyphs = _font.getGlyphSet()
_cmap = _font.getBestCmap()
_upm = _font["head"].unitsPerEm
_cap = _font["OS/2"].sCapHeight


def text_path(s, cx, baseline, cap_mm, tracking=0.08):
    """Path data for `s` centred on cx, sitting on `baseline`, with capitals
    `cap_mm` tall. Tracking is in ems."""
    scale = cap_mm / _cap
    track = tracking * _upm
    names = [_cmap[ord(c)] for c in s]
    widths = [_glyphs[n].width for n in names]
    total = (sum(widths) + track * (len(s) - 1)) * scale
    x = cx - total / 2
    d = []
    for n, w in zip(names, widths):
        pen = SVGPathPen(_glyphs)
        _glyphs[n].draw(TransformPen(pen, (scale, 0, 0, -scale, x, baseline)))
        d.append(pen.getCommands())
        x += (w + track) * scale
    return "".join(d)


def label(s, cx, baseline, cap_mm=2.2, fill=INK, tracking=0.08):
    return f'<path fill="{fill}" d="{text_path(s, cx, baseline, cap_mm, tracking)}"/>'


# ---------------------------------------------------------------------------
# Firmware icons
# ---------------------------------------------------------------------------

def load_icons():
    text = open(GLYPHS).read()
    icons = {}
    for name, body in re.findall(r"static const uint8_t (\w+)\[8\] = \{(.*?)\};", text, re.S):
        bits = re.findall(r"0b([01]{8})", body)
        if len(bits) == 8:
            icons[name] = [int(b, 2) for b in bits]
    return icons


ICONS = load_icons()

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
        f"M{f(left + (c - c0) * px)} {f(top + (r - r0) * px)}h{f(px)}v{f(px)}h{f(-px)}z"
        for r, c in lit
    )


# ---------------------------------------------------------------------------
# Patterns, drawn as plain shapes
# ---------------------------------------------------------------------------

def circle_path(cx, cy, r):
    return (f"M{f(cx - r)} {f(cy)}a{f(r)} {f(r)} 0 1 0 {f(2 * r)} 0"
            f"a{f(r)} {f(r)} 0 1 0 {f(-2 * r)} 0z")


def dot_band(y0, y1, pitch_x=1.15, pitch_y=0.79, r=0.205):
    """Staggered dots, as in the top band of the Nobots panels."""
    d = []
    row = 0
    y = y0 + pitch_y / 2
    while y < y1:
        x = (pitch_x / 2 if row % 2 else 0) + 0.3
        while x < W:
            d.append(circle_path(x, y, r))
            x += pitch_x
        y += pitch_y
        row += 1
    return f'<path fill="{INK}" d="{"".join(d)}"/>'


def in_stadium(x, y, x0, y0, x1, y1):
    """Inside a horizontal rounded strip (radius = half its height)."""
    r = (y1 - y0) / 2
    cy = y0 + r
    if x0 + r <= x <= x1 - r:
        return y0 <= y <= y1
    cx = x0 + r if x < x0 + r else x1 - r
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def hatch(x0, y0, x1, y1, spacing=1.0, width=0.3):
    """45-degree hatching cut to a rounded strip. Lines rise to the right."""
    d = []
    c = x0 - (y1 - y0)
    while c < x1 + spacing:
        # line: x = c + (y1 - y), parametrised by y from y1 up to y0
        pts = []
        steps = 400
        inside = False
        for i in range(steps + 1):
            y = y1 - (y1 - y0) * i / steps
            x = c + (y1 - y)
            ins = in_stadium(x, y, x0, y0, x1, y1)
            if ins and not inside:
                start = (x, y)
            if not ins and inside:
                pts.append((start, prev))
            inside = ins
            prev = (x, y)
        if inside:
            pts.append((start, prev))
        for (ax, ay), (bx, by) in pts:
            d.append(f"M{f(ax)} {f(ay)}L{f(bx)} {f(by)}")
        c += spacing
    return f'<path fill="none" stroke="{INK}" stroke-width="{f(width)}" d="{"".join(d)}"/>'


def zigzag_band(y0, y1, lines=4, period=1.6, width=0.22):
    """Stacked zigzag lines, as at the bottom of the Strata panel."""
    amp = 0.55
    gap = (y1 - y0 - amp) / (lines - 1) if lines > 1 else 0
    d = []
    for i in range(lines):
        y = y0 + i * gap
        pts = []
        x = -period
        k = 0
        while x <= W + period:
            pts.append((x, y + (amp if k % 2 else 0)))
            x += period / 2
            k += 1
        d.append("M" + "L".join(f"{f(px)} {f(py)}" for px, py in pts))
    return f'<path fill="none" stroke="{INK}" stroke-width="{f(width)}" stroke-linejoin="miter" d="{"".join(d)}"/>'


def dot_ring(cx, cy, r, n=24, dot=0.22):
    """A ring of dots around an endless encoder, one per detent."""
    d = [circle_path(cx + r * math.sin(2 * math.pi * i / n), cy - r * math.cos(2 * math.pi * i / n), dot)
         for i in range(n)]
    return f'<path fill="{INK}" d="{"".join(d)}"/>'


def logo(cx, cy, width):
    """The compact N logo from the panel artwork, scaled to `width` mm."""
    svg = open(LOGO).read()
    vx, vy, vw, vh = [float(v) for v in re.search(r'viewBox="([^"]*)"', svg).group(1).split()]
    s = width / vw
    tx = cx - width / 2 - vx * s
    ty = cy - vh * s / 2 - vy * s
    paths = re.findall(r'<path[^>]*/>', svg)
    return f'<g transform="translate({f(tx)} {f(ty)}) scale({s:.5f})">' + "".join(paths) + "</g>"


# ---------------------------------------------------------------------------
# Panel
# ---------------------------------------------------------------------------

def panel():
    els = []
    els.append('<defs><linearGradient id="bg" x1="0" y1="0" x2="1" y2="0">'
               f'<stop offset="0" stop-color="{PANEL_EDGE}"/>'
               f'<stop offset="0.5" stop-color="{PANEL}"/>'
               f'<stop offset="1" stop-color="{PANEL_EDGE}"/>'
               '</linearGradient></defs>')
    els.append(f'<rect width="{W}" height="{H}" fill="url(#bg)"/>')

    # dotted band and title
    els.append(dot_band(0, 5.6))
    els.append(label("SPECTRUM", W / 2, 10.9, cap_mm=3.4, tracking=0.1))

    # matrix bezel (cells are drawn by the module)
    size = 8 * CELL
    pad = 0.8
    els.append(f'<rect x="{f(GRID_X - pad)}" y="{f(GRID_Y - pad)}" width="{f(size + 2 * pad)}" '
               f'height="{f(size + 2 * pad)}" rx="1" fill="#0b0b0c"/>')

    # menu icons around the matrix, each in line with its indicator LED
    icon_px = 0.48
    off = pad + 0.6 + 4 * icon_px
    d = []
    for names, col, row in MENU:
        if col == 0:
            cx, cy = GRID_X - off, GRID_Y + (row + 0.5) * CELL
        elif col == 7 and row < 7:
            cx, cy = GRID_X + size + off, GRID_Y + (row + 0.5) * CELL
        else:
            cx, cy = GRID_X + (col + 0.5) * CELL, GRID_Y + size + off
        d.append(icon_path(names, cx, cy, icon_px))
    els.append(f'<path fill="{INK}" d="{"".join(d)}"/>')

    # encoders, each with a ring of 24 dots, one per detent
    for x, s in zip(KNOB_X, ["MODE", "ALT", "VALUE"]):
        els.append(label(s, x, 65.4))
        els.append(dot_ring(x, KNOB_Y, 5.9))

    # inputs
    for x, s in zip(JACK_X, ["CLK", "RST", "CV A", "CV B"]):
        els.append(label(s, x, 87.0))

    # outputs: labels above, hatching behind the jacks
    for x, s in zip(JACK_X, ["PITCH", "GATE", "AUX A", "AUX B"]):
        els.append(label(s, x, 103.9))
    els.append(hatch(2.6, OUT_Y - 5.4, W - 2.6, OUT_Y + 5.4))

    # logo and zigzag band
    els.append(logo(W / 2, 119.9, 9.0))
    els.append(zigzag_band(123.3, 128.2))

    return svg_doc(W, H, els)


def svg_doc(w, h, els):
    return (f'<?xml version="1.0" encoding="UTF-8"?>\n'
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{f(w)}mm" height="{f(h)}mm" '
            f'viewBox="0 0 {f(w)} {f(h)}">\n' + "\n".join(els) + "\n</svg>\n")


# ---------------------------------------------------------------------------
# Encoder: a black skirt (fixed) and a white cap with a pointer (rotates)
# ---------------------------------------------------------------------------

KNOB_D = 9.6


def encoder_bg():
    r = KNOB_D / 2
    c = r
    els = ['<defs><radialGradient id="skirt" cx="0.5" cy="0.35" r="0.65">'
           '<stop offset="0" stop-color="#3a3a3c"/><stop offset="1" stop-color="#0e0e0f"/>'
           '</radialGradient></defs>',
           f'<circle cx="{f(c)}" cy="{f(c)}" r="{f(r)}" fill="url(#skirt)"/>',
           f'<circle cx="{f(c)}" cy="{f(c)}" r="{f(r - 0.15)}" fill="none" stroke="#000" stroke-width="0.3"/>']
    return svg_doc(KNOB_D, KNOB_D, els)


def encoder_cap():
    r = KNOB_D / 2
    c = r
    cap = 3.0
    els = ['<defs><radialGradient id="cap" cx="0.45" cy="0.3" r="0.75">'
           '<stop offset="0" stop-color="#ffffff"/><stop offset="1" stop-color="#cfcfcd"/>'
           '</radialGradient></defs>',
           f'<circle cx="{f(c)}" cy="{f(c)}" r="{f(cap)}" fill="url(#cap)"/>',
           # pointer on the cap and on the skirt
           f'<rect x="{f(c - 0.22)}" y="{f(c - cap + 0.35)}" width="0.44" height="1.5" rx="0.22" fill="{INK}"/>',
           f'<rect x="{f(c - 0.22)}" y="{f(0.35)}" width="0.44" height="{f(r - cap - 0.6)}" rx="0.22" fill="#f2f2f0"/>']
    return svg_doc(KNOB_D, KNOB_D, els)


def main():
    os.makedirs(RES, exist_ok=True)
    for name, doc in [("Spectrum.svg", panel()), ("Encoder.svg", encoder_cap()), ("Encoder_bg.svg", encoder_bg())]:
        with open(os.path.join(RES, name), "w") as fh:
            fh.write(doc)
        print("wrote", os.path.join(RES, name))


if __name__ == "__main__":
    main()
