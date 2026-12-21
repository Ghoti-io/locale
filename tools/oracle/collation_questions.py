#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-3.0-only
#
# Copyright (C) 2026 Corey Pennycuff
#
# This file is part of Ghoti.io Locale.
"""Write pairs of strings to compare, for the library and for ICU.

    collation_questions.py <cldr-common zip> <count>

One question to a line, tab-separated: the settings, then the two strings as
UTF-16 code units in hexadecimal. The settings are strength, alternate, max
variable, case first, case level, numeric, backward secondary, and the
reordering ("-" for none). The numbers are both APIs' own, in the same order.

The strings come from CLDR's allkeys_CLDR.txt, so that every character and
every contraction with a weight can be in one, and the pairs are close: a
string and itself with one thing changed, mostly into something with the same
primary weight. The seed is fixed, so two runs write the same file.
"""

import random
import re
import sys
import zipfile

REORDERS = ["-"] * 6 + [
    "Grek", "Cyrl,Latn", "Hani", "digit,Arab", "Latn,digit",
    "Zzzz,Grek", "Grek,Zzzz,Latn", "currency,space", "Kana,Hang",
    "symbol,Thai,Deva,punct", "Zzzz,Latn", "Hira,Hani,Zzzz,digit",
]


def units(text):
    out = []
    for cp in text:
        if cp > 0xFFFF:
            out += [0xD7C0 + (cp >> 10), 0xDC00 + (cp & 0x3FF)]
        else:
            out.append(cp)
    return " ".join("%X" % unit for unit in out)


def main(argv):
    rng = random.Random(48)
    allkeys = zipfile.ZipFile(argv[1]).read(
        "common/uca/allkeys_CLDR.txt").decode("utf-8")
    strings, by_primary = [], {}
    marks, variables = [], []
    for match in re.finditer(r"^([0-9A-F ]+?)\s*;\s*((?:\[.*?\])+)", allkeys,
                             re.M):
        text = [int(cp, 16) for cp in match.group(1).split()]
        elements = re.findall(r"\[([.*])([0-9A-F]+)\.([0-9A-F]+)",
                              match.group(2))
        primaries = tuple(p for _v, p, _s in elements if int(p, 16))
        strings.append(text)
        by_primary.setdefault(primaries, []).append(text)
        if not primaries:
            marks.append(text)
        if elements[0][0] == "*":
            variables.append(text)
    alike = [texts for texts in by_primary.values() if len(texts) > 1]
    contexts = [text for text in strings if len(text) > 1]
    if len(strings) < 39000 or len(contexts) < 900:
        raise SystemExit("collation_questions.py: allkeys_CLDR.txt not read")

    def other():
        """Characters the file does not list, and the edges of ranges."""
        return [rng.choice([
            rng.randrange(0x4E00, 0xA000), rng.randrange(0x3400, 0x4DC0),
            rng.randrange(0x20000, 0x323B0), rng.randrange(0xAC00, 0xD7A4),
            rng.randrange(0x1100, 0x1200), rng.randrange(0xD800, 0xE000),
            rng.randrange(0xE000, 0xFB00), rng.randrange(0x110000),
            rng.randrange(0x17000, 0x18D90), 0xFFFE, 0xFFFF, 0xFFFD, 0,
            0xF900 + rng.randrange(0x1DA), 0xFDD0, 0x10FFFF])]

    def piece():
        pick = rng.random()
        if pick < 0.30:
            return rng.choice(rng.choice(alike))
        if pick < 0.45:
            return rng.choice(marks)
        if pick < 0.55:
            return rng.choice(contexts)
        if pick < 0.65:
            return rng.choice(variables)
        if pick < 0.75:
            return [ord(c) for c in rng.choice(
                ["0", "00", "1", "9", "10", "007", "99999999999", "2", "l\u00b7",
                 "L\u0387", "ae", "\u30ab\u30fc", "\u304b\u30fc", "\uff76\uff70",
                 "\u0660\u0661", "\U0001d7ce1"])]
        if pick < 0.85:
            return other()
        if pick < 0.93:
            return [ord(rng.choice("aAbBcCzZeEoO -_$"))]
        return rng.choice(strings)

    for _ in range(int(argv[2])):
        a = [piece() for _ in range(rng.randrange(1, 6))]
        b = [list(part) for part in a]
        for _ in range(rng.choice([1, 1, 1, 2])):
            at = rng.randrange(len(b))
            pick = rng.random()
            if pick < 0.55:
                same = [t for t in alike[rng.randrange(len(alike))]]
                key = rng.choice(same)
                a[min(at, len(a) - 1)] = key
                b[at] = rng.choice(same)
            elif pick < 0.75:
                b.insert(at, piece())
            elif pick < 0.85 and len(b) > 1:
                del b[at]
            else:
                b[at] = piece()
        settings = " ".join([
            str(rng.randrange(1, 6)), str(rng.randrange(2)),
            str(rng.randrange(4)), str(rng.choice([0, 0, 1, 2])),
            str(rng.choice([0, 0, 1])), str(rng.choice([0, 0, 1])),
            str(rng.choice([0, 0, 0, 1])), rng.choice(REORDERS)])
        print("%s\t%s\t%s" % (settings, units(sum(a, [])), units(sum(b, []))))


if __name__ == "__main__":
    main(sys.argv)
