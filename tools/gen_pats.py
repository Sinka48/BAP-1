#!/usr/bin/env python3
"""The pieces' factory drum patterns, as grids: writes app/dsp/pats.h (included by amb.c).
Each piece has six patterns of six lanes (kick, snare, clap, closed hat, open hat, perc), 16 steps:
x a hit, . a rest. Roughly: 1 an intro, 2-4 the groove building, 5 a variation, 6 a tool (no kick),
so turning Pattern from 1 to 6 is an arrangement. A piece starts on its second. The snare's backbeats are steps 5
and 13 (x on ....x.......x...); a snare written anywhere else is played as a ghost, quietly."""
import os

LANES = ("K", "S", "C", "H", "O", "P")
_ = "................"

PIECES = [
  ("01", "dusty: the plain boom bap, eighths on the hat (Dusty)", [
    ("count in", "x.........x.....", _, _, "x.x.x.x.x.x.x.x.", _, _),
    ("the beat", "x......x..x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("ghosts", "x......x..x.....", "....x..x.x..x...", _, "x.x.x.x.x.x.x.x.", "..............x.", _),
    ("double kick", "x.x.......xx....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "......x.......x."),
    ("pickup", "x......x..x....x", "....x.......x...", "............x...", "x.x.x.xxx.x.x.x.", _, _),
    ("no kick", _, "....x.......x...", _, "x.x.x.x.x.x.x.x.", "..............x.", "..x.......x....."),
  ]),
  ("02", "stoop: bouncing, a conga, the hats skipping (Stoop)", [
    ("walk", "x.........x.....", _, _, "x.x.x.x.x.x.x.x.", _, "...x..x......x.."),
    ("bounce", "x.....x...x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "...x.........x.."),
    ("skip", "x.....x...x..x..", "....x.......x...", _, "x.xxx.x.x.xxx.x.", _, "...x..x......x.."),
    ("swing it", "x..x..x...x.....", "....x..x....x...", _, "x.xxx.x.x.xxx.x.", "..............x.", "...x.........x.."),
    ("turn", "x.....x..xx.....", "....x.......x.x.", _, "x.x.x.x.x.x.x.x.", _, "...x..x........."),
    ("congas", _, _, _, "x.x.x.x.x.x.x.x.", _, "...x..x..x...x.."),
  ]),
  ("03", "rooftop: open, a woodblock, the kick on the and (Rooftop)", [
    ("morning", "x.........x.....", _, _, "x.x.x.x.x.x.x.x.", _, "....x.......x..."),
    ("rooftop", "x.....x...x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "..x.......x....."),
    ("sun", "x.....x...x...x.", "....x.......x...", _, "x.x.x.x.x.x.x.x.", "......x.........", "..x.......x....."),
    ("stride", "x..x..x...x.....", "....x.......x...", "............x...", "x.x.x.xxx.x.x.x.", "..............x.", "..x......x......"),
    ("hop", "x.x...x....x....", "....x.......x..x", _, "x.x.x.x.x.x.x.x.", _, "..x.......x....."),
    ("blocks", _, _, _, "x.x.x.x.x.x.x.x.", _, "..x..x....x..x.."),
  ]),
  ("04", "uptown: quicker, claps on the snare, an open hat (Uptown)", [
    ("steps", "x.......x.......", _, "....x.......x...", "x.x.x.x.x.x.x.x.", _, _),
    ("uptown", "x.x.......x.....", "....x.......x...", "....x.......x...", "x.x.x.x.x.x.x.x.", "......x.........", _),
    ("busy", "x.x....x..x.....", "....x.......x...", "....x.......x...", "x.x.x.x.x.x.x.x.", "......x.......x.", _),
    ("funk", "x.x...x...xx....", "....x..x....x...", "....x.......x...", "x.xxx.x.x.xxx.x.", "......x.........", "..x...........x."),
    ("break it", "x..x..x...x..x..", "....x.......x..x", _, "x.x.x.x.x.x.x.x.", "..............x.", _),
    ("claps", _, _, "....x.......x...", "x.x.x.x.x.x.x.x.", "......x.........", _),
  ]),
  ("05", "corner: hard and plain, the kick answering itself (Corner)", [
    ("stomp", "x.......x.......", _, _, "x.x.x.x.x.x.x.x.", _, _),
    ("knock", "x..x......x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("answer", "x..x....x.x.....", "....x.......x...", "....x.......x...", "x.x.x.x.x.x.x.x.", _, _),
    ("shove", "x..x...x..x..x..", "....x.......x...", _, "x.x.x.x.x.x.x.x.", "......x.........", _),
    ("stutter", "x.xx......x.....", "....x.......x..x", _, "x.x.x.x.x.x.x.x.", _, "......x......x.."),
    ("hats and snare", _, "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
  ]),
  ("06", "cipher: a break, chopped and rolled (Cipher)", [
    ("circle", "x.........x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("the break", "x.x.......xx....", "....x..x.x..x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("chopped", "x.x...x...xx....", "....x..x.x..x..x", _, "x.x.x.x.x.x.x.x.", "......x.........", _),
    ("flipped", "x..x..x..x..x...", "....x.......x...", _, "x.xxx.xxx.x.x.x.", "..............x.", ".......x........"),
    ("battle", "x.x....x..x..x..", "....x..x....x.x.", "....x.......x...", "x.x.x.x.x.x.x.x.", _, _),
    ("snare only", _, "....x..x.x..x...", _, "x.x.x.x.x.x.x.x.", _, _),
  ]),
  ("07", "smoke: slow and heavy, half the hats (Smoke)", [
    ("haze", "x...............", _, _, "x...x...x...x...", _, _),
    ("heavy", "x.........x.....", "....x.......x...", _, "x...x...x...x...", _, _),
    ("drag", "x......x..x.....", "....x.......x...", _, "x...x.x.x...x.x.", _, "..............x."),
    ("lurch", "x......xx.x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "......x........."),
    ("fall", "x..x......x...x.", "....x.......x...", "............x...", "x...x.x.x...x.x.", "..........x.....", _),
    ("embers", _, "....x.......x...", _, "x...x...x...x...", _, "..x.......x....."),
  ]),
  ("08", "basement: lazy, soft, the kick late in the bar (Basement)", [
    ("dust", "x...............", _, _, "..x...x...x...x.", _, _),
    ("lazy", "x.........xx....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("lean", "x......x...x....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "..............x."),
    ("nod", "x..x.......x....", "....x....x..x...", _, "x.x.x.xxx.x.x.x.", _, "......x........."),
    ("slump", "x.........xx.x..", "....x.......x...", _, "x.x.x.x.x.x.x.x.", "..............x.", _),
    ("brushes", _, "....x..x.x..x...", _, "x.x.x.x.x.x.x.x.", _, _),
  ]),
  ("09", "subway: a long boom, few kicks, room for the sub (Subway)", [
    ("tunnel", "x...............", _, _, "x.x.x.x.x.x.x.x.", _, _),
    ("boom", "x.........x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("rumble", "x.......x.x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "..............x."),
    ("express", "x......x..x.....", "....x.......x...", "....x.......x...", "x.xxx.x.x.x.x.x.", "..............x.", _),
    ("brakes", "x.........x..x..", "....x.......x.x.", _, "x.x.x.x.x.x.x.x.", _, "......x........."),
    ("platform", _, "....x.......x...", _, "x...x...x...x...", _, _),
  ]),
  ("10", "late night: slow, a rim for a snare, barely there (Late Night)", [
    ("lamp", "x...............", _, _, "..x...x...x...x.", _, _),
    ("rim", "x.........x.....", "....x.......x...", _, "..x...x...x...x.", _, _),
    ("slow", "x......x..x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("pulse", "x......x..x.....", "....x.....x.x...", _, "x.x.x.x.x.x.x.x.", "..............x.", "......x........."),
    ("sway", "x..x......x.....", "....x.......x...", _, "x.x.x.xxx.x.x.x.", _, "..............x."),
    ("last train", _, "....x.......x...", _, "..x...x...x...x.", _, _),
  ]),
  ("11", "woodshed: rims and woodblocks, dry and quick", [
    ("sticks", _, _, _, "x...x...x...x...", _, "..x...x...x...x."),
    ("rim walk", "x.....x...x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "..x......x......"),
    ("two step", "x.....x..xx.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "..x......x....x."),
    ("busy", "x..x..x...x..x..", "....x..x....x...", _, "xxx.x.xxx.x.x.x.", "..............x.", "..x......x......"),
    ("stop", "x.....x.........", "....x.......x.x.", "............x...", "x.x.x.x.x.......", _, "..........x.x.x."),
    ("wood", _, "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "x..x..x..x..x..."),
  ]),
  ("12", "velvet: slow soul, sixteenth hats", [
    ("strings in", _, _, _, "x...x...x...x...", _, _),
    ("slow soul", "x.......x.x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("sixteen", "x.......x.x.....", "....x.......x...", _, "xxxxxxxxxxxxxxxx", _, _),
    ("heartbeat", "x..x....x.x.....", "....x..x....x...", _, "xxxxxxxxxxxxxxxx", "......x.......x.", _),
    ("lift", "x.......x.x...x.", "....x.......x...", "....x.......x...", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", _),
    ("just claps", _, _, "....x.......x...", "x.x.x.x.x.x.x.x.", _, "........x......."),
  ]),
  ("13", "head nod: hard and square", [
    ("stab", "x...............", _, _, _, "x...............", _),
    ("hard", "x.x.......x.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("harder", "x.x....x..x.....", "....x.......x...", "....x.......x...", "x.x.x.x.x.x.x.x.", _, "......x.......x."),
    ("stomp", "x.x...x...x.x...", "....x.......x..x", "....x.......x...", "x.x.x.x.x.x.x.x.", "..x...........x.", _),
    ("roll", "x.x.......x.....", "....x.......xxxx", _, "x.x.x.x.x.x.x...", _, _),
    ("hats off", "x.x....x..x.....", "....x.......x...", _, _, _, "..x...x...x...x."),
  ]),
  ("14", "drunk: kicks where they should not be", [
    ("lean in", "x..........x....", _, _, "x.x.x.x.x.x.x.x.", _, _),
    ("lean", "x..x.......x....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("stumble", "x..x.....x.x....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, ".......x........"),
    ("fall", "x..x...x...x..x.", "....x....x..x...", _, "x.x.x.xxx.x.x.x.", _, ".......x.......x"),
    ("catch", "x.........xx....", "....x.......x...", "....x...........", "x.x.x.x.x.x.x.x.", "..........x.....", _),
    ("no hats", "x..x.......x....", "....x.......x...", _, _, _, "x.x.x.x.x.x.x.x."),
  ]),
  ("15", "chamber: a boom, a crack, a lot of room", [
    ("dark", "x...............", _, _, _, _, "........x......."),
    ("chamber", "x.........x.....", "....x.......x...", _, "x...x...x...x...", _, _),
    ("thirty six", "x......x..x.....", "....x.......x...", _, "x...x...x...x...", _, "..............x."),
    ("swords", "x......x.xx.....", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "......x.......x."),
    ("stagger", "x..x......x....x", "....x.......x...", _, "x...x...x...x...", "..x.............", _),
    ("snare only", _, "....x.......x...", _, _, _, "x.......x......."),
  ]),
  ("16", "planet: an 808, electro", [
    ("count", "x...............", _, _, "x.x.x.x.x.x.x.x.", _, _),
    ("electro", "x.....x.........", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, "..........x....."),
    ("planet", "x..x..x...x.....", "....x.......x...", "....x.......x...", "xxx.xxx.xxx.xxx.", _, _),
    ("rock", "x..x..x...x..x..", "....x.......x...", "....x.......x...", "xxxxxxxxxxxxxxxx", "..x...x...x...x.", "x.x...x.x.x....."),
    ("break", "x.....x....x.x..", "....x.......x.x.", "............x...", "x.x.x.x.x.x.x.x.", _, "..x..x..x..x..x."),
    ("cowbell", _, _, "....x.......x...", "xxxxxxxxxxxxxxxx", _, "x.x...x.x.x...x."),
  ]),
  ("17", "block party: a drummer's break, ghost notes", [
    ("pickup", "x...............", "............x.xx", _, "x.x.x.x.x.x.x.x.", _, _),
    ("funky", "x.x.......x..x..", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("ghost notes", "x.x.......x..x..", "....x..x.x.xx...", _, "x.x.x.x.x.x.x.x.", "......x.........", _),
    ("drummer", "x.x...x...x..x..", "....x..x.x.xx..x", _, "xxxxxxx.xxxxx.xx", ".......x.....x..", _),
    ("turnaround", "x.x.......xx....", "....x.......x.xx", _, "x.x.x.x.x.x.x.x.", _, "..x...x...x....."),
    ("tambourine", _, "....x.......x...", _, _, _, "x.x.x.x.x.x.x.x."),
  ]),
  ("18", "fog: slow, the hats on the off beats", [
    ("mist", _, _, _, _, "x...............", "....x.......x..."),
    ("float", "x.........x.....", "....x.......x...", _, "..x...x...x...x.", _, _),
    ("drift", "x......x..x.....", "....x.......x...", _, "..x...x...x...x.", _, "x.......x......."),
    ("tide", "x......x..x..x..", "....x.......x...", _, "x.x.x.x.x.x.x.x.", "......x.........", "...x.......x...."),
    ("eddy", "x..x......x.....", "....x.....x.x...", _, "..x...x...x.x.x.", _, "x.......x......."),
    ("air", _, _, _, "..x...x...x...x.", _, "x.....x...x....."),
  ]),
  ("19", "sprint: fast, galloping hats", [
    ("four", "x...x...x...x...", _, _, _, _, _),
    ("uptempo", "x.....x.x.......", "....x.......x...", _, "x.x.x.x.x.x.x.x.", _, _),
    ("run", "x.....x.x....x..", "....x.......x...", _, "xxx.xxx.xxx.xxx.", _, _),
    ("sprint", "x..x..x.x....x..", "....x..x....x...", "....x.......x...", "xxx.xxx.xxx.xxx.", "..............x.", "..x.......x....."),
    ("trip", "x.....x.x.......", "....x.......x..x", _, "x.xxx.xxx.xxx.xx", _, _),
    ("claps and hats", _, _, "....x.......x...", "xxx.xxx.xxx.xxx.", "..x...x...x...x.", _),
  ]),
  ("20", "shuffle: a hard triplet shuffle", [
    ("cello", "x...............", _, _, _, _, "..x.......x....."),
    ("shuffle", "x.....x...x.....", "....x.......x...", _, "x..xx..xx..xx..x", _, _),
    ("shuffle two", "x.....x...xx....", "....x.......x...", _, "x..xx..xx..xx..x", _, "......x.......x."),
    ("big", "x..x..x...xx....", "....x.......x...", "....x.......x...", "x..xx..xx..xx..x", "..x.......x.....", "......x.......x."),
    ("hold", "x.........x.....", "....x.......x.x.", _, "x...x...x...x...", "..............x.", _),
    ("brushes", _, "....x..x....x..x", _, "x..xx..xx..xx..x", _, _),
  ]),
]

def bits(s):
    assert len(s) == 16 and set(s) <= set("x."), s
    return sum(1 << i for i, c in enumerate(s) if c == "x")

out = ["/* SPDX-License-Identifier: GPL-3.0-only */",
       "/* the pieces' factory drum patterns: written by tools/gen_pats.py (edit the grids there).",
       " * Bit s: a hit on step s; lanes: kick, snare, clap, closed hat, open hat, perc. */",
       "const uint16_t EN_PIECE_PATS[EN_NPIECES][EN_NPAT][EN_NLANE] = {"]
assert len(PIECES) == 20
for name, what, pats in PIECES:
    assert len(pats) == 6
    out.append(f"    /* {name}: {what} */")
    out.append("    {")
    for i, (pn, *lanes) in enumerate(pats):
        assert len(lanes) == 6
        out.append(f"        /* {i + 1} {pn}" + "".join(f"\n         *   {l} {s}" for l, s in zip(LANES, lanes)) + " */")
        out.append("        {" + ", ".join(f"0x{bits(s):04X}u" for s in lanes) + "},")
    out.append("    },")
out.append("};")
path = os.path.join(os.path.dirname(__file__), "..", "app", "dsp", "pats.h")
open(path, "w").write("\n".join(out) + "\n")
print("wrote", os.path.normpath(path))
