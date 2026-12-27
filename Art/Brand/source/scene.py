"""Lakeview Ranch key art. One wide world; every format is a crop of it (viewBox).
Horizon y=470, yard from y=620. Solid flat shapes only, printed-poster style."""
import math, random
from lib import *

MODES = {
    "day": dict(sky=["#8FCBE6", "#A6D7EA", "#BFE3EF", "#D9EFF2"], sun="#FFF6DC", ring="#CDEAF1", cloud="#F6F1E4",
                far="#2F7A6C", far2="#1F6459", lake="#2C86B8", glint="#7CC4E4", lawn="#7FA945", lawn2="#5F8B38",
                sand="#D9A96C", sand2="#C48F54", tree="#1E5A3C", tree2="#2F7346", trunk="#4A3524", moss="#8FA98A",
                wall="#F6F1E4", wall2="#DCD3BF", roof="#5B4A3E", roof2="#46382F", shadow="#A87541"),
    "gold": dict(sky=["#F08A3C", "#F7A544", "#FFBE57", "#FFD78A"], sun="#FFF3CF", ring="#FFE3A3", cloud="#FFE9BE",
                 far="#14605B", far2="#0F4C49", lake="#1C7A83", glint="#FFD78A", lawn="#4E7F3B", lawn2="#39652F",
                 sand="#C98B4C", sand2="#AD6F37", tree="#0B3B3A", tree2="#155049", trunk="#2E2018", moss="#4E7F6E",
                 wall="#FBE3BC", wall2="#D9AE7C", roof="#3A2E2A", roof2="#2B2220", shadow="#8E5628"),
    "jade": dict(sky=["#0B3B3A", "#0F4B49", "#14605B", "#1D766D"], sun="#FFBD38", ring="#4E9A70", cloud="#1A6C65",
                 far="#0A3231", far2="#082827", lake="#0F565C", glint="#FFBD38", lawn="#3B7A45", lawn2="#2B6138",
                 sand="#D29F63", sand2="#B9834A", tree="#07302F", tree2="#0D4442", trunk="#1D1713", moss="#2F7F6E",
                 wall="#F6F1E4", wall2="#D6CDB8", roof="#3A2E2A", roof2="#2B2220", shadow="#A06F3B"),
}


def pts(p):
    return "M" + "L".join(f"{x:.1f} {y:.1f}" for x, y in p) + "Z"


