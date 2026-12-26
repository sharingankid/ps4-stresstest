#!/usr/bin/env python3
"""Bakes the typefaces of the skins (assets/fonts, with their licences): gen_font.py font_data.h font_data.bin

Every size used on screen is drawn once here, glyph by glyph, as 8-bit coverage. Rows are then
packed: a byte below 0x80 is a run of (n & 0x3F) + 1 pixels, solid when bit 6 is set and empty
otherwise; from 0x80 on, (n & 0x7F) + 1 raw coverage bytes follow. Runs never cross a row."""
import os
import re
import sys
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
FACES = os.path.join(ROOT, "assets", "fonts")
TEXT = "".join(map(chr, range(32, 127))) + "ÀÂÇÈÉÊËÎÏÔÙÛÜÑÁÍÓÚàâçèéêëîïôùûüñáíóúœŒ¡¿°«»’…©"
DIGITS = "0123456789"
# The verdicts are read from the texts themselves, so a new word brings its own letters.
lang = open(os.path.join(ROOT, "src", "lang.cpp"), encoding="utf-8").read()
def words(prefix): return "".join("".join(re.findall(r'"([^"]*)"', row)) for row in re.findall(r"/\* %s\w+ \*/ \{([^}]*)\}" % prefix, lang))
VERDICTS, UNREADABLE = words("P_V_"), words("S_UNREADABL")
MONO, PLAIN, BOLD, SILK = "DejaVuSansMono-Bold.ttf", "B612-Regular.ttf", "B612-Bold.ttf", "routed-gothic.ttf"
CASE, DOTS, HEAT, PIXEL, TITLE = "BarlowSemiCondensed-SemiBold.ttf", "spleen-6x12.bdf", ("Saira.ttf", (600, 87)), "Jersey10-Regular.ttf", "PressStart2P-Regular.ttf"
HARD = {PIXEL, TITLE}                                      # drawn without smoothing: their pixels are the point
SCREEN = TEXT + "─│┌┐└┘├┤┬┴┼═║╔╗╚╝╠╣╦╩╬█▀▄▌▐░▒▓▁▂▃▅▆▇►◄▲▼↑↓←→△□○×•■▖▗▘▝▙▚▛▜▞▟"
# name, typeface, size, characters, width of every character when it has to be a given one
FONTS = [("MONO", MONO, 30, TEXT, 18), ("MONO_BIG", MONO, 66, "".join(map(chr, range(32, 91))) + "ÁÉÍÓÚÑ", 39),
         ("SMALL", PLAIN, 26, TEXT, 0), ("BODY", PLAIN, 32, TEXT, 0), ("BODYB", BOLD, 32, TEXT, 0), ("TITLE", BOLD, 46, TEXT, 0),
         ("TIME", BOLD, 116, DIGITS + ":°C", 0), ("VERDICT", BOLD, 168, VERDICTS, 0), ("HUGE", BOLD, 264, DIGITS + "Fournaise", 0),
         ("SILK", SILK, 34, TEXT, 0), ("SILK_BIG", SILK, 52, TEXT, 0), ("SILK_TIME", SILK, 110, DIGITS + ":°C" + VERDICTS + "Fournaise", 0), ("SILK_HUGE", SILK, 236, DIGITS, 0),
         ("DOTS", DOTS, 4, TEXT, 0), ("DOTS_BIG", DOTS, 17, VERDICTS, 0), ("CASE", CASE, 32, TEXT, 0), ("CASE_BIG", CASE, 46, TEXT, 0),
         ("SCREEN", "unscii-16.hex", 48, SCREEN, 24), ("SCREEN_BIG", "unscii-16.hex", 192, DIGITS + "°C" + VERDICTS, 96),
         ("HEAT", HEAT, 32, TEXT, 0), ("HEAT_BIG", HEAT, 50, TEXT, 0), ("HEAT_TIME", HEAT, 120, DIGITS + ":°C" + VERDICTS + UNREADABLE + "Fournaise", 0), ("HEAT_HUGE", HEAT, 290, DIGITS, 0),
         # 2, 3, 6 and 12 screen pixels per dot of the letters, then 18 for the title
         ("PIXEL_SMALL", PIXEL, 112 / 3, TEXT, 0), ("PIXEL", PIXEL, 56, TEXT, 0), ("PIXEL_BIG", PIXEL, 112, TEXT, 0), ("PIXEL_HUGE", PIXEL, 224, DIGITS + VERDICTS, 0), ("PIXEL_TITLE", TITLE, 144, "FOURNAISE", 0)]

def pack(row):
    out, i, n = bytearray(), 0, len(row)
    while i < n:
        j = i
        while j < n and row[j] == row[i] and j - i < 64: j += 1
        if row[i] in (0, 255) and (j - i >= 2 or row[i] == 0):
            out.append((0x40 if row[i] else 0) | (j - i - 1)); i = j; continue
        j = i
        while j < n and j - i < 128 and not (row[j] in (0, 255) and j + 1 < n and row[j + 1] == row[j]): j += 1
        j = max(j, i + 1)
        out.append(0x80 | (j - i - 1)); out += row[i:j]; i = j
    return out

