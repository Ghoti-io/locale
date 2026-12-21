# SPDX-License-Identifier: LGPL-3.0-only
#
# Copyright (C) 2026 Corey Pennycuff
#
# This file is part of Ghoti.io Locale.
#
# Ghoti.io Locale is free software: you can redistribute it and/or modify it
# under the terms of the GNU Lesser General Public License version 3 as
# published by the Free Software Foundation.
"""The root collation table, from FractionalUCA.txt.

The format is the collator's: documentation/collation-table.md of the Ghoti.io
Unicode library, which this is written from. gen_tables.py runs it.

FractionalUCA.txt gives every weight as a fraction, whose digits mean only an
order. So the distinct weights of each level are sorted and given integers with
gaps between, wide enough for a tailoring to be made without moving any of
them. What a gap has to hold was measured over CLDR 48.2's own tailorings. The
longest chain after one position has 1,170 primaries (the emoji order), 103
secondaries, or 43 tertiaries; and 102,090 primaries where Han characters are
given an order of their own (Chinese by strokes).

Choices the file leaves open:

- Han characters are in the radical-stroke order of its [radical] lines, which
  CLDR's CJK tailorings assume the root to have. The implicit weights of
  UTS #10 are the other permitted order.
- A character with no mapping is weighted by its code point, after everything
  in a script. So is an unpaired surrogate: UTS #10 section 10.1.1.
"""

import hashlib
import re
import struct

MAGIC = b"GUNICOLL"
FORMAT = 1
COMMON_SECONDARY = 0x0800
COMMON_TERTIARY = 0x0100

PRIMARY_STEP = 0x1000
GROUP_SLACK = 0x10000
HAN_GAP = 0x10000000
HAN_STEP = 64
UNASSIGNED_STEP = 16

TAG_PRIMARY, TAG_ELEMENTS, TAG_CONTRACTION = 1, 2, 3
TAG_PREFIX, TAG_SEPARATOR, TAG_NONE = 4, 5, 6
UNSAFE = 8

CORE_GROUPS = ("SPACE", "PUNCTUATION", "SYMBOL", "CURRENCY", "DIGIT")
OTHERS = 6
# Codes with no boundary of their own: they share another's weights.
ALIASES = {"Hira": ["Hrkt"]}


class CollationError(Exception):
    pass


def fraction(text):
    return bytes(int(byte, 16) for byte in text.split())


class Element:
    """A primary, a secondary and a tertiary fraction, and the case bits."""

    __slots__ = ("primary", "secondary", "tertiary", "cased")

    def __init__(self, primary, secondary, tertiary, cased):
        self.primary = primary
        self.secondary = secondary
        self.tertiary = tertiary
        self.cased = cased

    def key(self):
        return (self.primary, self.secondary, self.tertiary, self.cased)


def split_case(text):
    """The case is in the top two bits of a tertiary weight."""
    weight = fraction(text)
    if not weight:
        return weight, 0
    cased = weight[0] >> 6
    if cased not in (0, 2):
        raise CollationError("case bits %d in the root" % cased)
    return bytes([weight[0] & 0x3F]) + weight[1:], cased


def ideographs(text):
    """The characters of the [radical] lines, in order."""
    out = []
    lines = re.findall(r"^\[radical (.*)\]$", text, re.M)
    if not lines or lines[-1] != "end":
        raise CollationError("no [radical end] line")
    for line in lines[:-1]:
        body = line.split(":", 1)[1]
        index = 0
        while index < len(body):
            first = ord(body[index])
            last = first
            if body[index + 1:index + 2] == "-":
                last = ord(body[index + 2])
                index += 2
            out.extend(range(first, last + 1))
            index += 1
    if len(set(out)) != len(out):
        raise CollationError("an ideograph is on two [radical] lines")
    declared = re.search(r"^\[Unified_Ideograph (.*)\]$", text, re.M)
    listed = set()
    for item in declared.group(1).split():
        ends = [int(end, 16) for end in item.split("..")]
        listed.update(range(ends[0], ends[-1] + 1))
    if listed != set(out):
        raise CollationError("[radical] and [Unified_Ideograph] differ")
    return out


