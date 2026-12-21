/*
 * SPDX-License-Identifier: LGPL-3.0-only
 *
 * Copyright (C) 2026 Corey Pennycuff
 *
 * This file is part of Ghoti.io Locale.
 *
 * Ghoti.io Locale is free software: you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License version 3 as published by
 * the Free Software Foundation.
 *
 * Ghoti.io Locale is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
 * details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/**
 * @file
 *
 * The root collation table, read by the collator it is written for.
 *
 * CLDR's own conformance files come first: CollationTest_CLDR_NON_IGNORABLE
 * and _SHIFTED list strings in order, and every one has to sort after, or
 * with, the one before it. The rest is what they do not reach: the settings,
 * the reordering of every script, numbers, unpaired surrogates, and a
 * tailoring laid over the table.
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include <ghoti.io/locale/locale.h>
#include <ghoti.io/unicode/unicode.h>

namespace {

using Codepoints = std::vector<uint32_t>;

struct Opened {
  GUNI_CollationTable table;
  GUNI_Result result;

  Opened() {
    const GLOC_CollationData * data = gloc_root_collation();
    result =
        guni_collation_table_open(&table, data->bytes, data->size, nullptr);
  }
};

const GUNI_CollationTable & root() {
  static const Opened opened;
  EXPECT_EQ(opened.result, GUNI_OK) << guni_result_string(opened.result);
  return opened.table;
}

std::vector<uint16_t> utf16(const Codepoints & text) {
  std::vector<uint16_t> out;
  for (uint32_t cp : text) {
    if (cp > 0xFFFF) {
      out.push_back((uint16_t)(0xD7C0 + (cp >> 10)));
      out.push_back((uint16_t)(0xDC00 + (cp & 0x3FF)));
    }
    else {
      out.push_back((uint16_t)cp);
    }
  }
  return out;
}

int compare(const GUNI_Collator & collator, const std::vector<uint16_t> & a,
    const std::vector<uint16_t> & b) {
  int order = 99;
  EXPECT_EQ(guni_collate_utf16(&collator, a.data(), a.size(), b.data(),
                b.size(), nullptr, nullptr, &order),
      GUNI_OK);
  return order;
}

GUNI_CollationOptions defaults() {
  GUNI_CollationOptions options;
  EXPECT_EQ(guni_collation_table_options(&root(), &options), GUNI_OK);
  return options;
}

int compare(const GUNI_CollationOptions & options, const Codepoints & a,
    const Codepoints & b, const GUNI_CollationTable & table = root()) {
  GUNI_Collator collator;
  EXPECT_EQ(guni_collator_init(&collator, &table, &options), GUNI_OK);
  const int order = compare(collator, utf16(a), utf16(b));
  EXPECT_EQ(compare(collator, utf16(b), utf16(a)), -order);
  return order;
}

/** Every string sorts before the next one. */
void ascending(const GUNI_CollationOptions & options,
    const std::vector<Codepoints> & texts) {
  for (size_t i = 0; i + 1 < texts.size(); i++) {
    EXPECT_EQ(compare(options, texts[i], texts[i + 1]), -1) << i;
  }
}

uint64_t get(const uint8_t * at, int size) {
  uint64_t value = 0;
  for (int i = size - 1; i >= 0; i--) {
    value = value << 8 | at[i];
  }
  return value;
}

TEST(RootCollation, IsOneTableOfThePinnedVersion) {
  const GLOC_CollationData * data = gloc_root_collation();
  ASSERT_NE(data, nullptr);
  EXPECT_EQ(data, gloc_root_collation());
  EXPECT_EQ(get(data->bytes + 12, 4), data->size);
  EXPECT_EQ(get(data->bytes + 16, 4), guni_ucd_version_number());
  EXPECT_NE(get(data->bytes + 24, 8), 0u);
  EXPECT_STREQ(gloc_data_versions()->unicode_version, "17.0.0");
}

TEST(RootCollation, HasTheSettingsOfTheSpecification) {
  const GUNI_CollationOptions options = defaults();
  EXPECT_EQ(options.strength, GUNI_COLLATION_TERTIARY);
  EXPECT_EQ(options.alternate, GUNI_COLLATION_NON_IGNORABLE);
  EXPECT_EQ(options.max_variable, GUNI_COLLATION_MAX_PUNCTUATION);
  EXPECT_EQ(options.case_first, GUNI_COLLATION_CASE_FIRST_OFF);
  EXPECT_FALSE(options.case_level);
  EXPECT_FALSE(options.numeric);
  EXPECT_FALSE(options.backward_secondary);
  EXPECT_EQ(options.reorder_count, 0u);
}

