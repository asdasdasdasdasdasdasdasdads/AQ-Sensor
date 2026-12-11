#!/usr/bin/env python3
"""
Approximate previews of the firmware's main screens and settings page.

Mirrors the layout code in firmware/AirQualityMonitor/ui_*.ino (same fonts,
coordinates and colours) so text fit and overall look can be checked without
the hardware. Not pixel-exact: the board's anti-aliasing differs slightly.

Usage:  python3 tools/preview.py <out dir>
"""
import math
import os
import re
import struct
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
FW = os.path.join(HERE, "..", "firmware", "AirQualityMonitor")
SS = 3  # supersampling for shapes

# ---------------------------------------------------------------- fonts
_font_cache = {}


def vlw(name):
    if name in _font_cache:
        return _font_cache[name]
    prefix = name[0].lower()
    hfile = {"g": "fonts_glance.h", "h": "fonts_halo.h", "d": "fonts_daylight.h"}[prefix]
    src = open(os.path.join(FW, hfile)).read()
    m = re.search(r"FONT_%s\[\d+\] = \{(.*?)\};" % name, src, re.S)
    data = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})", m.group(1)))
    n, _, size, _, asc, desc = struct.unpack(">6i", data[:24])
    glyphs, off = {}, 24 + n * 28
    for i in range(n):
        code, h, w, adv, dy, dx, _ = struct.unpack(">7i", data[24 + i * 28:52 + i * 28])
        glyphs[code] = (h, w, adv, dy, dx, off)
        off += w * h
    max_asc = max([asc] + [g[3] for g in glyphs.values()])
    max_desc = max([desc] + [g[0] - g[3] for g in glyphs.values()])
    f = dict(data=data, glyphs=glyphs, asc=max_asc, desc=max_desc, size=size)
    _font_cache[name] = f
    return f


ROLE = {
    "glance": dict(HEAD_L="G_HEAD72", HEAD_M="G_HEAD50", TITLE="G_TITLE", TIME="G_TIME", VAL="G_VAL", SUB="G_SUB",
                   BODY="G_BODY", BODYB="G_BODYB", LABEL="G_LABEL", LABELB="G_LABELB", SMALL="G_SMALL", SCALE="G_SMALL", PILL="G_BODYB"),
    "halo": dict(HEAD_L="H_STATUS54", HEAD_M="H_STATUS40", TITLE="H_TITLE", TIME="H_TIME", VAL="H_VAL", SUB="H_MED",
                 BODY="H_BODY", BODYB="H_BODYB", LABEL="H_LABEL", LABELB="H_LABEL", SMALL="H_TINY", SCALE="H_TINY", PILL="H_BODYB"),
    "daylight": dict(HEAD_L="D_TITLE", HEAD_M="D_TITLE", TITLE="D_TITLE", TIME="D_TIME", VAL="D_VAL", SUB="D_ADVICE",
                     BODY="D_BODY", BODYB="D_BODYB", LABEL="D_MED", LABELB="D_LABEL", SMALL="D_LABEL", SCALE="D_SCALE", PILL="D_PILL"),
}

MISSING = set()


def text_width(font, s):
    w = 0
    for ch in s:
        g = font["glyphs"].get(ord(ch))
        if g is None:
            MISSING.add((ch, font["size"]))
            w += font["size"] // 3
        else:
            w += g[2]
    return w


def rgb(c):
    return ((c >> 16) & 255, (c >> 8) & 255, c & 255)


