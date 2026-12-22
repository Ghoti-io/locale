#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-3.0-only
#
# Copyright (C) 2026 Corey Pennycuff
#
# This file is part of Ghoti.io Locale.
"""Compare und's default date and time formats with V8's and ICU's.

    compare_dates.py <dir> <command that runs gloc_dates>

<dir> holds what run_dates.sh wrote. Two things are compared and kept apart:
the text, and the offset each side's time zone data gives.

The text has to agree for every question. Where the offsets differ, the library
is asked again at the reference's offset, so that no question is left out of
the comparison because of its zone.

An offset may differ for one of two reasons, and the run fails for any other:

  merged    Before 1970 only. The zone database can be built with the zones that
            agree since 1970 merged into one, as ICU and V8 build it, or with
            each one's own history, as some distributors do, and the library
            reads the host's. The zone has to be one V8 was seen to have merged.
  release   The two sides name different releases of the zone database. The
            zones are printed, since the releases' notes should account for
            them.
"""

import collections
import re
import subprocess
import sys

REFERENCES = ["icu", "lkt", "vai"]


def read(path):
    with open(path, encoding="utf-8") as f:
        return [line.rstrip("\n").split("\t") for line in f]


def release(text):
    return re.search(r"zones (\S+)", text).group(1)


def ask(command, questions, *arguments):
    done = subprocess.run(command + list(arguments), text=True, check=True,
                          input="".join("%s\t%s\n" % q for q in questions),
                          stdout=subprocess.PIPE)
    return [line.split("\t") for line in done.stdout.splitlines()]


def main(argv):
    directory, command = argv[1], argv[2:]
    questions = [tuple(q) for q in read(directory + "/questions.txt")]
    ours = ask(command, questions)
    if not questions or len(ours) != len(questions):
        print("compare_dates.py: %d questions, %d answers"
              % (len(questions), len(ours)))
        return 1
    failed = False
    merged = {row[0] for row in read(directory + "/merged.txt")}
    version = subprocess.run(command + ["version"], text=True, check=True,
                             stdout=subprocess.PIPE).stdout
    print(version, end="")
    for name in REFERENCES:
        theirs = read("%s/dates_%s.txt" % (directory, name))
        if len(theirs) != len(questions):
            print("compare_dates.py: %s: %d answers" % (name, len(theirs)))
            return 1
        with open("%s/dates_%s.version" % (directory, name),
                  encoding="utf-8") as f:
            text = f.read()
        print("\n" + text, end="")
        releases_differ = release(version) != release(text)
        same = again = 0
        moved = collections.Counter()
        retry = []
        wrong = []
        for question, mine, other in zip(questions, ours, theirs):
            if len(other) != 4 or other[0] == "(no zone)":
                wrong.append((question, mine, other))
            elif mine[0] == other[0]:
                if mine == other:
                    same += 1
                else:
                    wrong.append((question, mine, other))
            else:
                cause = ("merged" if int(question[1]) < 0
                         and question[0] in merged else
                         "release" if releases_differ else "UNEXPLAINED")
                moved[cause, question[0]] += 1
                retry.append(((other[0], question[1]), question, other))
        for (_, question, other), mine in zip(
                retry, ask(command, [r[0] for r in retry], "fixed")
                if retry else []):
            if mine == other:
                again += 1
            else:
                wrong.append((question, mine, other))
        print("%s: %d questions, %d formats: text agrees for %d at the "
              "library's offset and %d at the reference's; %d differ"
              % (name, len(questions), 3 * len(questions), same, again,
                 len(wrong)))
        for question, mine, other in wrong[:20]:
            print("DIFFERS %s\n  library %r\n  %s %r"
                  % (question, mine, name, other))
        failed = failed or bool(wrong) or same == 0
        for cause in ("merged", "release", "UNEXPLAINED"):
            zones = sorted(z for c, z in moved if c == cause)
            if zones:
                print("  offset differs, %s: %d zones, %d instants: %s" % (
                    cause, len(zones), sum(moved[cause, z] for z in zones),
                    " ".join(zones)))
                failed = failed or cause == "UNEXPLAINED"
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