void conformance(const char * name, GUNI_CollationAlternate alternate,
    size_t expected) {
  const std::string path =
      std::string("build/test-data/CollationTest_CLDR_") + name + "_SHORT.txt";
  std::ifstream file(path);
  ASSERT_TRUE(file) << path << " is not there; run the tests with make";
  GUNI_CollationOptions options = defaults();
  options.strength = GUNI_COLLATION_IDENTICAL;
  options.alternate = alternate;
  GUNI_Collator collator;
  ASSERT_EQ(guni_collator_init(&collator, &root(), &options), GUNI_OK);
  std::string line;
  std::string before;
  std::vector<uint16_t> previous;
  size_t lines = 0;
  size_t wrong = 0;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    Codepoints text;
    const char * at = line.c_str();
    char * end = nullptr;
    for (unsigned long cp = std::strtoul(at, &end, 16); end != at;
        cp = std::strtoul(at, &end, 16)) {
      text.push_back((uint32_t)cp);
      at = end;
    }
    ASSERT_FALSE(text.empty()) << line;
    std::vector<uint16_t> units = utf16(text);
    if (lines != 0 && (compare(collator, previous, units) > 0
                          || compare(collator, units, previous) < 0)
        && ++wrong <= 20) {
      ADD_FAILURE() << before << " sorts after " << line;
    }
    previous = std::move(units);
    before = line;
    lines++;
  }
  EXPECT_EQ(wrong, 0u);
  EXPECT_EQ(lines, expected);
}

TEST(RootCollation, PassesTheNonIgnorableConformanceTest) {
  conformance("NON_IGNORABLE", GUNI_COLLATION_NON_IGNORABLE, 206298);
}

TEST(RootCollation, PassesTheShiftedConformanceTest) {
  conformance("SHIFTED", GUNI_COLLATION_SHIFTED, 227809);
}

TEST(RootCollation, OrdersWhatTheConformanceFilesSayLittleOf) {
  ascending(defaults(), {
      {0xFFFE},                            /* below everything */
      {'_'}, {'-'}, {','}, {'.'},          /* punctuation */
      {'`'}, {'$'},                        /* symbols, then currencies */
      {'0'}, {'1'}, {'1', '0'}, {'2'},     /* digits one by one */
      {'a'}, {'A'}, {0xAA}, {'a', 0x301}, {0xC1}, {0xE6}, {'a', 'f'}, {'b'},
      {0xDF, 'a'}, {'s', 's', 'b'}, {'z'}, {0x3B1}, {0x416}, {0x5D0},
      {0x3042}, {0x30A2}, {0x3105},
      {0x4E00}, {0x4E01}, {0x3405}, {0x4E5A}, /* by radical, then strokes */
      {0x9FA0},
      {0x378}, {0xD800}, {0xDC00}, {0xE000}, /* no weight: by code point */
      {0xFFFD}, {0xFFFF},                    /* above everything */
  });
  /* What is equal: a composed character, an ignorable, the length mark. */
  EXPECT_EQ(compare(defaults(), {0xC5}, {0x212B}), 0);
  EXPECT_EQ(compare(defaults(), {'a', 0xAD, 'b'}, {'a', 'b'}), 0);
  /* A prefix: the dot after an l is an accent, and otherwise a character. */
  GUNI_CollationOptions options = defaults();
  options.strength = GUNI_COLLATION_PRIMARY;
  EXPECT_EQ(compare(options, {'l', 0xB7, 'l'}, {'l', 'l'}), 0);
  EXPECT_NE(compare(options, {'n', 0xB7, 'n'}, {'n', 'n'}), 0);
}

TEST(RootCollation, FollowsEachSetting) {
  GUNI_CollationOptions options = defaults();
  options.numeric = true;
  ascending(options, {{'0'}, {'1'}, {'9'}, {'1', '0'}, {'a'}});
  EXPECT_EQ(compare(options, {'0', '7'}, {0x0667}), 0); /* Seven, twice. */

  options = defaults();
  options.strength = GUNI_COLLATION_SECONDARY;
  EXPECT_EQ(compare(options, {'a'}, {'A'}), 0);
  EXPECT_EQ(compare(options, {'a'}, {0xE1}), -1);
  options.strength = GUNI_COLLATION_PRIMARY;
  EXPECT_EQ(compare(options, {'a'}, {0xE1}), 0);
  options.case_level = true;
  EXPECT_EQ(compare(options, {'a'}, {0xE1}), 0);
  EXPECT_EQ(compare(options, {'a'}, {'A'}), -1);

  options = defaults();
  options.case_first = GUNI_COLLATION_CASE_FIRST_UPPER;
  EXPECT_EQ(compare(options, {'a'}, {'A'}), 1);

  options = defaults();
  options.alternate = GUNI_COLLATION_SHIFTED;
  EXPECT_EQ(compare(options, {'a', ' ', 'b'}, {'a', 'b'}), 0);
  EXPECT_EQ(compare(options, {'a', '$', 'b'}, {'a', 'b'}), -1);
  options.max_variable = GUNI_COLLATION_MAX_CURRENCY;
  EXPECT_EQ(compare(options, {'a', '$', 'b'}, {'a', 'b'}), 0);

  options = defaults();
  options.backward_secondary = true;
  EXPECT_EQ(compare(options, {'c', 'o', 't', 0xE9}, {'c', 0xF4, 't', 'e'}), 1);
}