def draw_text(img, font, s, x, y, colour, datum="top_left"):
    """datum like LovyanGFX: top/middle/bottom/baseline + left/center/right."""
    w = text_width(font, s)
    v, hz = datum.split("_")
    if hz == "center":
        x -= w // 2
    elif hz == "right":
        x -= w
    if v == "top":
        base = y + font["asc"]
    elif v == "middle":
        base = y + (font["asc"] - font["desc"]) // 2 if False else y + (font["asc"] + font["desc"]) // 2 - font["desc"]
    elif v == "bottom":
        base = y - font["desc"]
    else:
        base = y
    col = Image.new("RGB", (1, 1), rgb(colour))
    for ch in s:
        g = font["glyphs"].get(ord(ch))
        if g is None:
            x += font["size"] // 3
            continue
        h, gw, adv, dy, dx, off = g
        if gw * h:
            mask = Image.frombytes("L", (gw, h), font["data"][off:off + gw * h])
            img.paste(col.resize((gw, h)), (x + dx, base - dy), mask)
        x += adv
    return w


# ---------------------------------------------------------------- colours (port of makePal)
def blend(a, b, t):
    ca, cb = rgb(a), rgb(b)
    r = [int(ca[i] * t + cb[i] * (1 - t)) for i in range(3)]
    return (r[0] << 16) | (r[1] << 8) | r[2]


def make_pal(style, dark, level):
    p = {}
    lv = max(level, 0)
    if style == "glance":
        BG = [0x0E2620, 0x2B220B, 0x341416] if dark else [0xE4F3EA, 0xFAF0D7, 0xFBE4E2]
        CH = [0x173A30, 0x40331A, 0x4A1F22] if dark else [0xF6FBF8, 0xFFFAEE, 0xFFF5F4]
        AC = [0x6EE7B7, 0xFCD34D, 0xFCA5A5] if dark else [0x1C7A4A, 0x8C5B00, 0xB42318]
        ZN = [0x6EE7B7, 0xFCD34D, 0xFCA5A5] if dark else [0x2E9E62, 0xD99A1E, 0xD64B3F]
        p.update(bg=BG[lv], card=CH[lv], text=0xF7FAF8 if dark else 0x17201C)
        p["accent"] = blend(p["text"], p["bg"], 0.6) if level < 0 else AC[lv]
        p["border"] = p["card"]
        p["zone"], p["word"] = ZN, AC
        p["dim"] = 0.25 if dark else 0.3
        p["knobFill"] = 0xF7FAF8 if dark else 0xFFFFFF
        p["knobStroke"] = p["bg"] if dark else p["text"]
    elif style == "halo":
        p.update(bg=0x0B1020 if dark else 0xF5F7FB, card=0x161E31 if dark else 0xE6EBF3,
                 text=0xF1F5F9 if dark else 0x0F172A, border=0x161E31 if dark else 0xE3E8F0)
        p["zone"] = [0x34D399, 0xFBBF24, 0xF87171] if dark else [0x10B981, 0xF59E0B, 0xEF4444]
        p["word"] = p["zone"] if dark else [0x047857, 0xB45309, 0xB91C1C]
        p["accent"] = p["word"][lv]
        p["dim"] = 0.25
        p["knobFill"], p["knobStroke"] = p["text"], p["bg"]
    else:
        p.update(bg=0x161616 if dark else 0xECE8DF, card=0x212121 if dark else 0xF7F5F0,
                 border=0x2E2E2E if dark else 0xDCD6CA, text=0xEEEBE5 if dark else 0x1C1B19)
        K = [0x5FB883, 0xE6AD45, 0xE46F57] if dark else [0x3C8D5A, 0xD69E2E, 0xC2452D]
        p["zone"] = K
        p["word"] = [0x5FB883, 0xE6AD45, 0xE8806A] if dark else [0x2F7A4B, 0x9A6211, 0xB83A26]
        p["pillBg"] = K if dark else [0x2F7A4B, 0xE3A23B, 0xB83A26]
        p["pillFg"] = [0x0F1A13, 0x1A1406, 0x1A0D09] if dark else [0xFFFFFF, 0x1C1B19, 0xFFFFFF]
        p["accent"] = p["word"][lv]
        p["dim"] = 0.22 if dark else 0.28
        p["knobFill"], p["knobStroke"] = p["card"], p["text"]
    if style != "daylight":
        p["pillBg"], p["pillFg"] = p["zone"], [p["bg"]] * 3
    p["sub"] = (0x94A3B8 if dark else 0x526075) if style == "halo" else \
        (0xA9A49B if dark else 0x5B574F) if style == "daylight" else blend(p["text"], p["bg"], 0.8)
    p["faint"] = (0x7C8BA1 if dark else 0x6B7689) if style == "halo" else \
        (0x8E897F if dark else 0x7A746A) if style == "daylight" else blend(p["text"], p["bg"], 0.62)
    p["advice"] = (0xCBD5E1 if dark else 0x334155) if style == "halo" else \
        (0xCFCAC1 if dark else 0x3A3833) if style == "daylight" else blend(p["text"], p["bg"], 0.88)
    p["btn"], p["btnText"] = p["card"], p["text"]
    p["accentBg"] = 0x2563EB if style == "halo" else (p["accent"] if style == "glance" else p["text"])
    p["accentFg"] = 0xFFFFFF if style == "halo" else p["bg"]
    return p