class Source:
    """FractionalUCA.txt, read."""

    def __init__(self, text, metadata, decomposed):
        self.han = {cp: index for index, cp in enumerate(ideographs(text))}
        self.entries = {}     # (prefix, sequence) -> elements
        self.boundaries = []  # (fraction, name or sample character)
        self.numeric = None
        self.unassigned = None
        line_re = re.compile(
            r"^([0-9A-F ]+)(?:\| ([0-9A-F ]+))?;\s*(\[.*\])\s*(?:#\s*(.*))?$")
        for line in text.splitlines():
            line = line.strip()
            if not line or line[0] in "#[":
                continue
            match = line_re.match(line)
            if not match:
                raise CollationError("a line this does not read: " + line)
            sequence = tuple(int(cp, 16) for cp in match.group(1).split())
            prefix = ()
            if match.group(2):
                prefix = sequence
                sequence = tuple(int(cp, 16)
                                 for cp in match.group(2).split())
            comment = match.group(4) or ""
            if sequence[0] == 0xFDD1 and len(sequence) == 2:
                self.boundary(sequence[1], match.group(3), comment)
                continue
            if sequence[0] == 0xFDD0 and len(sequence) == 2:
                if sequence[1] == 0x34:
                    self.numeric = self.primary_of(match.group(3))
                # The others are ends of ranges that hold nothing, and weights
                # that no character has.
                continue
            elements = [self.element(item) for item in
                        re.findall(r"\[([^\]]*)\]", match.group(3))]
            elements = [e for e in elements if e.key() != (b"", b"", b"", 0)]
            if any(cp in decomposed for cp in prefix + sequence):
                continue  # Text is decomposed before it is looked up.
            if (prefix, sequence) in self.entries:
                raise CollationError("mapped twice: " + line)
            self.entries[(prefix, sequence)] = elements
        if self.numeric is None or self.unassigned is None:
            raise CollationError("a boundary is missing")
        self.metadata(text, metadata)

    @staticmethod
    def primary_of(text):
        match = re.fullmatch(r"\[([0-9A-F ]+), 05, 05\]", text)
        if not match:
            raise CollationError("not a boundary: " + text)
        return fraction(match.group(1))

    def boundary(self, sample, text, comment):
        primary = self.primary_of(text)
        name = comment.split(" first primary")[0]
        if name == "unassigned":
            self.unassigned = primary
        else:
            self.boundaries.append((primary, name, sample))

    def element(self, text):
        fields = [field.strip() for field in text.split(",")]
        if not fields[0].startswith("U+"):
            if len(fields) != 3:
                raise CollationError("not an element: " + text)
            tertiary, cased = split_case(fields[2])
            return Element(fraction(fields[0]), fraction(fields[1]),
                           tertiary, cased)
        # [U+4E36], [U+4E36, 10] and [U+4E36, 70, 20]: the weights of another
        # character with the last one or two replaced.
        cp = int(fields[0][2:], 16)
        if cp in self.han:
            base = Element(cp, b"\5", b"\5", 0)
        else:
            found = self.entries.get(((), (cp,)))
            if found is None or len(found) != 1:
                raise CollationError("refers to what is not there: " + text)
            base = Element(*found[0].key())
        if len(fields) > 1:
            base.tertiary, base.cased = split_case(fields[-1])
        if len(fields) > 2:
            base.secondary = fraction(fields[1])
        return base

    def metadata(self, text, metadata):
        """Turn the boundaries into groups with ISO 15924 codes."""
        known = set(re.findall(r"^\[reorderingTokens\s+(\S+)", text, re.M))
        samples = {}
        for line in metadata.splitlines():
            if line and line[0] != "#":
                fields = [field.strip() for field in line.split(";")]
                if fields[0] in known:
                    samples.setdefault(int(fields[2], 16), []).append(
                        fields[0])
        groups = []
        for primary, name, sample in self.boundaries:
            if name in CORE_GROUPS:
                groups.append((primary, [CORE_GROUPS.index(name) + 1]))
                continue
            scripts = samples.get(sample)
            if not scripts:
                raise CollationError("no script for the boundary " + name)
            for script in list(scripts):
                scripts = scripts + ALIASES.get(script, [])
            groups.append((primary, [int.from_bytes(s.encode("ascii"), "big")
                                     for s in scripts]))
        # Two scripts at one boundary, such as Hiragana and Katakana, are one.
        merged = []
        for primary, codes in groups:
            if merged and merged[-1][0] == primary:
                merged[-1][1].extend(codes)
            elif merged and merged[-1][0] > primary:
                raise CollationError("boundaries out of order")
            else:
                merged.append((primary, list(codes)))
        if [codes for _p, codes in merged[:5]] != [[1], [2], [3], [4], [5]]:
            raise CollationError("the core groups are not first")
        self.groups = merged