/** A letter of each script, first by every other rule. */
const std::map<std::string, uint32_t> & letters() {
  static const std::map<std::string, uint32_t> map = {{"Latn", 'a'},
      {"Grek", 0x3B1}, {"Cyrl", 0x430}, {"Geor", 0x10D0}, {"Armn", 0x561},
      {"Hebr", 0x5D0}, {"Arab", 0x628}, {"Deva", 0x905}, {"Thai", 0xE01},
      {"Hang", 0xAC00}, {"Hira", 0x3042}, {"Kana", 0x30A2}, {"Bopo", 0x3105},
      {"Hani", 0x4E00}, {"Tang", 0x17000}, {"Egyp", 0x13000},
      {"Khmr", 0x1780}, {"Ethi", 0x1200}, {"Cher", 0x13A0}, {"Copt", 0x2C81}};
  return map;
}

uint32_t code(const std::string & script) {
  return GUNI_COLLATION_SCRIPT(script[0], script[1], script[2], script[3]);
}

TEST(RootCollation, CanPutAnyScriptFirst) {
  /* Every group of the table that has a script's code. */
  const uint8_t * bytes = gloc_root_collation()->bytes;
  const uint8_t * at = bytes + get(bytes + 56 + 6 * 8, 4);
  const size_t count = get(bytes + 56 + 6 * 8 + 4, 4);
  std::map<uint32_t, uint32_t> starts;
  for (size_t i = 0; i < count; i++) {
    starts[(uint32_t)get(at + i * 12, 4)] = (uint32_t)get(at + i * 12 + 4, 4);
  }
  EXPECT_EQ(starts.size(), count);
  for (const auto & [script, letter] : letters()) {
    ASSERT_EQ(starts.count(code(script)), 1u) << script;
    const uint32_t reorder = code(script);
    GUNI_CollationOptions options = defaults();
    options.reorder = &reorder;
    options.reorder_count = 1;
    for (const auto & [other, other_letter] : letters()) {
      if (starts[code(other)] != starts[reorder]) {
        EXPECT_EQ(compare(options, {letter}, {other_letter}), -1)
            << script << ' ' << other;
      }
    }
    EXPECT_EQ(compare(options, {'9'}, {letter}), -1) << script;
  }
  /* One group with several codes. */
  EXPECT_EQ(starts[code("Hira")], starts[code("Hrkt")]);
  EXPECT_EQ(starts[code("Hani")], starts[code("Hans")]);
  EXPECT_EQ(starts[code("Hani")], starts[code("Hant")]);
}

/** A tailoring that gives a few characters an element each. */
std::vector<uint8_t> tailoring(const std::map<uint32_t, uint64_t> & elements) {
  std::vector<uint8_t> out;
  auto put = [&out](uint64_t value, int size) {
    for (int i = 0; i < size; i++) {
      out.push_back((uint8_t)(value >> (8 * i)));
    }
  };
  /* Block 0 of each stage says nothing; then one for each block in use. */
  std::vector<uint32_t> stage3(64);
  std::vector<uint32_t> stage2(64);
  std::vector<uint32_t> stage1(272);
  uint32_t index = 0;
  for (const auto & [cp, element] : elements) {
    (void)element;
    uint32_t & middle = stage1[cp >> 12];
    if (middle == 0) {
      middle = (uint32_t)stage2.size() / 64;
      stage2.resize(stage2.size() + 64);
    }
    uint32_t & last = stage2[middle * 64 + (cp >> 6 & 63)];
    if (last == 0) {
      last = (uint32_t)stage3.size() / 64;
      stage3.resize(stage3.size() + 64);
    }
    stage3[last * 64 + (cp & 63)] = index++ << 9 | 1 << 4 | 2;
  }
  const size_t counts[8] = {
      stage1.size(), stage2.size(), stage3.size(), elements.size(), 0, 0, 0, 0};
  const size_t sizes[8] = {2, 2, 4, 8, 16, 16, 12, 4};
  size_t total = 120;
  for (int i = 0; i < 8; i++) {
    total += counts[i] * sizes[i];
  }
  for (char c : std::string("GUNICOLL")) {
    put((uint8_t)c, 1);
  }
  put(1, 4);
  put(total, 4);
  put(guni_ucd_version_number(), 4);
  put(1, 4);
  put(77, 8);
  put(get(gloc_root_collation()->bytes + 24, 8), 8);
  for (int setting : {3, 0, 1, 0, 0, 0, 0, 0}) {
    put((uint64_t)setting, 1);
  }
  put(0, 8);
  size_t offset = 120;
  for (int i = 0; i < 8; i++) {
    put(offset, 4);
    put(counts[i], 4);
    offset += counts[i] * sizes[i];
  }
  for (uint32_t value : stage1) {
    put(value, 2);
  }
  for (uint32_t value : stage2) {
    put(value, 2);
  }
  for (uint32_t value : stage3) {
    put(value, 4);
  }
  for (const auto & [cp, element] : elements) {
    (void)cp;
    put(element, 8);
  }
  return out;
}

