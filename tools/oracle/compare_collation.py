#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-3.0-only
#
# Copyright (C) 2026 Corey Pennycuff
#
# This file is part of Ghoti.io Locale.
"""Compare the library's order of strings with ICU's.

    compare_collation.py <questions> <library's answers> <ICU's answers>

ICU answers each question twice, from its sort keys and from ucol_strcoll. The
two can differ, and then the library has to agree with one of them. Where it
agrees with neither, the difference must be named below with its reason, or
the run fails. A named difference that no longer occurs fails it too.
"""

import sys


def merged_quaternary(settings, a, b):
    """U+FFFE is above a shifted character at ICU's fourth level.

    UTS #35 asks for its lowest weight at the first and the identical level,
    and leaves the others open. The library's collator gives it one at every
    level, so that joining fields with U+FFFE always sorts by one field after
    another. In ICU an empty field sorts after one that holds a space.
    """
    strength, alternate = settings.split()[:2]
    return (int(strength) >= 4 and alternate == "1"
            and ("FFFE" in a.split() or "FFFE" in b.split()))


EXPLAINED = [merged_quaternary]

# At least this many questions, or the run has not asked what it should.
LEAST = 700000


def main(argv):
    with open(argv[1], encoding="ascii") as f:
        questions = f.read().splitlines()
    with open(argv[2], encoding="ascii") as f:
        ours = f.read().splitlines()
    with open(argv[3], encoding="ascii") as f:
        theirs = f.read().splitlines()
    if len(questions) != len(ours) or len(ours) != len(theirs):
        print("compare_collation.py: %d questions, %d answers and %d from ICU"
              % (len(questions), len(ours), len(theirs)))
        return 1
    counts = {"both": 0, "sort keys only": 0, "strcoll only": 0}
    signs = dict.fromkeys("<=>", 0)
    used = dict.fromkeys(EXPLAINED, 0)
    unexplained = []
    for question, mine, icu in zip(questions, ours, theirs):
        signs[mine] += 1
        if mine == icu[0] or mine == icu[1]:
            counts["both" if icu[0] == icu[1] else "sort keys only"
                   if mine == icu[0] else "strcoll only"] += 1
            continue
        settings, a, b = question.split("\t")
        for reason in EXPLAINED:
            if reason(settings, a, b):
                used[reason] += 1
                break
        else:
            unexplained.append((question, mine, icu))
    for question, mine, icu in unexplained[:50]:
        print("DIFFERS %s\n  library %s, ICU %s" % (question, mine, icu))
    print("compared %d pairs (%s): agrees with %s"
          % (len(ours), ", ".join("%d %s" % (n, s) for s, n in signs.items()),
             ", ".join("%s %d" % item for item in counts.items())))
    for reason, count in used.items():
        print("explained %5d  %s: %s" % (count, reason.__name__,
                                         reason.__doc__.split("\n")[0]))
    stale = [reason.__name__ for reason, count in used.items() if count == 0]
    print("%d unexplained; stale: %s"
          % (len(unexplained), ", ".join(stale) or "none"))
    if len(ours) < LEAST or not all(signs.values()):
        print("compare_collation.py: too few questions, or all alike")
        return 1
    return 1 if unexplained or stale else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