def loader(lift=0, dirt=True):
    """Side view compact track loader, facing right. Ground y=0, x 0..590."""
    G, GD, I, M = C["gold"], C["gold_deep"], C["iron"], C["iron_mid"]
    s = []
    # far-side arm
    s.append(f'<path d="M70 -286L330 -262L420 -120" fill="none" stroke="{GD}" stroke-width="26" stroke-linejoin="round"/>')
    # tracks
    hull = "M66 -44L352 -44L372 -66L330 -96L112 -112L58 -78Z"
    s.append(f'<path d="{hull}" fill="{I}" stroke="{I}" stroke-width="88" stroke-linejoin="round"/>')
    s.append(f'<path d="M20 -78A46 46 0 0 1 28 -26A44 44 0 0 0 66 0H352A48 48 0 0 0 386 -14L414 -50A48 48 0 0 0 398 -106L352 -138L112 -156A46 46 0 0 0 78 -142Z" fill="none" stroke="{I}" stroke-width="13" stroke-dasharray="15 9"/>')
    s.append(f'<path d="{hull}" fill="{M}" stroke="{M}" stroke-width="42" stroke-linejoin="round"/>')
    for x in (74, 130, 186, 242, 298, 348):
        s.append(f'<circle cx="{x}" cy="-42" r="21" fill="{I}"/><circle cx="{x}" cy="-42" r="9" fill="{C["slab"]}"/>')
    s.append(f'<circle cx="104" cy="-94" r="31" fill="{G}"/><circle cx="104" cy="-94" r="13" fill="{I}"/>')
    # frame + engine cover
    s.append(f'<path fill="{G}" d="M26 -140L22 -256Q24 -272 40 -274L150 -286V-140Z"/>')
    s.append(f'<path fill="{GD}" d="M26 -140L25 -176H400L416 -140Z"/>')
    s.append(f'<path fill="{G}" d="M150 -140V-196H372L400 -176V-160H150Z"/>')
    for y in (-248, -232, -216, -200):
        s.append(f'<path fill="{I}" d="M40 {y}H112V{y+7}H40Z"/>')
    # cab
    s.append(f'<path fill="{I}" d="M148 -190V-346H322L352 -260V-190Z"/>')
    s.append(f'<path fill="{C["lake_light"]}" d="M172 -212V-328H232V-212Z"/><path fill="{C["lake_light"]}" d="M246 -212V-328H310L334 -256V-212Z"/>')
    s.append(f'<path fill="{C["stucco"]}" opacity=".55" d="M172 -256L200 -328H222L172 -212ZM262 -212L306 -328H310L317 -306L282 -212Z"/>')
    # operator: seat and hard hat
    s.append(f'<path fill="{C["jade_deep"]}" d="M184 -212V-262Q206 -274 226 -262V-212Z"/>')
    s.append(f'<path fill="{I}" d="M232 -330H246V-210H232Z"/>')
    s.append(f'<path fill="{G}" d="M136 -366H326L338 -346H136Z"/><path fill="{GD}" d="M136 -352H334L338 -346H136Z"/>')
    s.append(f'<path fill="{C["flag"]}" d="M160 -366V-384Q172 -392 184 -384V-366Z"/>')
    # lift cylinder
    s.append(f'<path d="M150 -166L262 -232" stroke="{I}" stroke-width="20" stroke-linecap="round"/><path d="M214 -204L300 -254" stroke="{C["slab"]}" stroke-width="10"/>')
    # near arm
    arm = "M36 -300L64 -312L340 -286L364 -270L446 -134L420 -112L332 -252L58 -274Z"
    s.append(f'<path fill="{G}" d="{arm}"/><path fill="{GD}" d="M58 -274L332 -252L420 -112L428 -118L340 -262L58 -284Z"/>')
    for x, y in ((62, -292), (346, -268), (428, -128)):
        s.append(f'<circle cx="{x}" cy="{y}" r="11" fill="{I}"/><circle cx="{x}" cy="{y}" r="4" fill="{C["slab"]}"/>')
    # dirt heap then bucket
    if dirt:
        s.append(f'<path fill="{C["soil"]}" d="M438 -186Q462 -224 496 -218Q520 -240 548 -210Q580 -200 594 -156L470 -120Z"/>')
        s.append(f'<path fill="{C["sand"]}" d="M462 -200Q480 -214 497 -208Q520 -226 540 -204Q520 -210 505 -194Q484 -200 462 -200Z"/>')
    s.append(f'<path fill="{M}" d="M424 -206L446 -96Q452 -78 472 -80L604 -150L598 -162L470 -160Z"/>')
    s.append(f'<path fill="{I}" d="M424 -206L446 -96Q452 -78 472 -80L604 -150L586 -154L478 -106Q466 -102 462 -114L444 -206Z"/>')
    return "".join(s)


def palm(x, y, h, m, seed=1, lean=0):
    r = random.Random(seed)
    w = h * .042
    tx, ty = x + lean, y - h
    s = f'<path fill="{m["trunk"]}" d="M{x-w:.1f} {y}Q{x-w*.5+lean*.3:.1f} {y-h*.5:.1f} {tx-w*.6:.1f} {ty}H{tx+w*.6:.1f}Q{x+w*.7+lean*.3:.1f} {y-h*.5:.1f} {x+w:.1f} {y}Z"/>'
    R = h * .36
    for i, a in enumerate([202, 226, 248, 296, 318, 340, 176, 4, 152, 28]):
        L = R * r.uniform(.86, 1.08)
        a = math.radians(a + r.uniform(-5, 5))
        ex, ey = tx + L * math.cos(a), ty + L * math.sin(a) + L * .28
        cx, cy = tx + L * .62 * math.cos(a), ty + L * .72 * math.sin(a) - L * .1
        # frond with notched lower edge
        n, up, dn = 7, [], []
        for k in range(n + 1):
            t = k / n
            px = (1-t)**2*tx + 2*(1-t)*t*cx + t*t*ex
            py = (1-t)**2*ty + 2*(1-t)*t*cy + t*t*ey
            up.append((px, py - R * .03 * (1 - t)))
            th = R * .26 * math.sin(math.pi * min(1, t * .9 + .1))
            dn.append((px + (0 if k % 1 else 0), py + th))
            if k < n:
                dn.append((px + (ex - tx) / n * .55, py + th * .35))
        s += f'<path fill="{m["tree2"] if i % 3 == 1 else m["tree"]}" d="{pts(up + dn[::-1])}"/>'
    return s