# ---------------------------------------------------------------- shapes (supersampled)
class Canvas:
    def __init__(self, bg):
        self.img = Image.new("RGB", (800, 480), rgb(bg))
        self.hi = Image.new("RGBA", (800 * SS, 480 * SS), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.hi)

    def flush(self):
        small = self.hi.resize((800, 480), Image.LANCZOS)
        self.img.paste(small, (0, 0), small)
        self.hi = Image.new("RGBA", (800 * SS, 480 * SS), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.hi)

    def rrect(self, x, y, w, h, r, c):
        self.d.rounded_rectangle([x * SS, y * SS, (x + w) * SS - 1, (y + h) * SS - 1], r * SS, fill=rgb(c))

    def circle(self, x, y, r, c):
        self.d.ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS], fill=rgb(c))

    def arc(self, cx, cy, r, a0, a1, width, c):
        n = max(2, int(math.ceil(abs(a1 - a0) * r / 3)))
        pts = [((cx + r * math.cos(a0 + (a1 - a0) * i / n)) * SS, (cy - r * math.sin(a0 + (a1 - a0) * i / n)) * SS)
               for i in range(n + 1)]
        self.d.line(pts, fill=rgb(c), width=int(width * SS), joint="curve")
        for px, py in (pts[0], pts[-1]):
            rr = width * SS / 2
            self.d.ellipse([px - rr, py - rr, px + rr, py + rr], fill=rgb(c))

    def line(self, pts, width, c):
        self.d.line([(x * SS, y * SS) for x, y in pts], fill=rgb(c), width=max(1, int(width * SS)), joint="curve")


# ---------------------------------------------------------------- data + logic mirrors
METRICS = {  # decimals, band, a, b, c, d, gLo, gHi
    "co2": (0, False, 1000, 1500, 0, 0, 400, 2000), "pm": (1, False, 15, 35, 0, 0, 0, 75),
    "temp": (1, True, 18, 24, 16, 26, 10, 30), "rh": (0, True, 40, 60, 30, 70, 0, 100),
    "voc": (0, False, 150, 250, 0, 0, 0, 500), "nox": (0, False, 20, 150, 0, 0, 0, 300),
}
SHOW = ["co2", "pm", "voc", "nox", "temp", "rh"]
SHORT = {"co2": "CO₂", "pm": "PM2.5", "voc": "VOC", "nox": "NOx", "temp": "Temp.", "rh": "Wilgotność"}
LONG = {"co2": "CO₂", "pm": "PM2.5", "voc": "Indeks VOC", "nox": "Indeks NOx", "temp": "Temperatura", "rh": "Wilgotność"}
UNIT = {"co2": "ppm", "pm": "µg/m³", "voc": "indeks", "nox": "indeks", "temp": "°C", "rh": "%"}


def level(m, v):
    dec, band, a, b, c, d, lo, hi = METRICS[m]
    if band:
        return 0 if a <= v <= b else 1 if c <= v <= d else 2
    return 0 if v <= a else 1 if v <= b else 2


