#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-3.0-only
#
# Copyright (C) 2026 Corey Pennycuff
#
# This file is part of Ghoti.io Locale.
"""Compare the library's dump with ICU's answers for the same keys.

    compare.py <library.txt> <icu.txt>

Every difference must be named below with its reason, or the run fails. A
named difference that no longer occurs fails it too, so that the list cannot
outlive the facts it records.
"""

import re
import sys


def normalize(kind, value):
    """The library's value in the terms ICU's API answers in, and ICU's."""
    if kind in ("cardinal", "ordinal"):
        return " ".join(sorted(
            part.split(":")[0].strip() for part in value.split(";")))
    if kind == "metazone":
        current = [h.split(",") for h in value.split(";")]
        return next((h[0] for h in current if h[2] == ""), "")
    return value


# The deprecated language subtags that likelySubtags.xml still has entries for.
CANONICAL = {"in": "id", "iw": "he", "ji": "yi", "jw": "jv", "mo": "ro",
             "tl": "fil"}


def canonicalized(key, mine, icu):
    """likely.<tag>: ICU answers for the canonical form of the tag asked."""
    language = key.split(".")[-1]
    return (key.startswith("likely.") and language in CANONICAL
            and mine.split("_")[0] == language
            and icu.split("_") == [CANONICAL[language]] + mine.split("_")[1:])


def empty_und(key, mine, icu):
    """ICU writes an und language as nothing."""
    return key.startswith("likely.und") and mine == "und" + icu


# Identifiers ICU has of its own, from the early days of Java. They are in no
# release of the IANA database, and CLDR lists none of them.
JAVA_ZONES = set("""ACT AET AGT ART AST BET BST CAT CNT CST CTT EAT ECT IET IST
JST MIT NET NST PLT PNT PRT PST SST VST""".split())


def java_zone(key, mine, icu):
    return (key.startswith("zonename.") and key.split(".")[2] in JAVA_ZONES
            and mine == "")


# (name, predicate over (key, library value, ICU value), reason)
EXPLAINED = [
    ("week", lambda key, mine, icu: key in (
        "date.skeleton.MMMMW", "date.skeleton.yw") and icu == "",
     "CLDR gives these two by plural count; ICU's pattern generator answers "
     "neither way for them on root"),
    ("alias", canonicalized,
     "ICU canonicalizes a deprecated language before it adds subtags; the "
     "table is CLDR's entries as written"),
    ("und", empty_und, "ICU's spelling of an undetermined language"),
    ("java", java_zone,
     "ICU names its own three-letter identifiers, which are not IANA's"),
]


def read(path):
    out = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            key, _, value = line.rstrip("\n").partition("\t")
            if key in out:
                raise SystemExit("compare.py: key twice: " + key)
            out[key] = value
    return out


def main(argv):
    ours, theirs = read(argv[1]), read(argv[2])
    if set(ours) != set(theirs) or not ours:
        print("compare.py: the two files do not hold the same keys")
        return 1
    used = {name: 0 for name, _, _ in EXPLAINED}
    unexplained = []
    compared = unasked = 0
    for key in ours:
        kind = key.split(".")[0]
        mine, icu = normalize(kind, ours[key]), theirs[key]
        if icu == "(unasked)":
            unasked += 1
            continue
        compared += 1
        if mine == icu:
            continue
        for name, predicate, _ in EXPLAINED:
            if predicate(key, mine, icu):
                used[name] += 1
                break
        else:
            unexplained.append((key, mine, icu))
    kinds = {}
    for key, _, _ in unexplained:
        kinds[key.split(".")[0]] = kinds.get(key.split(".")[0], 0) + 1
    for key, mine, icu in unexplained[:200]:
        print("DIFFERS %s\n  library %r\n  ICU     %r" % (key, mine, icu))
    for name, _, reason in EXPLAINED:
        print("explained %5d  %s: %s" % (used[name], name, reason))
    stale = [name for name, count in used.items() if count == 0]
    print("compared %d keys (%d not asked); %d unexplained %s; stale: %s"
          % (compared, unasked, len(unexplained), kinds, stale or "none"))
    return 1 if unexplained or stale else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