class Weights:
    """The integers that stand for the fractions."""

    def __init__(self, source):
        primaries = set()
        in_primary, in_secondary = set(), set()
        above, alone = set(), set()
        for elements in source.entries.values():
            for e in elements:
                if e.primary and isinstance(e.primary, bytes):
                    primaries.add(e.primary)
                if e.primary:
                    in_primary.add(e.secondary)
                elif e.secondary:
                    in_secondary.add(e.secondary)
                if e.secondary:
                    above.add(e.tertiary)
                elif e.tertiary:
                    alone.add(e.tertiary)
        self.secondary = self.spread(
            in_primary, COMMON_SECONDARY, 0x200, 0x100, 0x3F00)
        self.secondary.update(self.spread(
            in_secondary, None, 0x4000, 0x80, 0xFFFF))
        self.tertiary = self.spread(
            above, COMMON_TERTIARY, 0x40, 0x5A, 0xE00)
        self.tertiary.update(self.spread(alone, None, 0xF00, 0x40, 0xFFF))
        self.place(source, primaries)

    @staticmethod
    def spread(weights, common, first, step, limit):
        """Integers for fractions; the common one, 05, where it has to be."""
        weights = sorted(weights)
        out = {}
        if common is None:
            for index, weight in enumerate(weights):
                out[weight] = first + index * step
        else:
            lower = [w for w in weights if w < b"\5"]
            for index, weight in enumerate(lower):
                out[weight] = common * (index + 1) // (len(lower) + 1)
            for index, weight in enumerate(w for w in weights if w >= b"\5"):
                if index == 0 and weight != b"\5":
                    raise CollationError("no common weight")
                out[weight] = common + index * step
        if out and max(out.values()) >= limit:
            raise CollationError("the weights of a level do not fit")
        return out

    def place(self, source, primaries):
        self.primary = {}
        self.groups = []
        special = {}
        for cp in (0xFFFD, 0xFFFE, 0xFFFF):
            element, = source.entries[((), (cp,))]
            special[cp] = element.primary
            primaries.discard(element.primary)
        ordered = sorted(primaries)
        at = 0x10000
        position = 0
        if ordered[0] < source.groups[0][0]:
            raise CollationError("a primary before the first group")
        han_group = len(source.groups) - 1
        if int.from_bytes(b"Hani", "big") not in source.groups[han_group][1]:
            raise CollationError("Hani is not the last script")
        for index, (start, codes) in enumerate(source.groups):
            begin = at
            at += PRIMARY_STEP
            end = (source.groups[index + 1][0] if index < han_group
                   else source.unassigned)
            if codes == [5]:
                if source.numeric <= start or ordered[position] \
                        <= source.numeric:
                    raise CollationError("numbers are not first in digits")
                self.numeric = at
                at += PRIMARY_STEP
            while position < len(ordered) and ordered[position] < end:
                self.primary[ordered[position]] = at
                at += PRIMARY_STEP
                position += 1
            if index == han_group:
                at += HAN_GAP
                for order in range(len(source.han)):
                    self.primary[order] = at
                    at += HAN_STEP
                at += HAN_GAP
            at += GROUP_SLACK
            self.groups.extend((code, begin, at) for code in codes)
        if position != len(ordered):
            raise CollationError("a primary after the last group")
        self.unassigned = at
        at += 0x110000 * UNASSIGNED_STEP + GROUP_SLACK
        self.groups.append((OTHERS, self.unassigned, at))
        for cp in (0xFFFD, 0xFFFF):
            at += PRIMARY_STEP
            self.primary[special[cp]] = at
        if at > 0xFFFFFFFF:
            raise CollationError("the primary weights do not fit")
        if special[0xFFFE] != b"\2":
            raise CollationError("U+FFFE is not the lowest")

    def element(self, source, e):
        primary = 0
        if isinstance(e.primary, int):
            primary = self.primary[source.han[e.primary]]
        elif e.primary:
            primary = self.primary[e.primary]
        secondary = self.secondary[e.secondary] if e.secondary else 0
        tertiary = self.tertiary[e.tertiary] if e.tertiary else 0
        return (primary << 32 | secondary << 16 | e.cased << 14
                | tertiary << 2)


class Tree:
    def __init__(self):
        self.value = TAG_NONE
        self.children = {}

    def at(self, path):
        node = self
        for cp in path:
            node = node.children.setdefault(cp, Tree())
        return node


