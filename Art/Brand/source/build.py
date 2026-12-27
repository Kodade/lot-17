"""Rebuild every Lot 17 brand file. Usage: python3 build.py [output folder]
Needs: fonttools, pillow, and rsvg-convert (brew install librsvg)."""
import json, os, subprocess, sys, tempfile
from PIL import Image
from scene import *
from icons import ICONS, GROUPS, icon_svg

OUT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "dist")
BR = os.path.join(OUT, "Art", "Brand")
TMP = tempfile.mkdtemp()


def put(rel, body, base=BR):
    path = os.path.join(base, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write(body)
    return path


def png(src, rel, w, h=None, base=BR, opaque=False):
    path = os.path.join(base, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    subprocess.run(["rsvg-convert", "-w", str(w)] + (["-h", str(h)] if h else []) + [src, "-o", path], check=True)
    if opaque:
        Image.open(path).convert("RGB").save(path)
    return path


# ---- Logos ------------------------------------------------------------------
def frame(body, x0, y0, x1, y1, pad=40, bg=None):
    w, h = x1 - x0 + 2 * pad, y1 - y0 + 2 * pad
    return svg(round(w), round(h), f'<g transform="translate({pad-x0:.2f},{pad-y0:.2f})">{body}</g>', bg)


def logos():
    V = {"on-dark": (C["stucco"], C["sand"], None), "on-light": (C["jade_deep"], C["soil"], None),
         "white": (None, None, "#FFFFFF"), "black": (None, None, "#000000")}
    for v, (ink, gr, one) in V.items():
        b, w = logo_line(ink, gr, one)
        png(put(f"logo/svg/lot17-horizontal-{v}.svg", frame(b, 0, -336, w, 128)), f"logo/png/lot17-horizontal-{v}.png", 2000)
        b, w, top = logo_stack(ink, gr, one)
        png(put(f"logo/svg/lot17-stacked-{v}.svg", frame(b, 0, -top, w, 128)), f"logo/png/lot17-stacked-{v}.png", 1200)
        b, w = seventeen(ink, one)
        png(put(f"logo/svg/lot17-mark-{v}.svg", frame(b, -118, -336, w, 128)), f"logo/png/lot17-mark-{v}.png", 1024)


# ---- Icons ------------------------------------------------------------------
def app_icons():
    mac = put("app/lot17-icon-mac.svg", svg(1024, 1024, tile(.225, 100)))
    sq = put("app/lot17-icon-square.svg", svg(1024, 1024, tile()))
    rd = put("app/lot17-icon-rounded.svg", svg(1024, 1024, tile(.18)))
    fav = put("web/favicon.svg", svg(512, 512, favicon()))
    mask = put("app/lot17-icon-maskable.svg", svg(1024, 1024, tile(safe=.74)))
    png(sq, "app/lot17-icon-1024.png", 1024, opaque=True)
    png(sq, "app/lot17-icon-512.png", 512, opaque=True)
    m = png(mac, "app/lot17-icon-mac-1024.png", 1024)
    Image.open(m).save(os.path.join(BR, "app/lot17.icns"))
    # Mac asset catalog. 16 and 32 px slots use the simple mark on the same rounded shape.
    small = put("s.svg", svg(1024, 1024, f'<g transform="translate(60,60) scale({904/512})">{favicon()}</g>'), TMP)
    cat = os.path.join(OUT, "Build/Mac/Resources/Assets.xcassets")
    info = {"author": "xcode", "version": 1}
    images = []
    for pt in (16, 32, 128, 256, 512):
        for k in (1, 2):
            n = f"icon_{pt}x{pt}{'@2x' if k == 2 else ''}.png"
            png(small if pt * k <= 32 else mac, f"AppIcon.appiconset/{n}", pt * k, base=cat)
            images.append(dict(filename=n, idiom="mac", scale=f"{k}x", size=f"{pt}x{pt}"))
    put("Contents.json", json.dumps({"info": info}, indent=2) + "\n", cat)
    put("AppIcon.appiconset/Contents.json", json.dumps({"images": images, "info": info}, indent=2) + "\n", cat)
    # Windows
    ims = [Image.open(png(fav if s <= 48 else rd, f"w{s}.png", s, base=TMP)).convert("RGBA") for s in (256, 128, 64, 48, 32, 24, 16)]
    ico = os.path.join(OUT, "Build/Windows/Application.ico")
    os.makedirs(os.path.dirname(ico), exist_ok=True)
    ims[0].save(ico, sizes=[i.size for i in ims], append_images=ims[1:])
    # Web
    for s in (16, 32, 48):
        png(fav, f"web/favicon-{s}.png", s)
    f = [Image.open(os.path.join(BR, f"web/favicon-{s}.png")) for s in (48, 32, 16)]
    f[0].save(os.path.join(BR, "web/favicon.ico"), sizes=[i.size for i in f], append_images=f[1:])
    png(sq, "web/apple-touch-icon.png", 180, opaque=True)
    for s in (192, 512):
        png(rd, f"web/icon-{s}.png", s)
    png(mask, "web/icon-maskable-512.png", 512, opaque=True)
    put("web/site.webmanifest", json.dumps({
        "name": "Lot 17", "short_name": "Lot 17", "display": "standalone", "theme_color": C["jade_deep"], "background_color": C["jade_deep"],
        "icons": [dict(src="/icon-192.png", sizes="192x192", type="image/png"), dict(src="/icon-512.png", sizes="512x512", type="image/png"),
                  dict(src="/icon-maskable-512.png", sizes="512x512", type="image/png", purpose="maskable")]}, indent=2) + "\n")


def ui_icons():
    for n in ICONS:
        src = put(f"ui/icons/svg/{n}.svg", icon_svg(n))
        white = put("i.svg", icon_svg(n, "#FFFFFF"), TMP)
        png(white, f"ui/icons/png/T_UI_{n.title().replace('-', '')}.png", 128)


def hud_parts():
    P = {}
    P["T_UI_Ribbon"] = (256, 64, f'<path fill="#FFFFFF" d="M0 0H256L232 32L256 64H0Z"/>')
    ticks = "".join(f'<rect x="{i*16-1.5 if i else 0}" y="0" width="3" height="{30 if i % 4 == 0 else 16}" fill="{C["iron"]}"/>' for i in range(33))
    P["T_UI_TapeFill"] = (512, 48, f'<rect width="512" height="48" fill="{C["gold"]}"/><rect y="42" width="512" height="6" fill="{C["gold_deep"]}"/>{ticks}')
    P["T_UI_TapeEmpty"] = (512, 48, f'<rect width="512" height="48" fill="{C["iron_mid"]}"/>' + ticks.replace(C["iron"], "#5D6F72"))
    P["T_UI_Panel"] = (64, 64, f'<rect width="64" height="64" rx="8" fill="{C["iron"]}" fill-opacity=".9"/>')
    P["T_UI_Key"] = (64, 64, f'<rect width="64" height="64" rx="9" fill="{C["slab"]}"/><rect width="64" height="57" rx="9" fill="{C["stucco"]}"/>')
    P["T_UI_ButtonPrimary"] = (64, 64, f'<rect width="64" height="64" rx="7" fill="{C["gold_deep"]}"/><rect width="64" height="57" rx="7" fill="{C["gold"]}"/>')
    P["T_UI_ButtonSecondary"] = (64, 64, f'<rect width="64" height="64" rx="7" fill="{C["jade_deep"]}"/><rect width="64" height="57" rx="7" fill="{C["jade"]}"/>')
    for n, (w, h, b) in P.items():
        png(put(f"ui/hud/svg/{n}.svg", svg(w, h, b)), f"ui/hud/png/{n}.png", w)


# ---- Key art, store and social ----------------------------------------------
TAG = "Buy the ugliest house on the best lot."


def comp(W, H, mode, x, y, w, over="", **kw):
    """Crop of the world: x,y,w in world units; `over` is drawn in pixels."""
    k = W / w
    return svg(W, H, f'<g transform="scale({k:.5f}) translate({-x},{-y})">{world(mode, **kw)}</g>{over}')


def line_at(x, y, w, ink=C["stucco"], ground=C["sand"]):
    """Horizontal logo with its top-left corner at x,y and width w."""
    b, lw = logo_line(ink, ground)
    k = w / lw
    return f'<g transform="translate({x},{y+336*k:.1f}) scale({k:.5f})">{b}</g>', 464 * k


def stack_at(cx, y, w, ink=C["stucco"], ground=C["sand"]):
    b, lw, top = logo_stack(ink, ground)
    k = w / lw
    return f'<g transform="translate({cx-w/2:.1f},{y+top*k:.1f}) scale({k:.5f})">{b}</g>', (top + 128) * k


def art():
    ns = dict(with_stake=False, palms=False)
    A = {}
    for m in ("day", "gold", "jade"):
        A[f"key-art/lakeview-{m}"] = (3840, 2160, comp(3840, 2160, m, 100, 60, 1600))
    A["key-art/doorway-before"] = (3200, 1800, svg(1600, 900, doorway("day", True)))
    A["key-art/doorway-after"] = (3200, 1800, svg(1600, 900, doorway("gold", False)))

    def wide(W, H, x, y, w, px, py, pw, tag=None, **kw):
        lg, lh = line_at(px, py, pw)
        t = T(TAG, px, py + lh + tag * 1.35, C["gold"], BOLD, size=tag) if tag else ""
        return (W, H, comp(W, H, "jade", x, y, w, lg + t, **{**ns, **kw}))
    plain = dict(with_house=False, with_oak=False, clouds=False)
    A["social/og-1200x630"] = wide(1200, 630, 40, 30, 1640, 64, 52, 560, 29, with_oak=False, clouds=False)
    A["social/github-1280x640"] = wide(1280, 640, 0, 20, 1700, 70, 52, 580, 30, with_oak=False, clouds=False)
    A["social/x-header-1500x500"] = wide(1500, 500, -870, 20, 2560, 470, 42, 440, 24, with_oak=False, clouds=False)
    A["social/youtube-banner-2560x1440"] = wide(2560, 1440, -700, -480, 3600, 560, 522, 470, sun=(1130, 370, .9), **plain)
    A["store/steam-header-920x430"] = wide(920, 430, 330, 190, 1440, 36, 32, 440, lx=1090, sun=(1450, 330, 1), **plain)
    A["store/steam-main-1232x706"] = wide(1232, 706, 260, 60, 1500, 60, 60, 600, lx=970, sun=(1390, 330, 1), **plain)
    A["store/itch-cover-630x500"] = wide(630, 500, 620, -30, 1130, 45, 30, 540, sun=(1330, 474, .95), **plain)
    A["store/steam-small-462x174"] = (462, 174, svg(462, 174, f'<rect width="462" height="174" fill="{C["jade_deep"]}"/><rect y="142" width="462" height="32" fill="{C["soil"]}"/>'
                                      + line_at(26, 22, 410, ground=C["sand"])[0]))
    for n, W, H, x, y, w, lw, ly in (("store/steam-vertical-748x896", 748, 896, 700, -68, 800, 330, 40),
                                     ("store/steam-library-600x900", 600, 900, 735, -170, 720, 310, 44)):
        A[n] = (W, H, comp(W, H, "jade", x, y, w, stack_at(W / 2, ly, lw)[0], sun=(1345, 476, .8), **plain, **ns))
    A["store/steam-library-hero-3840x1240"] = (3840, 1240, comp(3840, 1240, "jade", -300, 90, 2500, "", with_stake=False))
    for n, (W, H, s) in A.items():
        png(put(n + ".svg", s, TMP), n + ".png", W, H, opaque=True)
    # transparent logo for the Steam library, laid out inside 1280 x 720
    b, w = logo_line(C["stucco"], C["sand"])
    k = 1200 / w
    png(put("ll.svg", svg(1280, 720, f'<g transform="translate(40,{360+104*k:.1f}) scale({k:.4f})">{b}</g>'), TMP), "store/steam-library-logo-1280x720.png", 1280)
    png(os.path.join(BR, "app/lot17-icon-square.svg"), "social/avatar-800x800.png", 800, opaque=True)
    # Unreal splash and project thumbnail
    lg, lh = line_at(56, 44, 440)
    sp = put("sp.svg", comp(960, 540, "jade", 60, 40, 1600, lg, with_oak=False, clouds=False, **ns), TMP)
    png(sp, "Content/Splash/Splash.png", 960, base=OUT, opaque=True)
    png(os.path.join(BR, "app/lot17-icon-rounded.svg"), "Lot17.png", 192, base=OUT)


# ---- Things that sit in the world -------------------------------------------
def yard_sign():
    n, w = seventeen(C["stucco"], depth=74)
    k = 1.5
    b = f'<rect width="2048" height="1024" fill="{C["jade"]}"/><rect x="34" y="34" width="1980" height="956" fill="none" stroke="{C["stucco"]}" stroke-width="16"/>'
    b += f'<rect x="58" y="742" width="1932" height="224" fill="{C["stucco"]}"/>'
    b += T("FOR", 120, 330, C["stucco"], cap=210, track=-.01) + T("SALE", 120, 620, C["stucco"], cap=210, track=-.01)
    b += f'<g transform="translate(1420,620) scale({k})">{n}</g>'
    b += T("LAKEFRONT", 120, 896, C["jade_deep"], cap=84, track=.02) + T("LOT 17", 1928, 896, C["flag_deep"], cap=84, track=.02, anchor="end")
    return svg(2048, 1024, b)


def world_graphics():
    png(put("in-world/svg/yard-sign.svg", yard_sign()), "in-world/png/T_Sign_ForSale.png", 2048)
    rider = f'<rect width="1024" height="256" fill="{C["flag"]}"/><rect x="14" y="14" width="996" height="228" fill="none" stroke="{C["jade_deep"]}" stroke-width="9"/>'
    rider += T("SOLD", 512, 191, C["jade_deep"], cap=126, track=.06, anchor="middle")
    png(put("in-world/svg/rider-sold.svg", svg(1024, 256, rider)), "in-world/png/T_Sign_Sold.png", 1024)
    d = T("L17", 256, 196, C["iron"], cap=136, track=-.01, anchor="middle")
    png(put("in-world/svg/decal-loader-number.svg", svg(512, 256, d)), "in-world/png/T_Decal_L17.png", 512)
    haz = f'<rect width="1024" height="128" fill="{C["gold"]}"/>' + "".join(f'<path fill="{C["iron"]}" d="M{i*128} 128L{i*128+64} 0H{i*128+128}L{i*128+64} 128Z"/>' for i in range(-1, 8))
    png(put("in-world/svg/decal-hazard.svg", svg(1024, 128, haz)), "in-world/png/T_Decal_Hazard.png", 1024)
    st = f'<rect width="256" height="2048" fill="{C["pine"]}"/>' + "".join(
        f'<path fill="none" stroke="{C["pine_deep"]}" stroke-width="{w}" opacity=".45" d="M{x} 0C{x+a} 500 {x-a} 1100 {x+a*.6} 1500S{x-a*.4} 1900 {x} 2048"/>' for x, a, w in ((34, 14, 6), (92, -18, 4), (150, 12, 5), (214, 16, 7)))
    st += f'<rect y="210" width="256" height="190" fill="{C["flag"]}"/><rect y="318" width="256" height="18" fill="{C["flag_deep"]}" opacity=".6"/>'
    st += f'<g transform="translate(48,520) rotate(90)">{T("LOT 17", 0, 0, "#1C2A4A", HAND, size=250)}</g>'
    png(put("in-world/svg/stake-face.svg", svg(256, 2048, st)), "in-world/png/T_Stake_Lot17.png", 256)
    # spot drawings for menus and cards
    png(put("in-world/svg/loader-side.svg", svg(660, 460, f'<g transform="translate(30,430)">{loader()}</g>')), "in-world/png/loader-side.png", 1980)


# ---- Tokens -------------------------------------------------------------------
NAMES = dict(jade_deep="Jade Deep", jade="Jade", shutter="Shutter", mist="Mist", stucco="Stucco", iron="Iron", iron_mid="Iron Mid", slab="Slab",
             gold="Loader Gold", gold_deep="Gold Deep", flag="Flag Orange", flag_deep="Flag Deep", pine="Pine", pine_deep="Pine Deep", sand="Sand",
             soil="Soil", soil_deep="Soil Deep", lake="Lake", lake_light="Lake Light", sky="Sky", lawn="Lawn", lawn_deep="Lawn Deep")


def lin(h):
    v = [int(h[i:i+2], 16) / 255 for i in (1, 3, 5)]
    return [round(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4, 4) for x in v]


def tokens():
    put("tokens/tokens.json", json.dumps({"color": {k: dict(name=NAMES[k], hex=h, unreal_linear=lin(h)) for k, h in C.items()},
        "font": {"display": "Archivo, width 125, weight 900", "text": "Archivo, width 100, weights 500 and 700", "condensed": "Archivo, width 75, weight 700", "hand": "Caveat Brush"},
        "radius": {"key": 4, "control": 6, "panel": 8}, "space": [4, 8, 12, 16, 24, 32, 48]}, indent=2) + "\n")
    put("tokens/tokens.css", ":root {\n" + "".join(f"  --{k.replace('_', '-')}: {h};\n" for k, h in C.items())
        + "  --font-display: 'Archivo', 'Arial Black', sans-serif; /* font-stretch: 125%; font-weight: 900 */\n  --font-text: 'Archivo', Arial, sans-serif;\n  --font-hand: 'Caveat Brush', cursive;\n}\n")
    rows = "".join(f"    inline const FLinearColor {NAMES[k].replace(' ', '')}({', '.join(f'{x:.4f}f' for x in lin(h))}); // {h}\n" for k, h in C.items())
    put("tokens/Lot17Palette.h", "#pragma once\n#include \"Math/Color.h\"\n\n// Lot 17 palette in linear space, ready for DrawRect, DrawText and material parameters.\n"
        "// Generated by Art/Brand/source/build.py from the hex values in the comments.\nnamespace Lot17Palette\n{\n" + rows + "}\n")


if __name__ == "__main__":
    logos(); app_icons(); ui_icons(); hud_parts(); art(); world_graphics(); tokens()
    print("built", OUT)