def from_type(face, px):
    """Returns draw(character) -> (advance, left, top, picture or None) and the height of capitals."""
    from fontTools.ttLib import TTFont
    name, axes = face if isinstance(face, tuple) else (face, None)
    path = os.path.join(FACES, name)
    font = ImageFont.truetype(path, px, layout_engine=ImageFont.Layout.BASIC)
    if axes: font.set_variation_by_axes(list(axes))
    known = TTFont(path).getBestCmap()
    def draw(ch):
        if ord(ch) not in known: ch = {"œ": "oe", "Œ": "OE", "…": "...", "’": "'", "©": "(c)"}[ch]
        l, t, r, b = font.getbbox(ch, anchor="ls")
        if not ch.strip() or r <= l or b <= t: return font.getlength(ch), 0, 0, None
        img = Image.new("L", (r - l, b - t), 0)
        d = ImageDraw.Draw(img)
        d.fontmode = "1" if name in HARD else "L"
        d.text((-l, -t), ch, font=font, fill=255, anchor="ls")
        return font.getlength(ch), l, t, img
    return draw, -font.getbbox("H" if name != TITLE else "F", anchor="ls")[1]

def from_hex(name, px):
    """A bitmap font of 8 x 16 cells, enlarged; the baseline is three quarters down the cell."""
    k, rows = px // 16, {}
    for line in open(os.path.join(FACES, name)):
        code, bits = line.strip().split(":")
        if len(bits) == 32: rows[int(code, 16)] = bytes.fromhex(bits)
    def draw(ch):
        cell = Image.frombytes("1", (8, 16), rows[ord(ch)]).convert("L").resize((8 * k, 16 * k), Image.NEAREST)
        box = cell.getbbox()
        return (8 * k, box[0], box[1] - 12 * k, cell.crop(box)) if box else (8 * k, 0, 0, None)
    return draw, 10 * k

def from_dots(name, pitch):
    """A bitmap font shown as the separate dots of a liquid-crystal display, `pitch` pixels apart."""
    cells, code, rows, box = {}, None, None, None
    for line in open(os.path.join(FACES, name), encoding="latin-1"):
        word = line.split()
        if not word: continue
        if word[0] == "ENCODING": code = int(word[1])
        elif word[0] == "BBX": box = tuple(map(int, word[1:5]))
        elif word[0] == "BITMAP": rows = []
        elif word[0] == "ENDCHAR": cells[code] = (box, rows); rows = None
        elif rows is not None: rows.append(int(word[0], 16) << 8 >> 4 * len(word[0]))
    dot = pitch - round(pitch * 0.12)                      # small ones touch, to be read from afar
    def draw(ch):
        if ord(ch) not in cells: ch = {"œ": "o", "Œ": "O", "…": ".", "’": "'"}[ch]
        (w, h, bx, by), bits = cells[ord(ch)]
        on = [(x + bx, y - h - by) for y, row in enumerate(bits) for x in range(w) if row >> (7 - x) & 1]
        if not on: return 6 * pitch, 0, 0, None
        l, t = min(x for x, _ in on), min(y for _, y in on)
        img = Image.new("L", ((max(x for x, _ in on) - l) * pitch + dot, (max(y for _, y in on) - t) * pitch + dot), 0)
        for x, y in on: img.paste(255, ((x - l) * pitch, (y - t) * pitch, (x - l) * pitch + dot, (y - t) * pitch + dot))
        return 6 * pitch, l * pitch, t * pitch, img
    return draw, -draw("H")[2]

blob, tables = bytearray(), []
for name, face, px, chars, fixed in FONTS:
    kind = str(face).rsplit(".", 1)[-1]
    draw, cap = from_hex(face, px) if kind == "hex" else from_dots(face, px) if kind == "bdf" else from_type(face, px)
    glyphs, start = [], len(blob)
    for ch in sorted(set(chars) | {" "}):
        advance, x, y, img = draw(ch)
        off, (w, h) = len(blob), img.size if img else (0, 0)
        if img:
            data = img.tobytes()
            for r in range(h): blob += pack(data[r * w:(r + 1) * w])
        glyphs.append("{%d,%d,%d,%d,%d,%d,%d}" % (ord(ch), round((fixed or advance) * 64), x, y, w, h, off))
    tables.append((name, cap, glyphs))
    print("  %-12s %3d glyphs %5.1f KB" % (name, len(glyphs), (len(blob) - start) / 1024))
with open(sys.argv[2], "wb") as f: f.write(blob)
with open(sys.argv[1], "w") as f:
    f.write("// Generated by tools/gen_font.py. Do not edit. The typefaces and their licences are in assets/fonts.\n#pragma once\n#include <stdint.h>\n"
            "struct Glyph { uint16_t code; int16_t advance; int16_t x, y; uint16_t w, h; uint32_t offset; };   // advance in 1/64 pixel\n"
            "struct Font { const Glyph *glyphs; int count, cap; };\n")
    for name, cap, glyphs in tables: f.write("static const Glyph kGlyphs%s[] = {%s};\n" % (name, ",".join(glyphs)))
    f.write("static const Font kFonts[] = {%s};      // same order as FontId\n" % ", ".join("{kGlyphs%s, %d, %d}" % (n, len(g), c) for n, c, g in tables))
    f.write("#define FONT_ORDER %s\n" % ", ".join("F_" + n for n, _, _ in tables))
print("font: %d glyphs, %d KB" % (sum(len(g) for _, _, g in tables), len(blob) // 1024))
