#!/usr/bin/env python3
"""
Build the smooth (anti-aliased) fonts the firmware uses, as C arrays.

Output: firmware/AirQualityMonitor/fonts_<style>.h, one per screen style.
Format: Processing "VLW" (what LovyanGFX's loadFont reads): big-endian header,
28-byte metrics per glyph sorted by code point, then 8-bit alpha bitmaps.

Usage:  python3 tools/make_fonts.py <folder with the Google Fonts "ofl" tree>
Needs Pillow with FreeType. Fonts are SIL Open Font License (OFL.txt beside each).
"""
import os
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

POLISH = "ąćęłńóśźżĄĆĘŁŃÓŚŹŻ"
EXTRA = "°µ³₂·–…„”’"
TEXT = "".join(chr(c) for c in range(0x20, 0x7F)) + POLISH + EXTRA
HEAD = (" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
        ".,!?-–'’:;…" + POLISH)
DIGITS = " 0123456789.,-–:%°+"

ROOT = sys.argv[1] if len(sys.argv) > 1 else "."
ATK_R = "ofl/atkinsonhyperlegible/AtkinsonHyperlegible-Regular.ttf"
ATK_B = "ofl/atkinsonhyperlegible/AtkinsonHyperlegible-Bold.ttf"
MANROPE = "ofl/manrope/Manrope[wght].ttf"
ARCHIVO = "ofl/archivo/Archivo[wdth,wght].ttf"

# (C name, font file, variation axes or None, pixel size, character set)
STYLES = {
    "glance": [
        ("G_HEAD72", ATK_B, None, 72, HEAD),
        ("G_HEAD50", ATK_B, None, 50, HEAD),
        ("G_TITLE", ATK_B, None, 28, TEXT),
        ("G_TIME", ATK_B, None, 30, DIGITS),
        ("G_VAL", ATK_B, None, 28, DIGITS),
        ("G_SUB", ATK_R, None, 24, TEXT),
        ("G_BODY", ATK_R, None, 18, TEXT),
        ("G_BODYB", ATK_B, None, 18, TEXT),
        ("G_LABEL", ATK_R, None, 15, TEXT),
        ("G_LABELB", ATK_B, None, 15, TEXT),
        ("G_SMALL", ATK_B, None, 13, TEXT),
    ],
    "halo": [
        ("H_STATUS54", MANROPE, [800], 54, HEAD),
        ("H_STATUS40", MANROPE, [800], 40, HEAD),
        ("H_TITLE", MANROPE, [700], 28, TEXT),
        ("H_TIME", MANROPE, [700], 40, DIGITS),
        ("H_VAL", MANROPE, [700], 34, DIGITS),
        ("H_BODY", MANROPE, [600], 18, TEXT),
        ("H_BODYB", MANROPE, [700], 18, TEXT),
        ("H_MED", MANROPE, [500], 16, TEXT),
        ("H_LABEL", MANROPE, [600], 14, TEXT),
        ("H_TINY", MANROPE, [700], 13, TEXT),
    ],
    "daylight": [
        ("D_TITLE", ARCHIVO, [700, 100], 28, TEXT),
        ("D_PILL", ARCHIVO, [700, 100], 20, TEXT),
        ("D_ADVICE", ARCHIVO, [500, 100], 20, TEXT),
        ("D_TIME", ARCHIVO, [700, 100], 30, DIGITS),
        ("D_VAL", ARCHIVO, [700, 100], 32, DIGITS),
        ("D_BODY", ARCHIVO, [500, 100], 18, TEXT),
        ("D_BODYB", ARCHIVO, [700, 100], 18, TEXT),
        ("D_MED", ARCHIVO, [500, 100], 15, TEXT),
        ("D_LABEL", ARCHIVO, [700, 100], 13, TEXT),
        ("D_SCALE", ARCHIVO, [600, 100], 11, DIGITS),
    ],
    # Okno reuses the Glance (Atkinson) fonts and adds the big sill readings
    "okno": [
        ("O_VAL40", ATK_B, None, 40, DIGITS),
    ],
    # Zegar: Archivo, slightly condensed so big words fit beside the clock
    "zegar": [
        ("Z_HEAD64", ARCHIVO, [750, 87.5], 64, HEAD),
        ("Z_HEAD46", ARCHIVO, [750, 87.5], 46, HEAD),
        ("Z_VAL84", ARCHIVO, [750, 87.5], 84, DIGITS),
        ("Z_LABEL26", ARCHIVO, [600, 87.5], 26, TEXT),
        ("Z_SUB22", ARCHIVO, [400, 87.5], 22, TEXT),
        ("Z_BODY18", ARCHIVO, [500, 87.5], 18, TEXT),
    ],
}