class Table:
    def __init__(self, source, weights, unicode_version):
        self.elements = []
        self.runs = {}
        self.nodes = []
        self.weights = weights
        self.version = unicode_version
        unsafe = set()
        characters = {}
        for (prefix, sequence), elements in sorted(source.entries.items()):
            if sequence == (0xFFFE,):
                continue
            if 0xFFFE in prefix + sequence:
                raise CollationError("U+FFFE in a context")
            value = self.value([weights.element(source, e) for e in elements])
            trees = characters.setdefault(sequence[0], {})
            trees.setdefault(prefix, Tree()).at(sequence[1:]).value = value
            unsafe.update(sequence[1:])
            if prefix:
                unsafe.update(prefix[1:])
                unsafe.add(sequence[0])
        values = {cp: weights.primary[order] | TAG_PRIMARY
                  for cp, order in source.han.items()}
        for cp in sorted(characters):
            trees = characters[cp]
            plain = trees.setdefault((), Tree())
            if plain.value == TAG_NONE:
                plain.value = values.get(cp, 0)
            if len(trees) == 1:
                values[cp] = self.tree_value(plain, cp)
                continue
            backward = Tree()
            for prefix in sorted(trees):
                backward.at(reversed(prefix)).value = self.tree_value(
                    trees[prefix], cp)
            values[cp] = self.place(backward, cp, 1) << 4 | TAG_PREFIX
        values[0xFFFE] = TAG_SEPARATOR
        for cp in unsafe:
            values[cp] = values.get(cp, 0) | UNSAFE
        self.stages(values)

    def value(self, elements):
        common = COMMON_SECONDARY << 16 | COMMON_TERTIARY << 2
        if len(elements) == 1 and elements[0] & 0xFFFFFFFF == common \
                and elements[0] >> 32 and elements[0] >> 32 & 15 == 0:
            return elements[0] >> 32 | TAG_PRIMARY
        if len(elements) > 31:
            raise CollationError("an expansion longer than 31")
        key = tuple(elements)
        if key not in self.runs:
            self.runs[key] = len(self.elements)
            self.elements.extend(elements)
        return self.runs[key] << 9 | len(elements) << 4 | TAG_ELEMENTS

    def tree_value(self, tree, cp):
        if not tree.children:
            return tree.value
        return self.place(tree, cp, 0) << 4 | TAG_CONTRACTION

    def place(self, tree, cp, kind):
        """Nodes in breadth-first order, so that children are together."""
        root = len(self.nodes)
        self.nodes.append([cp, tree.value, 0, 0, 1, kind])
        queue = [(tree, root)]
        for node, index in queue:
            if not node.children:
                continue
            self.nodes[index][2] = len(self.nodes)
            self.nodes[index][3] = len(node.children)
            depth = self.nodes[index][4] + 1
            for child in sorted(node.children):
                below = node.children[child]
                queue.append((below, len(self.nodes)))
                self.nodes.append([child, below.value, 0, 0, depth, kind])
        return root

    def stages(self, values):
        blocks3, blocks2 = {}, {}
        self.stage1, self.stage2, self.stage3 = [], [], []
        for top in range(272):
            middle = []
            for index in range(64):
                start = (top * 64 + index) * 64
                block = tuple(values.get(cp, 0)
                              for cp in range(start, start + 64))
                if block not in blocks3:
                    blocks3[block] = len(blocks3)
                    self.stage3.extend(block)
                middle.append(blocks3[block])
            middle = tuple(middle)
            if middle not in blocks2:
                blocks2[middle] = len(blocks2)
                self.stage2.extend(middle)
            self.stage1.append(blocks2[middle])

    def bytes(self, identity):
        implicit = struct.pack("<4I", 0, 0x10FFFF, self.weights.unassigned,
                               UNASSIGNED_STEP)
        sections = [
            (2, struct.pack("<%dH" % len(self.stage1), *self.stage1)),
            (2, struct.pack("<%dH" % len(self.stage2), *self.stage2)),
            (4, struct.pack("<%dI" % len(self.stage3), *self.stage3)),
            (8, struct.pack("<%dQ" % len(self.elements), *self.elements)),
            (16, b"".join(struct.pack("<3IH2B", *n) for n in self.nodes)),
            (16, implicit),
            (12, b"".join(struct.pack("<3I", *g)
                          for g in self.weights.groups)),
            (4, b""),
        ]
        offset = 120
        directory = b""
        for size, data in sections:
            directory += struct.pack("<2I", offset, len(data) // size)
            offset += len(data)
        major, minor, patch = (int(n) for n in self.version.split("."))
        # The settings are UTS #35's defaults: tertiary, non-ignorable,
        # punctuation, and the rest off.
        return (MAGIC + struct.pack(
            "<4I2Q8B2I", FORMAT, offset, major << 16 | minor << 8 | patch, 0,
            identity, 0, 3, 0, 1, 0, 0, 0, 0, 0, self.weights.numeric, 0)
            + directory + b"".join(data for _size, data in sections))


def decomposing(unicode_data):
    """The characters with a canonical decomposition, from UnicodeData.txt."""
    out = set()
    for line in unicode_data.splitlines():
        fields = line.split(";")
        if fields[5] and fields[5][0] != "<":
            out.add(int(fields[0], 16))
    return out


def root_table(fractional, metadata, unicode_data, unicode_version):
    source = Source(fractional, metadata, decomposing(unicode_data))
    table = Table(source, Weights(source), unicode_version)
    # A tailoring names the table it was made over by this number, so it has
    # to change whenever anything in the table does.
    digest = hashlib.sha256(table.bytes(0)).digest()
    return table.bytes(int.from_bytes(digest[:8], "little") or 1)