def blob(cx, cy, w, h, seed, n=13, col="#000"):
    r = random.Random(seed)
    s = ""
    for i in range(n):
        t = i / (n - 1)
        x = cx - w / 2 + w * t
        env = math.sqrt(max(0, 1 - (2 * t - 1) ** 2))
        rad = h * (.26 + .26 * env) * r.uniform(.85, 1.15)
        s += f'<circle cx="{x:.1f}" cy="{cy - h*.28*env*r.uniform(.5,1.2):.1f}" r="{rad:.1f}"/>'
        s += f'<circle cx="{x + r.uniform(-20,20):.1f}" cy="{cy + h*.1*r.uniform(-1,1):.1f}" r="{rad*.9:.1f}"/>'
    return f'<g fill="{col}">{s}</g>'


def oak(x, y, m, s=1.0, flip=1):
    t = m["trunk"]
    b = (f'<path fill="{t}" d="M-46 0Q-24 -90 -34 -190Q-60 -270 -190 -320L-180 -334Q-70 -300 -18 -236Q-20 -330 20 -400L36 -396Q14 -320 22 -244'
         f'Q80 -310 200 -330L204 -314Q100 -286 46 -190Q38 -90 60 0Q0 -16 -46 0Z"/>')
    r = random.Random(4)
    moss = ""
    for i in range(22):
        mx = -300 + i * 28.5 + r.uniform(-9, 9)
        L = r.uniform(70, 170) * (1 - abs(mx) / 900)
        w = r.uniform(5, 9)
        y0 = -352
        moss += f'<path d="M{mx-w:.1f} {y0:.1f}Q{mx-w*.6:.1f} {y0+L*.6:.1f} {mx+r.uniform(-4,4):.1f} {y0+L:.1f}Q{mx+w*.8:.1f} {y0+L*.5:.1f} {mx+w:.1f} {y0:.1f}Z"/>'
    c = blob(0, -400, 720, 210, 11, 14, m["tree"]) + blob(-60, -455, 480, 130, 8, 9, m["tree2"])
    return f'<g transform="translate({x},{y}) scale({s*flip},{s})">{b}<g fill="{m["moss"]}">{moss}</g>{c}</g>'


def house(x, y, m):
    """Block ranch, 560 wide, base at y."""
    s = f'<path fill="{m["wall"]}" d="M0 -118H560V0H0Z"/><path fill="{m["wall2"]}" d="M0 -118H560V-102H0Z"/>'
    s += f'<path fill="{m["roof"]}" d="M-26 -114L36 -186H520L590 -114Z"/><path fill="{m["roof2"]}" d="M-26 -122H590V-110H-26Z"/>'
    for wx in (60, 210):
        s += f'<path fill="{C["iron_mid"]}" d="M{wx} -86H{wx+76}V-34H{wx}Z"/>'
        for k in range(4):
            s += f'<path fill="{C["lake_light"]}" opacity=".8" d="M{wx+4} {-82+k*12.5}H{wx+72}V{-75+k*12.5}H{wx+4}Z"/>'
        for sx in (wx - 22, wx + 80):
            s += f'<path fill="{C["shutter"]}" d="M{sx} -90H{sx+18}V-30H{sx}Z"/>'
    s += f'<path fill="{C["flag"]}" d="M338 -92H380V0H338Z"/><circle cx="346" cy="-44" r="3" fill="{C["stucco"]}"/>'
    s += f'<path fill="{C["iron_mid"]}" d="M412 -92H530V0H412Z"/><path fill="{C["lake_light"]}" d="M418 -86H468V-4H418ZM474 -86H524V-4H474Z"/>'
    return f'<g transform="translate({x},{y})">{s}</g>'


def bush(x, y, w, m, seed):
    r = random.Random(seed)
    s = ""
    for i in range(13):
        a = math.radians(188 + i * 13.6)
        L = w * r.uniform(.42, .6)
        ex, ey = x + L * math.cos(a), y + L * math.sin(a) * 1.05
        nx, ny = -math.sin(a) * w * .045, math.cos(a) * w * .045
        s += f'<path fill="{m["tree2"] if i % 2 else m["tree"]}" d="M{x-nx:.1f} {y-ny:.1f}L{ex:.1f} {ey:.1f}L{x+nx:.1f} {y+ny:.1f}Z"/>'
    return s