def load(path, axes, size):
    f = ImageFont.truetype(os.path.join(ROOT, path), size)
    if axes:
        f.set_variation_by_axes(axes)
    return f


def has_glyph(font, ch):
    # FreeType maps missing glyphs to .notdef (index 0); compare with a known-missing char
    try:
        return font.getmask(ch).getbbox() is not None or ch == " "
    except Exception:
        return False


def render(font, ch):
    """Return (bitmap bytes, w, h, advance, dY top extent, dX left extent)."""
    adv = int(round(font.getlength(ch)))
    if ch == " ":
        return b"", 0, 0, adv, 0, 0
    x0, y0, x1, y1 = font.getbbox(ch, anchor="ls")
    w, h = max(0, x1 - x0), max(0, y1 - y0)
    if w == 0 or h == 0:
        return b"", 0, 0, adv, 0, 0
    im = Image.new("L", (w, h), 0)
    ImageDraw.Draw(im).text((-x0, -y0), ch, font=font, fill=255, anchor="ls")
    return im.tobytes(), w, h, adv, -y0, x0


def subscript_two(path, axes, size):
    """Build U+2082 from a smaller '2', moved below the baseline."""
    small = load(path, axes, max(6, int(round(size * 0.62))))
    bmp, w, h, adv, dy, dx = render(small, "2")
    return bmp, w, h, adv + 1, dy - int(round(size * 0.14)), dx


def cmap_has(path, ch):
    from fontTools.ttLib import TTFont  # noqa: optional, only used to check coverage
    if not hasattr(cmap_has, "cache"):
        cmap_has.cache = {}
    if path not in cmap_has.cache:
        cmap_has.cache[path] = TTFont(os.path.join(ROOT, path)).getBestCmap()
    return ord(ch) in cmap_has.cache[path]


def build_vlw(path, axes, size, charset):
    font = load(path, axes, size)
    glyphs = []
    for ch in sorted(set(charset), key=ord):
        if ch == "₂" and not cmap_has(path, ch):
            glyphs.append((ord(ch),) + subscript_two(path, axes, size))
            continue
        if not cmap_has(path, ch):
            print(f"  missing {ch!r} in {os.path.basename(path)}", file=sys.stderr)
            continue
        glyphs.append((ord(ch),) + render(font, ch))
    asc, desc = font.getmetrics()
    out = bytearray()
    out += struct.pack(">6i", len(glyphs), 11, size, 0, asc, desc)
    for code, bmp, w, h, adv, dy, dx in glyphs:
        if w > 255 or adv > 255:
            raise SystemExit(f"glyph {chr(code)!r} too wide at {size}px")
        out += struct.pack(">7i", code, h, w, adv, dy, dx, 0)
    for code, bmp, w, h, adv, dy, dx in glyphs:
        out += bmp
    return bytes(out)


def c_array(name, data):
    lines = [f"const uint8_t FONT_{name}[{len(data)}] = {{"]
    for i in range(0, len(data), 24):
        lines.append("  " + ",".join(f"0x{b:02x}" for b in data[i:i + 24]) + ",")
    lines.append("};")
    return "\n".join(lines)


def main():
    out_dir = os.path.join(os.path.dirname(__file__), "..", "firmware", "AirQualityMonitor")
    total = 0
    for style, specs in STYLES.items():
        parts = [
            "// Generated by tools/make_fonts.py - do not edit.",
            "// Fonts: SIL Open Font License 1.1 (Atkinson Hyperlegible, Manrope, Archivo).",
            "#pragma once",
            "#include <stdint.h>",
            "",
        ]
        size_style = 0
        for name, path, axes, px, charset in specs:
            data = build_vlw(path, axes, px, charset)
            size_style += len(data)
            parts.append(c_array(name, data))
            parts.append("")
            print(f"{name:12s} {px:3d}px {len(data)/1024:7.1f} KB")
        total += size_style
        with open(os.path.join(out_dir, f"fonts_{style}.h"), "w") as f:
            f.write("\n".join(parts))
        print(f"== {style}: {size_style/1024:.0f} KB")
    print(f"== total: {total/1024:.0f} KB")


if __name__ == "__main__":
    main()
