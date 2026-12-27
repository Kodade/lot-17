"""Lot 17 brand library: palette, outlined type and the logo geometry.

Every mark is plain SVG with text converted to outlines, so nothing needs a font installed.
Units in the logo functions: baseline / ground line is y=0, capital letters are 300 tall.
"""
import os
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = next(p for p in (os.path.join(HERE, "..", "fonts"), os.path.join(HERE, "fonts")) if os.path.isdir(p))

C = dict(
    jade_deep="#0B3B3A", jade="#14605B", shutter="#3FA796", mist="#CFE6DD",
    stucco="#F6F1E4", iron="#11191B", iron_mid="#2B383A", slab="#AEB8B4",
    gold="#FFBD38", gold_deep="#C97A0A", flag="#FF5A1F", flag_deep="#B93A0C",
    pine="#EBBB74", pine_deep="#B87F3C", sand="#D29F63", soil="#6B4122", soil_deep="#4A2B15",
    lake="#2C86B8", lake_light="#7CC4E4", sky="#BFE3EF", lawn="#6E9B3A", lawn_deep="#3E6B2F",
)

DISPLAY = os.path.join(FONTS, "Lot17-Archivo-ExpandedBlack.ttf")
BOLD = os.path.join(FONTS, "Lot17-Archivo-Bold.ttf")
MEDIUM = os.path.join(FONTS, "Lot17-Archivo-Medium.ttf")
COND = os.path.join(FONTS, "Lot17-Archivo-CondensedBold.ttf")
HAND = os.path.join(FONTS, "CaveatBrush-Regular.ttf")
_cache = {}


def _font(path):
    if path not in _cache:
        f = TTFont(path)
        _cache[path] = (f, f.getGlyphSet(), f.getBestCmap(), f["head"].unitsPerEm, f["hmtx"])
    return _cache[path]


def text(s, font=DISPLAY, size=100, cap=None, track=0.0):
    """Outline a string. Returns (path data, width, cap height), baseline at y=0.
    Pass cap= to size by capital height instead of em size."""
    f, gs, cmap, upm, hmtx = _font(font)
    ch = f["OS/2"].sCapHeight or upm * .7
    if cap:
        size = cap * upm / ch
    k, x, out = size / upm, 0.0, []
    for c in s:
        g = cmap[ord(c)]
        p = SVGPathPen(gs, ntos=lambda v: f"{v:.2f}".rstrip("0").rstrip("."))
        gs[g].draw(TransformPen(p, (k, 0, 0, -k, x, 0)))
        out.append(p.getCommands())
        x += hmtx[g][0] * k + track * size
    return "".join(out), x - track * size, ch * k


def T(s, x, y, fill, font=DISPLAY, size=None, cap=None, track=0.0, anchor="start", extra=""):
    d, w, _ = text(s, font, size or 100, cap, track)
    x -= {"start": 0, "middle": w / 2, "end": w}[anchor]
    return f'<path fill="{fill}" transform="translate({x:.2f},{y:.2f})" d="{d}" {extra}/>'


def svg(w, h, body, bg=None, vb=None):
    r = f'<rect width="{w}" height="{h}" fill="{bg}"/>' if bg else ""
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
            f'viewBox="{vb or f"0 0 {w} {h}"}">{r}{body}</svg>\n')


# ---- The stake: the "1" ----------------------------------------------------
STAKE_W = 92