def cloud(x, y, w, col):
    return (f'<path fill="{col}" d="M{x} {y}h{w}a{w*.07} {w*.07} 0 0 0 0 {-w*.14}h{-w*.05}a{w*.17} {w*.17} 0 0 0 {-w*.3} {-w*.11}'
            f'a{w*.2} {w*.2} 0 0 0 {-w*.37} {w*.04}h{-w*.28}a{w*.105} {w*.105} 0 0 0 0 {w*.21}Z"/>')


def planted(x, y, m, k=.95):
    """The lot stake driven into the yard, with kicked-up soil at its foot."""
    w = STAKE_W
    lath = stake(74, simple=True).replace(f"V{0}L{w*.5} {74}L0 {0}Z", "V0H0Z")
    return (f'<g transform="translate({x},{y}) scale({k})"><path fill="{m["shadow"]}" d="M-30 6L320 26L330 40L-10 22Z"/>{lath}'
            f'<path fill="{C["pine_deep"]}" d="M72 -336H92V-284H72ZM72 -212H92V0H72Z"/><path fill="{C["flag_deep"]}" opacity=".75" d="M72 -284H100V-212H72Z"/>'
            f'<path fill="none" stroke="{C["pine_deep"]}" stroke-width="4" stroke-linecap="round" opacity=".55" d="M24 -186C28 -130 20 -80 25 -34M48 -190C44 -140 53 -106 49 -56"/>'
            f'<path fill="{m["shadow"]}" d="M-34 14Q-22 -14 4 -10Q16 -26 40 -14Q62 -28 84 -10Q112 -12 128 14Q46 30 -34 14Z"/></g>')


def shed(x, y, m, w=520):
    """The shed that blocks the lake. Centered on x, base at y."""
    R, RD = "#A8431F", "#7C2E14"
    s = f'<path fill="#EEF0E4" d="M0 -230H{w}V0H0Z"/>'
    for i in range(1, 26):
        s += f'<path fill="#C9D2C6" d="M{i*w/26:.1f} -230h3V0h-3Z"/>'
    s += f'<path fill="{RD}" d="M-34 -222L22 -286H{w-22}L{w+34} -222Z"/><path fill="{R}" d="M-34 -232H{w+34}V-214H-34Z"/>'
    for i in range(1, 17):
        s += f'<path stroke="{R}" stroke-width="4" d="M{22+(w-44)*i/17:.1f} -286L{-34+(w+68)*i/17:.1f} -224"/>'
    s += f'<path fill="{R}" d="M0 -18H{w}V0H0ZM0 -214h12V0H0ZM{w-12} -214h12V0h-12Z"/>'
    for dx, f in ((w/2-112, 1), (w/2+4, -1)):
        s += (f'<g transform="translate({dx},0)"><path fill="#DDE2D4" d="M0 -184H108V-6H0Z"/><path fill="none" stroke="{R}" stroke-width="11" d="M5.5 -178.5H102.5V-11.5H5.5Z'
              + ("M8 -176L100 -14" if f > 0 else "M100 -176L8 -14") + '"/></g>')
    s += f'<path fill="{C["iron"]}" d="M{w/2-12} -108h7v28h-7ZM{w/2+9} -108h7v28h-7Z"/>'
    return f'<g transform="translate({x-w/2},{y})"><path fill="{m["shadow"]}" opacity=".6" d="M-50 0H{w+50}L{w+80} 26H-20Z"/>{s}</g>'


def doorway(mode="day", blocked=True):
    """The view from the slider, 1600x900. blocked=True is purchase day; False is after the shed comes down."""
    m = MODES[mode]
    g = f'<g transform="translate(-320,110)">{world(mode, False, False, False, False)}</g>'
    path = f'<path fill="{C["slab"]}" d="M700 756H900L980 900H620Z"/>'
    for y in (786, 822, 862):
        path += f'<rect x="600" y="{y}" width="400" height="4" fill="{m["sand"]}"/>'
    g += path + bush(410, 772, 210, m, 21) + bush(1200, 768, 190, m, 22)
    if blocked:
        g += shed(800, 756, m) + bush(500, 786, 170, m, 23) + bush(1110, 786, 160, m, 24)
    I = "#0C2A2A"
    R = lambda x, y, w, h, c, o=1: f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}"' + (f' opacity="{o}"' if o != 1 else "") + "/>"
    f = R(-900, 0, 3400, 120, I) + R(-900, 0, 1170, 900, I) + R(1330, 0, 1170, 900, I) + R(-900, 812, 3400, 90, I)
    f += f'<path fill="#0F3634" d="M0 900L270 812H1330L1600 900Z"/><path fill="{m["sand"]}" opacity=".45" d="M282 812H1318L1420 900H180Z"/>'
    f += R(254, 104, 1092, 16, C["shutter"]) + R(254, 104, 16, 708, C["shutter"]) + R(1330, 104, 16, 708, C["shutter"])
    f += R(270, 120, 10, 692, C["iron"]) + R(1320, 120, 10, 692, C["iron"]) + R(270, 120, 1060, 8, C["iron"]) + R(270, 804, 1060, 8, C["iron"])
    f += R(624, 128, 14, 676, C["iron"]) + R(612, 456, 9, 72, C["slab"])
    f += f'<path fill="{C["stucco"]}" opacity=".13" d="M300 804L470 128H560L390 804ZM430 804L600 128H624V180L468 804Z"/>'
    return g + f