def word(m, v):
    if m == "temp":
        return "Zimno" if v < 16 else "Chłodno" if v < 18 else "Dobrze" if v <= 24 else "Ciepło" if v <= 26 else "Gorąco"
    if m == "rh":
        return "Sucho" if v < 40 else "Dobrze" if v <= 60 else "Wilgotno"
    return ["Dobrze", "Średnio", "Źle"][level(m, v)]


def fmt(m, v):
    dec = METRICS[m][0]
    if m == "pm" and v >= 10:
        dec = 0
    return ("%.*f" % (dec, v)).replace(".", ",")


def upper(s):
    return s.upper()


def dial(cv, cx, cy, r, width, m, v, bg, pal):
    dec, band, a, b, c, d, lo, hi = METRICS[m]
    if band:
        zs, zl = [lo, c, a, b, d, hi], [2, 1, 0, 1, 2]
    else:
        zs, zl = [lo, a, b, hi], [0, 1, 2]
    at = len(zl) - 1
    for i in range(len(zl)):
        if v < zs[i + 1]:
            at = i
            break
    inset = (width / 2 + 1) / r
    for pass_ in (0, 1):
        for i in range(len(zl)):
            active = i == at
            if (pass_ == 0) == active:
                continue
            t0, t1 = (zs[i] - lo) / (hi - lo), (zs[i + 1] - lo) / (hi - lo)
            a0, a1 = math.pi * (1 - t0) - inset, math.pi * (1 - t1) + inset
            if a0 <= a1:
                mid = (a0 + a1) / 2
                a0, a1 = mid + 0.001, mid - 0.001
            col = pal["zone"][zl[i]] if active else blend(pal["zone"][zl[i]], bg, pal["dim"])
            cv.arc(cx, cy, r, a0, a1, width, col)
    t = min(1, max(0, (v - lo) / (hi - lo)))
    ang = math.pi * (1 - t)
    kx, ky, kr = cx + r * math.cos(ang), cy - r * math.sin(ang), width * 0.8
    cv.circle(kx, ky, kr, pal["knobStroke"])
    cv.circle(kx, ky, kr - 2.5, pal["knobFill"])


def gear(cv, x, y, pal, btn, border):
    if border != btn:
        cv.rrect(x - 1, y - 1, 50, 50, 15, border)
    cv.rrect(x, y, 48, 48, 14, btn)
    cx, cy = x + 24, y + 24
    for i in range(8):
        a = i * math.pi / 4
        cv.line([(cx + 7 * math.cos(a), cy + 7 * math.sin(a)), (cx + 11 * math.cos(a), cy + 11 * math.sin(a))], 4.8, pal["text"])
    cv.circle(cx, cy, 9, pal["text"])
    cv.circle(cx, cy, 4, btn)


SCEN = {
    "good": dict(v={"co2": 612, "pm": 3.1, "voc": 92, "nox": 1, "temp": 21.4, "rh": 47}, stage="good"),
    "worse": dict(v={"co2": 2140, "pm": 4.9, "voc": 162, "nox": 2, "temp": 23.3, "rh": 61}, stage="worse"),
    "fair": dict(v={"co2": 1180, "pm": 4.0, "voc": 118, "nox": 1, "temp": 22.1, "rh": 52}, stage="fair"),
}
COPY = {
    ("good", False): ("Świeże powietrze", "Wszystkie odczyty są dobre. Nic nie trzeba robić."),
    ("fair", False): ("Robi się duszno", "Poziom CO₂ rośnie. Wkrótce otwórz okno."),
    ("worse", False): ("Otwórz okno teraz", "CO₂ rośnie od kwadransa. Przewietrz pokój."),
    ("good", True): ("Świeżo jak w Zakopanem", "Czysto jak łza. Tylko tego nie spierdolcie."),
    ("fair", True): ("Niech to szlag, duszno", "Uchyl okno, zanim będzie jak w autobusie w lipcu."),
    ("worse", True): ("DO KURWY NĘDZY, OTWÓRZ TE JEBANE OKNO!", "Wciąż źle od kwadransa. Ile można?!"),
}
ADVICE = {"good": "Powietrze jest świeże", "fair": "Robi się duszno. Wkrótce otwórz okno",
          "worse": "Wciąż źle. Otwórz okno teraz!"}