def stake(depth=128, top=-336, one=None, knock=None, simple=False):
    """Lot stake with flagging tape. x runs 0..92. `one` paints it in a single color and
    `knock` is then the gap color between tape and lath (None leaves a real gap)."""
    w = STAKE_W
    body = f"M0 {top}H{w}V{depth-74}L{w*.5} {depth}L0 {depth-74}Z"
    if one:
        # tape separated from the lath by clear gaps so it survives in one ink
        return (f'<path fill="{one}" d="M0 {top}H{w}V-292H0Z"/>'
                f'<path fill="{one}" d="M0 -196H{w}V{depth-74}L{w*.5} {depth}L0 {depth-74}Z"/>'
                f'<path fill="{one}" d="M-8 -278H{w+8}V-210H-8Z"/>'
                f'<path fill="{one}" d="M-24 -273C-54 -258 -80 -243 -118 -232L-98 -204L-112 -168C-74 -176 -50 -188 -24 -199Z"/>')
    side = 0 if simple else 20
    s = f'<path fill="{C["pine"]}" d="{body}"/>'
    if side:
        s += f'<path fill="{C["pine_deep"]}" d="M{w-side} {top}H{w}V{depth-74}L{w*.5} {depth}L{w-side} {depth-74-8}Z"/>'
        s += (f'<path fill="none" stroke="{C["pine_deep"]}" stroke-width="4" stroke-linecap="round" opacity=".55" '
              f'd="M22 -176C26 -120 18 -70 23 -14M46 -184C42 -130 52 -96 47 -40"/>')
    # tape: under tail, over tail, then the wrap
    s += f'<path fill="{C["flag_deep"]}" d="M-2 -236C-30 -214 -44 -176 -78 -128L-58 -130L-46 -104C-22 -142 -8 -166 6 -196Z"/>'
    s += f'<path fill="{C["flag"]}" d="M4 -282C-34 -266 -66 -246 -118 -232L-98 -204L-112 -168C-64 -178 -30 -196 4 -210Z"/>'
    s += f'<path fill="{C["flag"]}" d="M-8 -284H{w+8}V-212H-8Z"/>'
    if not simple:
        s += f'<path fill="{C["flag_deep"]}" d="M{w-side} -284H{w+8}V-212H{w-side}Z" opacity=".75"/>'
    return s


def seven(fill, w=250):
    """Blocky 7 cut from the same weight as the letters, 300 tall, x runs 0..w."""
    return f'<path fill="{fill}" d="M0 -300H{w}V-226L142 0H28L138 -220H0Z"/>'


GAP17 = 34
LSB_L, RSB_T = .1079, .0335  # side bearings of L and T, as a share of cap height


def seventeen(ink, one=None, simple=False, depth=128):
    """Returns (svg, width). x=0 is the left edge of the stake; the tape hangs out to -118."""
    x7 = STAKE_W + GAP17
    return stake(depth, one=one, simple=simple) + f'<g transform="translate({x7},0)">{seven(one or ink)}</g>', x7 + 250


def logo_line(ink, ground, one=None):
    """LOT 17 on one line, with the stake driven through the ground line."""
    d, w, _ = text("LOT", DISPLAY, cap=300, track=-.012)
    lsb = LSB_L * 300
    w -= lsb
    x1 = w + 160
    n, nw = seventeen(ink, one)
    total = x1 + nw
    g = one or ground
    gap = 16
    line = (f'<path fill="{g}" d="M0 30H{x1-gap}V54H0Z M{x1+STAKE_W+gap} 30H{total}V54H{x1+STAKE_W+gap}Z"/>')
    return (line + f'<path fill="{one or ink}" transform="translate({-lsb:.2f},0)" d="{d}"/><g transform="translate({x1:.2f},0)">{n}</g>', total)


def logo_stack(ink, ground, one=None):
    """LOT over 17. Both lines share the width of the numerals plus tape."""
    n, nw = seventeen(ink, one)
    left = 118
    width = left + nw
    _, w0, _ = text("LOT", DISPLAY, cap=100, track=-.012)
    cap = width / (w0 / 100 - LSB_L - RSB_T)
    d, w, _ = text("LOT", DISPLAY, cap=cap, track=-.012)
    x1, gap = left, 16
    g = one or ground
    y0 = -336 - 44
    line = f'<path fill="{g}" d="M0 30H{x1-gap}V54H0Z M{x1+STAKE_W+gap} 30H{width}V54H{x1+STAKE_W+gap}Z"/>'
    return (line + f'<path fill="{one or ink}" transform="translate({-LSB_L*cap:.2f},{y0})" d="{d}"/>'
            f'<g transform="translate({x1},0)">{n}</g>', width, cap - y0)
