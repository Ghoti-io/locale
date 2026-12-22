#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-3.0-only
#
# Copyright (C) 2026 Corey Pennycuff
#
# This file is part of Ghoti.io Locale.
"""Print the "zone<tab>milliseconds" questions of the default-format gate.

    date_questions.py <zones.txt> <instants per zone>

Every zone named in the file is asked about the ends of ECMAScript's range,
the change of era, and instants drawn from ranges that each find something:
the whole range, the years written with fewer than five digits, the years with
transitions in them, and the hours around noon and midnight. The draw is
seeded, so the questions are the same on every run.
"""

import random
import sys

END = 8640000000000000
YEAR = 31556952000
FIXED = [0, -1, END, -END, END - 1, 1 - END, -62135596800000, -62135596800001,
         -62198755200000, 253402300799999, 253402300800000]


def main(argv):
    zones = open(argv[1], encoding="utf-8").read().split()
    count = int(argv[2])
    draw = random.Random(20261221)
    if not zones:
        raise SystemExit("date_questions.py: no zones")
    for zone in zones:
        instants = list(FIXED)
        for i in range(count):
            kind = i % 4
            if kind == 0:
                instants.append(draw.randint(-END, END))
            elif kind == 1:
                instants.append(draw.randint(-2970 * YEAR, 8029 * YEAR))
            elif kind == 2:
                instants.append(draw.randint(-120 * YEAR, 130 * YEAR))
            else:
                half_days = draw.randint(-1400000, 100000)
                instants.append(half_days * 43200000
                                + draw.randint(-3600000, 3600000))
        for millis in instants:
            print("%s\t%d" % (zone, millis))


if __name__ == "__main__":
    main(sys.argv)