def world(mode="day", with_loader=True, with_house=True, with_stake=True, with_oak=True, lx=800, sx=330, palms=True, clouds=True, sun=(1120, 330, 1.0)):
    m = MODES[mode]
    L, R = -1600, 3600
    s = [f'<rect x="{L}" y="-1600" width="{R-L}" height="2100" fill="{m["sky"][0]}"/>']
    for i, y in enumerate((60, 190, 310)):
        s.append(f'<rect x="{L}" y="{y}" width="{R-L}" height="{480-y}" fill="{m["sky"][i+1]}"/>')
    sunx, suny, sk = sun
    s.append(f'<circle cx="{sunx}" cy="{suny}" r="{178*sk:.0f}" fill="{m["ring"]}" opacity=".7"/><circle cx="{sunx}" cy="{suny}" r="{124*sk:.0f}" fill="{m["sun"]}"/>')
    for x, y, w in ((-900, 120, 420), (-120, 60, 330), (520, 170, 250), (1480, 110, 380), (2300, 60, 460)) if clouds else ():
        s.append(cloud(x, y, w, m["cloud"]))
    # far shore
    r = random.Random(3)
    x, trees = L, ""
    while x < R:
        rad = r.uniform(10, 27)
        trees += f'<circle cx="{x:.0f}" cy="{468 - rad*.45:.0f}" r="{rad:.0f}"/>'
        x += rad * r.uniform(.8, 1.5)
    s.append(f'<g fill="{m["far"]}">{trees}</g>')
    s.append(f'<rect x="{L}" y="462" width="{R-L}" height="12" fill="{m["far2"]}"/>')
    s.append(f'<rect x="{L}" y="472" width="{R-L}" height="120" fill="{m["lake"]}"/>')
    for i in range(90):
        x, y = r.uniform(L, R), r.uniform(482, 566)
        w = r.uniform(24, 90) * (.5 + (y - 482) / 90)
        s.append(f'<rect x="{x:.0f}" y="{y:.0f}" width="{w:.0f}" height="{2+ (y-482)/40:.1f}" fill="{m["glint"]}" opacity=".75"/>')
    for k in range(9):  # sun path on the water
        w = 170 - k * 9 + (k % 2) * 34
        s.append(f'<rect x="{sunx-w/2:.0f}" y="{480+k*10}" width="{w}" height="5" fill="{m["sun"]}" opacity=".9"/>')
    # lawn and yard
    s.append(f'<path fill="{m["lawn2"]}" d="M{L} 566Q400 548 1100 572T{R} 560V700H{L}Z"/>')
    s.append(f'<path fill="{m["lawn"]}" d="M{L} 588Q500 574 1300 596T{R} 586V760H{L}Z"/>')
    for x, h, sd, ln in (((610, 330, 2, 16), (690, 260, 5, -14)) if palms else ()) + ((2150, 360, 7, 24), (-420, 340, 9, -20), (2560, 280, 3, -10)):
        s.append(palm(x, 604, h, m, sd, ln))
    if with_house:
        s.append(house(-60, 622, m))
        for x, w, sd in ((-70, 90, 1), (190, 70, 2), (520, 96, 3)):
            s.append(bush(x, 628, w, m, sd))
    if with_oak:
        s.append(oak(1660, 640, m, 1.12))
    for x, w, sd in ((1500, 120, 6), (1840, 150, 7), (2380, 130, 8), (-640, 140, 9)):
        s.append(bush(x, 648, w, m, sd))
    s.append(f'<path fill="{m["sand"]}" d="M{L} 660Q300 628 900 640T{R} 652V2200H{L}Z"/>')
    s.append(f'<path fill="{m["sand2"]}" d="M{L} 940Q200 900 1000 930T{R} 920V2200H{L}Z"/>')
    for i in range(150):
        x, y = r.uniform(L, R), r.uniform(668, 1500)
        w = r.uniform(10, 40) * (y / 800)
        s.append(f'<rect x="{x:.0f}" y="{y:.0f}" width="{w:.0f}" height="{w*.13:.1f}" rx="{w*.06:.1f}" fill="{m["shadow"]}" opacity=".45"/>')
    # tread marks running left behind the machine
    if with_loader:
        for ty, k in ((806, 1.0), (838, 1.12)):
            for i in range(46):
                x = lx + 40 - i * 34 * k
                y = ty + (i / 46) ** 2 * 60
                s.append(f'<path fill="{m["shadow"]}" d="M{x:.0f} {y:.0f}h{17*k:.0f}l-7 {11*k:.0f}h{-17*k:.0f}Z"/>')
        # mound ahead
        s.append(f'<path fill="{C["soil_deep"]}" d="M{lx+560} 846Q{lx+660} 700 {lx+760} 692Q{lx+850} 690 {lx+1010} 846Z"/>')
        s.append(f'<path fill="{C["soil"]}" d="M{lx+560} 846Q{lx+660} 700 {lx+760} 692Q{lx+800} 760 {lx+770} 846Z"/>')
        s.append(f'<ellipse cx="{lx+250}" cy="838" rx="300" ry="17" fill="{m["shadow"]}"/>')
        s.append(f'<g transform="translate({lx},838) scale(1.06)">{loader()}</g>')
    if with_stake:
        s.append(planted(sx, 908, m))
    return "".join(s)


