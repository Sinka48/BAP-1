#!/usr/bin/env python3
"""The boot card's lettering, drawn once from the design's face (Space Grotesk Bold, SIL OFL 1.1) into small
alpha bitmaps: writes app/boot_art.h. Usage: gen_boot.py path/to/space-grotesk-700.woff
Each bitmap: width, height, then rows of 4-bit alphas (0..15), two a byte."""
import sys, os
from PIL import Image, ImageDraw, ImageFont

font = sys.argv[1]
ITEMS = [  # name, text, size (px), letter spacing (px)
    ("BOOT_NAME", "BAP-1", 52, -1.5),
    ("BOOT_PLATE", "BOOM BAP MACHINE", 9.5, 2.0),
    ("BOOT_MADE", "MADE BY S1NKA", 8.5, 1.0),
    ("BOOT_FOR", "FOR THE M-VAVE FM-1", 7, 0.4),
    ("BOOT_FORK", "A FORK OF HYP-1 BY REDTAILWORKS", 7, 0.4),
]
S = 4  # drawn larger, then reduced: steadier small letters
out = ["/* SPDX-License-Identifier: GPL-3.0-only */",
       "/* the boot card's lettering: written by tools/gen_boot.py (Space Grotesk Bold, SIL OFL 1.1) */"]
for name, text, size, sp in ITEMS:
    f = ImageFont.truetype(font, int(round(size * S)))
    x, glyphs = 0.0, []
    for ch in text:
        glyphs.append((x, ch))
        x += f.getlength(ch) + sp * S
    w = int(x - sp * S) + 4 * S
    asc, desc = f.getmetrics()
    im = Image.new("L", (w, asc + desc), 0)
    d = ImageDraw.Draw(im)
    for gx, ch in glyphs:
        d.text((gx + S, 0), ch, font=f, fill=255)
    im = im.crop(im.getbbox())
    im = im.resize((max(1, round(im.width / S)), max(1, round(im.height / S))), Image.LANCZOS)
    im = im.crop(im.getbbox())
    w, h = im.size
    px = [min(15, (v * 15 + 127) // 255) for v in im.getdata()]
    rows = []
    for y in range(h):
        r = px[y * w:(y + 1) * w] + [0]
        rows.append(", ".join("0x%02X" % (r[i] << 4 | r[i + 1]) for i in range(0, w, 2)))
    out.append(f"/* \"{text}\" {w} x {h} */")
    out.append(f"static const uint8_t {name}[] = {{{w}, {h},")
    out += ["    " + r + "," for r in rows]
    out.append("};")
    print(name, w, h)
p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "app", "boot_art.h")
open(p, "w").write("\n".join(out) + "\n")