AIRWORD = {"good": "Świeże", "fair": "Duszno", "worse": "Zaduch"}


def overall(vals):
    return max(level(m, vals[m]) for m in ("co2", "pm", "voc", "nox"))


def wrap(font, text, maxw, maxlines):
    lines, line = [], ""
    for w in text.split(" "):
        t = (line + " " + w) if line else w
        if line and text_width(font, t) > maxw:
            lines.append(line)
            line = w
            if len(lines) == maxlines:
                return lines
        else:
            line = t
    if line and len(lines) < maxlines:
        lines.append(line)
    return lines


# ---------------------------------------------------------------- screens
def glance(dark, scen, rude=False):
    s = SCEN[scen]
    vals, lv = s["v"], overall(s["v"])
    pal = make_pal("glance", dark, lv)
    F = {k: vlw(v) for k, v in ROLE["glance"].items()}
    cv = Canvas(pal["bg"])
    gear(cv, 728, 22, pal, pal["card"], pal["card"])
    for i, m in enumerate(SHOW):
        x, y = 30 + i * 125, 304
        ring = lv > 0 and m == "co2"
        if ring:
            cv.rrect(x, y, 115, 152, 16, pal["accent"])
            cv.rrect(x + 2, y + 2, 111, 148, 14, pal["card"])
        else:
            cv.rrect(x, y, 115, 152, 16, pal["card"])
        dial(cv, x + 57.5, y + 80, 38, 7, m, vals[m], pal["card"], pal)
        cv.circle(x + 0, y, 0, pal["card"])
    cv.circle(28 + 6, 76 + 0, 0, pal["bg"])
    cv.flush()
    img = cv.img
    # top bar
    x = 28
    x += draw_text(img, F["TIME"], "14:32", x, 22 + 24, pal["text"], "middle_left") + 12
    draw_text(img, F["BODY"], "czwartek, 11 grudnia", x, 22 + 25, pal["sub"], "middle_left")
    draw_text(img, F["BODY"], "8° na zewnątrz  ·  Pyłki: niskie", 28 + 684, 22 + 25, pal["sub"], "middle_right")
    # hero
    head, sub = COPY[(s["stage"], rude)]
    wordtxt = upper(AIRWORD[s["stage"]])
    W = 744
    hf, hl = "HEAD_L", [head]
    if text_width(F["HEAD_L"], head) > W:
        hf = "HEAD_M"
        if text_width(F["HEAD_M"], head) > W:
            hl = wrap(F["HEAD_M"], head, W, 2)
    lineH = 74 if hf == "HEAD_L" else 54
    sf = "BODY" if text_width(F["SUB"], sub) > W else "SUB"
    total = 18 + 12 + len(hl) * lineH + 12 + 28
    top = 76 + max(0, (224 - total) // 2)
    cv2 = Canvas(0)
    cv2.circle(28 + 6, top + 9, 6, pal["accent"])
    cv2.flush()
    img.paste(cv2.img, (0, 0), cv2.img.convert("L").point(lambda p: 255 if p else 0))
    draw_text(img, F["LABELB"], wordtxt, 28 + 22, top + 9, pal["accent"], "middle_left")
    for i, l in enumerate(hl):
        draw_text(img, F[hf], l, 28, top + 30 + i * lineH, pal["text"])
    draw_text(img, F[sf], sub, 28, top + 30 + len(hl) * lineH + 12, pal["advice"])
    # chips text
    for i, m in enumerate(SHOW):
        x, y = 30 + i * 125, 304
        v = vals[m]
        l = level(m, v)
        draw_text(img, F["LABEL"], SHORT[m], x + 12, y + 10, pal["sub"])
        val, unit = fmt(m, v), UNIT[m]
        vw, uw = text_width(F["VAL"], val), text_width(F["SMALL"], unit)
        x0 = x + (115 - (vw + 4 + uw)) // 2
        draw_text(img, F["VAL"], val, x0, y + 114, pal["text"], "baseline_left")
        draw_text(img, F["SMALL"], unit, x0 + vw + 4, y + 114, pal["sub"], "baseline_left")
        w = word(m, v)
        ww = text_width(F["SMALL"], w)
        x1 = x + (115 - (6 + 5 + ww)) // 2
        ImageDraw.Draw(img).ellipse([x1, y + 131, x1 + 6, y + 137], fill=rgb(pal["zone"][l]))
        draw_text(img, F["SMALL"], w, x1 + 11, y + 134, pal["word"][l], "middle_left")
        if vw + 4 + uw > 111 or 6 + 5 + ww > 111:
            print(f"  ! glance chip overflow: {m} {val} {unit} / {w}")
    return img


def halo(dark, scen):
    s = SCEN[scen]
    vals, lv = s["v"], overall(s["v"])
    pal = make_pal("halo", dark, lv)
    F = {k: vlw(v) for k, v in ROLE["halo"].items()}
    cv = Canvas(pal["bg"])
    cx, cy = 24 + 140, 99 + 140
    cv.arc(cx, cy, 104, 0, 2 * math.pi, 16, pal["border"])
    for k, (m, cc) in enumerate(zip(("co2", "pm", "voc", "nox"), (315, 45, 135, 225))):
        c = math.radians(90 - cc)
        cv.arc(cx, cy, 104, c + math.radians(37), c - math.radians(37), 16, pal["zone"][level(m, vals[m])])
    gear(cv, 332 + 444 - 48, 24, pal, pal["card"], pal["card"])
    for i, m in enumerate(SHOW):
        y = 72 + i * 64
        l = level(m, vals[m])
        # sparkline
        pts = []
        for j in range(60):
            t = j / 59
            base = {"co2": 640, "pm": 4, "voc": 100, "nox": 1.4, "temp": 20.6, "rh": 49}[m]
            amp = {"co2": 70, "pm": 1.5, "voc": 18, "nox": 0.6, "temp": 0.9, "rh": 4}[m]
            v = base + amp * (0.6 * math.sin(0.7 * j / 2.5 + i) + 0.4 * math.sin(0.23 * j / 2.5 + 2 * i)) + (vals[m] - base) * t ** 3
            pts.append(v)
        lo, hi = min(pts), max(pts)
        sx0, sy0 = 332 + 444 - 132, y + 12
        P = [(sx0 + 4 + (124) * j / 59, sy0 + 36 - (p - lo) / ((hi - lo) or 1) * 32) for j, p in enumerate(pts)]
        cv.line(P, 2, pal["zone"][l])
        cv.circle(P[-1][0], P[-1][1], 3, pal["zone"][l])
    cv.flush()
    img = cv.img
    d = ImageDraw.Draw(img)
    x = 24 + draw_text(img, F["TIME"], "14:32", 24, 24 + 22, pal["text"], "middle_left") + 12
    draw_text(img, F["SUB"], "czw. 11 gru", x, 24 + 26, pal["sub"], "middle_left")
    draw_text(img, F["SMALL"], "CO₂", 26, 105, pal["sub"])
    draw_text(img, F["SMALL"], "PM2.5", 302, 105, pal["sub"], "top_right")
    draw_text(img, F["SMALL"], "VOC", 302, 99 + 274, pal["sub"], "bottom_right")
    draw_text(img, F["SMALL"], "NOx", 26, 99 + 274, pal["sub"], "bottom_left")
    wtxt = AIRWORD[s["stage"]]
    wf = "HEAD_L" if text_width(F["HEAD_L"], wtxt) <= 176 else "HEAD_M"
    wordH = 54 if wf == "HEAD_L" else 40
    al = wrap(F["SUB"], ADVICE[s["stage"]], 160, 3)
    total = wordH + 8 + len(al) * 20
    top = cy - total // 2
    draw_text(img, F[wf], wtxt, cx, top, pal["word"][lv], "top_center")
    for i, l in enumerate(al):
        draw_text(img, F["SUB"], l, cx, top + wordH + 8 + i * 20, pal["advice"], "top_center")
    draw_text(img, F["SMALL"], "NA ZEWNĄTRZ", 24, 412, pal["sub"])
    draw_text(img, F["BODY"], "8°  ·  PM2.5: 6  ·  Pyłki niskie", 24, 430, pal["text"])
    if text_width(F["BODY"], "8°  ·  PM2.5: 6  ·  Pyłki niskie") > 280:
        print("  ! halo outdoor line too wide")
    draw_text(img, F["SMALL"], "Teraz", 332, 24 + 26, pal["faint"], "middle_left")
    draw_text(img, F["SMALL"], "Ostatnie 24 godziny", 332 + 444 - 62, 24 + 26, pal["faint"], "middle_right")
    for i, m in enumerate(SHOW):
        y = 72 + i * 64
        v = vals[m]
        l = level(m, v)
        lx = 332 + draw_text(img, F["LABEL"], LONG[m], 332, y + 14, pal["sub"], "middle_left") + 8
        d.ellipse([lx, y + 11, lx + 6, y + 17], fill=rgb(pal["zone"][l]))
        draw_text(img, F["LABEL"], word(m, v), lx + 14, y + 14, pal["word"][l], "middle_left")
        vx = 332 + draw_text(img, F["VAL"], fmt(m, v), 332, y + 54, pal["text"], "baseline_left") + 6
        if m not in ("voc", "nox"):
            draw_text(img, F["SUB"], UNIT[m], vx, y + 54, pal["sub"], "baseline_left")
        d.line([(332, y + 63), (776, y + 63)], fill=rgb(pal["border"]))
    return img


def daylight(dark, scen):
    s = SCEN[scen]
    vals, lv = s["v"], overall(s["v"])
    pal = make_pal("daylight", dark, lv)
    F = {k: vlw(v) for k, v in ROLE["daylight"].items()}
    cv = Canvas(pal["bg"])
    gear(cv, 22 + 708, 18 + 2, pal, pal["card"], pal["border"])
    wtxt = AIRWORD[s["stage"]]
    pw = text_width(F["PILL"], wtxt) + 36
    cv.rrect(22, 18 + 7, pw, 38, 19, pal["pillBg"][lv])
    for i, m in enumerate(SHOW):
        x, y = 22 + (i % 3) * 256, 84 + (i // 3) * 194
        cv.rrect(x, y, 244, 182, 18, pal["border"])
        cv.rrect(x + 1, y + 1, 242, 180, 17, pal["card"])
        dial(cv, x + 122, y + 152, 82, 10, m, vals[m], pal["card"], pal)
    cv.flush()
    img = cv.img
    x = 22 + 696
    x -= draw_text(img, F["TIME"], "14:32", x, 18 + 26, pal["text"], "middle_right") + 12
    r = "czw. 11 gru · 8°"
    draw_text(img, F["LABEL"], r, x, 18 + 27, pal["faint"], "middle_right")
    right_edge = x - text_width(F["LABEL"], r) - 16 - 22
    draw_text(img, F["PILL"], wtxt, 22 + pw // 2, 18 + 26, pal["pillFg"][lv], "middle_center")
    adv = ADVICE[s["stage"]]
    font = F["SUB"] if text_width(F["SUB"], adv) <= right_edge - pw - 14 else F["LABEL"]
    draw_text(img, font, adv, 22 + pw + 14, 18 + 26, pal["advice"], "middle_left")
    for i, m in enumerate(SHOW):
        x, y = 22 + (i % 3) * 256, 84 + (i // 3) * 194
        v = vals[m]
        l = level(m, v)
        draw_text(img, F["LABELB"], upper(SHORT[m]), x + 14, y + 13, pal["sub"])
        draw_text(img, F["LABELB"], upper(word(m, v)), x + 230, y + 13, pal["word"][l], "top_right")
        draw_text(img, F["VAL"], fmt(m, v), x + 122, y + 150, pal["text"], "baseline_center")
        draw_text(img, F["LABEL"], UNIT[m], x + 122, y + 169, pal["faint"], "baseline_center")
        lo, hi = METRICS[m][6], METRICS[m][7]
        draw_text(img, F["SCALE"], str(lo), x + 30, y + 174, pal["faint"], "baseline_left")
        draw_text(img, F["SCALE"], str(hi), x + 214, y + 174, pal["faint"], "baseline_right")
    return img


def settings(style, dark):
    pal = make_pal(style, dark, 0)
    F = {k: vlw(v) for k, v in ROLE[style].items()}
    cv = Canvas(pal["bg"])
    cv.rrect(624, 16, 160, 56, 14, pal["accentBg"])
    cv.rrect(16, 84, 240, 48, 14, pal["accentBg"])
    cv.rrect(264, 84, 300, 48, 14, pal["btn"])
    labels = [["Wygląd: Glance", "Motyw: auto"], ["Język: polski", "Noc: 23:00–07:00"], ["Tryb chamski: wył.", "Wyłącz ekran"]]
    for row in range(3):
        for col in range(2):
            cv.rrect(408 if col else 16, 144 + row * 68, 376, 60, 14, pal["btn"])
    cv.flush()
    img = cv.img
    draw_text(img, F["TITLE"], "Ustawienia", 24, 44, pal["text"], "middle_left")
    draw_text(img, F["BODYB"], "Wstecz", 704, 44, pal["accentFg"], "middle_center")
    draw_text(img, F["BODYB"], "Ekran", 136, 108, pal["accentFg"], "middle_center")
    draw_text(img, F["BODYB"], "Czujnik i sieć", 414, 108, pal["btnText"], "middle_center")
    for row in range(3):
        for col in range(2):
            x = (408 if col else 16) + 188
            draw_text(img, F["BODYB"], labels[row][col], x, 144 + row * 68 + 30, pal["btnText"], "middle_center")
    info = ["Motyw auto: jasny od wschodu (07:56) do zachodu słońca (15:51)",
            "Lokalizacja: London", "Wersja oprogramowania 4  ·  aktualizacje: co noc"]
    for i, l in enumerate(info):
        draw_text(img, F["LABEL"], l, 24, 362 + i * 24, pal["sub"], "middle_left")
    return img


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    jobs = []
    for dark in (True, False):
        t = "dark" if dark else "light"
        jobs += [(f"glance-{t}-good", lambda d=dark: glance(d, "good")),
                 (f"glance-{t}-worse", lambda d=dark: glance(d, "worse")),
                 (f"halo-{t}-good", lambda d=dark: halo(d, "good")),
                 (f"halo-{t}-fair", lambda d=dark: halo(d, "fair")),
                 (f"daylight-{t}-good", lambda d=dark: daylight(d, "good")),
                 (f"daylight-{t}-worse", lambda d=dark: daylight(d, "worse"))]
    jobs += [("glance-dark-rude-worse", lambda: glance(True, "worse", True)),
             ("glance-light-rude-fair", lambda: glance(False, "fair", True)),
             ("settings-glance-dark", lambda: settings("glance", True)),
             ("settings-daylight-light", lambda: settings("daylight", False))]
    for name, fn in jobs:
        print(name)
        fn().save(os.path.join(out, name + ".png"))
    if MISSING:
        print("missing glyphs:", sorted(MISSING))


if __name__ == "__main__":
    main()