# ---- App icon and favicon ----------------------------------------------------
def tile(r=0, m=0, S=1024, simple=False, safe=1.0):
    """Icon art: 17 standing on the yard, stake point showing in the cut below grade."""
    inner = S - 2 * m
    k = inner / 1024
    n, w = seventeen(C["stucco"], simple=simple, depth=150)
    span = w + 118
    sc = 1.78 * safe if not simple else 2.0
    ox = 512 - span * sc / 2 + 118 * sc
    gy = 712 + (1 - safe) * -60
    art = (f'<rect width="1024" height="1024" fill="{C["jade"]}"/>'
           + ("" if simple else f'<circle cx="760" cy="330" r="300" fill="#1B7068"/>')
           + f'<rect y="{gy-70}" width="1024" height="80" fill="{C["lake_light"] if not simple else C["jade"]}"/>'
           + ("" if simple else f'<path fill="{C["stucco"]}" opacity=".75" d="M96 {gy-46}h120v9H96ZM250 {gy-24}h90v9h-90ZM820 {gy-50}h130v9H820ZM880 {gy-26}h70v9h-70Z"/>')
           + f'<rect y="{gy}" width="1024" height="{1024-gy}" fill="{C["soil"]}"/><rect y="{gy}" width="1024" height="34" fill="{C["sand"]}"/>'
           + ("" if simple else f'<g fill="{C["soil_deep"]}"><rect x="90" y="{gy+110}" width="110" height="18" rx="9"/><rect x="770" y="{gy+90}" width="150" height="18" rx="9"/><rect x="640" y="{gy+190}" width="120" height="18" rx="9"/><rect x="170" y="{gy+210}" width="150" height="18" rx="9"/></g>')
           + f'<g transform="translate({ox:.1f},{gy}) scale({sc})">{n}</g>')
    cid = f"c{int(r*1000)}{m}{int(simple)}"
    return (f'<defs><clipPath id="{cid}"><rect x="{m}" y="{m}" width="{inner}" height="{inner}" rx="{r*inner:.1f}"/></clipPath></defs>'
            f'<g clip-path="url(#{cid})"><g transform="translate({m},{m}) scale({k})">{art}</g></g>')


def favicon():
    """32 px and below: numerals only, no lake, no grain."""
    n, w = seventeen(C["stucco"], simple=True, depth=78)
    k = .92
    return (f'<rect width="512" height="512" rx="88" fill="{C["jade"]}"/><path fill="{C["soil"]}" d="M0 412H512V424A88 88 0 0 1 424 512H88A88 88 0 0 1 0 424Z"/>'
            f'<g transform="translate({256-(w+118)*k/2+118*k:.1f},412) scale({k},1.12)">{n}</g>')