/** The primary weight of a character that has common weights below it. */
uint64_t primary(uint32_t cp) {
  const uint8_t * bytes = gloc_root_collation()->bytes;
  auto section = [bytes](int i) { return bytes + get(bytes + 56 + i * 8, 4); };
  const uint64_t block = get(section(0) + 2 * (cp >> 12), 2);
  const uint64_t inner =
      get(section(1) + 2 * (block * 64 + (cp >> 6 & 63)), 2);
  const uint64_t value = get(section(2) + 4 * (inner * 64 + (cp & 63)), 4);
  EXPECT_EQ(value & 7, 1u) << cp;
  return value & ~(uint64_t)15;
}

TEST(RootCollation, HasRoomForATailoring) {
  const uint64_t common = 0x0800u << 16 | 0x100u << 2;
  /* As many secondary and tertiary steps as any CLDR 48.2 tailoring takes in
   * one place, over "a" and before what follows it in the root. */
  std::map<uint32_t, uint64_t> rules;
  for (uint32_t i = 0; i < 43; i++) {
    rules[0xE000 + i] = primary('a') << 32 | common | (uint64_t)(i + 1) << 2;
  }
  for (uint32_t i = 0; i < 103; i++) {
    rules[0xE100 + i] = primary('a') << 32 | common | (uint64_t)(i + 1) << 16;
  }
  /* And letters after "z", as Danish has them. */
  rules[0xE6] = (primary('z') + 16) << 32 | common;
  rules[0xF8] = (primary('z') + 32) << 32 | common;
  const std::vector<uint8_t> bytes = tailoring(rules);
  GUNI_CollationTable table;
  ASSERT_EQ(guni_collation_table_open(
                &table, bytes.data(), bytes.size(), &root()),
      GUNI_OK);
  const GUNI_CollationOptions options = defaults();
  Codepoints before = {'a'};
  for (uint32_t cp = 0xE000; cp < 0xE000 + 43; cp++) {
    EXPECT_EQ(compare(options, before, {cp}, table), -1) << cp;
    before = {cp};
  }
  EXPECT_EQ(compare(options, before, {'A'}, table), -1);
  EXPECT_EQ(compare(options, {'A'}, {0xE100}, table), -1);
  before = {'A'};
  for (uint32_t cp = 0xE100; cp < 0xE100 + 103; cp++) {
    EXPECT_EQ(compare(options, before, {cp}, table), -1) << cp;
    before = {cp};
  }
  EXPECT_EQ(compare(options, before, {'a', 'a'}, table), -1);
  EXPECT_EQ(compare(options, {'z'}, {0xE6}, table), -1);
  EXPECT_EQ(compare(options, {0xE6}, {0xF8}, table), -1);
  EXPECT_EQ(compare(options, {0xF8}, {0x3B1}, table), -1);
  EXPECT_EQ(compare(options, {0xF8}, {'z'}), -1); /* The root is as it was. */

  /* The gap between any two primary weights, and what is kept for Han
   * characters in an order of their own: before the first of the root's. */
  EXPECT_GE(primary('b') - primary('a'), 16u * 200);
  const uint8_t * root_bytes = gloc_root_collation()->bytes;
  const uint8_t * groups = root_bytes + get(root_bytes + 56 + 6 * 8, 4);
  uint64_t han = 0;
  for (size_t i = 0; i < get(root_bytes + 56 + 6 * 8 + 4, 4); i++) {
    if (get(groups + i * 12, 4) == code("Hani")) {
      han = get(groups + i * 12 + 4, 4);
    }
  }
  ASSERT_NE(han, 0u);
  EXPECT_GT(primary(0x4E00) - han, 16u * 110000);
}

} // namespace

int main(int argc, char ** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
