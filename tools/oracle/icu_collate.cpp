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
 * ICU's side of the collation comparison: answers each line that
 * collation_questions.py or gloc_collate wrote, with two of <, = and >. The
 * first is from the sort keys, which are how UTS #10 defines the order; the
 * second is what ucol_strcoll says.
 */

#include <unicode/ucol.h>
#include <unicode/uscript.h>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

static UErrorCode status = U_ZERO_ERROR;

static void check(const char * what) {
  if (U_FAILURE(status)) {
    std::cerr << "icu_collate: " << what << ": " << u_errorName(status) << '\n';
    std::exit(1);
  }
}

static UCollator * open(const std::string & settings) {
  std::istringstream in(settings);
  int n[7];
  for (int & value : n) {
    in >> value;
  }
  std::string names;
  in >> names;
  UCollator * collator = ucol_open("root", &status);
  check("open");
  static const UColAttributeValue strengths[] = {UCOL_PRIMARY, UCOL_SECONDARY,
      UCOL_TERTIARY, UCOL_QUATERNARY, UCOL_IDENTICAL};
  static const UColReorderCode variables[] = {UCOL_REORDER_CODE_SPACE,
      UCOL_REORDER_CODE_PUNCTUATION, UCOL_REORDER_CODE_SYMBOL,
      UCOL_REORDER_CODE_CURRENCY};
  static const UColAttributeValue firsts[] = {
      UCOL_OFF, UCOL_LOWER_FIRST, UCOL_UPPER_FIRST};
  auto set = [collator](UColAttribute attribute, UColAttributeValue value) {
    ucol_setAttribute(collator, attribute, value, &status);
    check("setAttribute");
  };
  set(UCOL_STRENGTH, strengths[n[0] - 1]);
  set(UCOL_ALTERNATE_HANDLING, n[1] ? UCOL_SHIFTED : UCOL_NON_IGNORABLE);
  ucol_setMaxVariable(collator, variables[n[2]], &status);
  check("setMaxVariable");
  set(UCOL_CASE_FIRST, firsts[n[3]]);
  set(UCOL_CASE_LEVEL, n[4] ? UCOL_ON : UCOL_OFF);
  set(UCOL_NUMERIC_COLLATION, n[5] ? UCOL_ON : UCOL_OFF);
  set(UCOL_FRENCH_COLLATION, n[6] ? UCOL_ON : UCOL_OFF);
  set(UCOL_NORMALIZATION_MODE, UCOL_ON);
  if (names != "-") {
    static const std::map<std::string, int32_t> core = {
        {"space", UCOL_REORDER_CODE_SPACE},
        {"punct", UCOL_REORDER_CODE_PUNCTUATION},
        {"symbol", UCOL_REORDER_CODE_SYMBOL},
        {"currency", UCOL_REORDER_CODE_CURRENCY},
        {"digit", UCOL_REORDER_CODE_DIGIT}};
    std::vector<int32_t> codes;
    std::istringstream list(names);
    for (std::string name; std::getline(list, name, ',');) {
      auto found = core.find(name);
      codes.push_back(found != core.end()
              ? found->second
              : u_getPropertyValueEnum(UCHAR_SCRIPT, name.c_str()));
    }
    ucol_setReorderCodes(
        collator, codes.data(), (int32_t)codes.size(), &status);
    check("setReorderCodes");
  }
  return collator;
}

static std::vector<UChar> units(const std::string & text) {
  std::vector<UChar> out;
  std::istringstream in(text);
  for (std::string unit; in >> unit;) {
    out.push_back((UChar)std::stoul(unit, nullptr, 16));
  }
  return out;
}

static std::vector<uint8_t> key(
    const UCollator * collator, const std::vector<UChar> & text) {
  std::vector<uint8_t> out(256);
  int32_t length = 0;
  while ((length = ucol_getSortKey(collator, text.data(), (int32_t)text.size(),
              out.data(), (int32_t)out.size()))
      > (int32_t)out.size()) {
    out.resize((size_t)length);
  }
  out.resize((size_t)length);
  return out;
}

int main(int, char ** argv) {
  std::map<std::string, UCollator *> collators;
  std::ifstream file(argv[1]);
  for (std::string line; std::getline(file, line);) {
    const size_t first = line.find('\t');
    const size_t second = line.find('\t', first + 1);
    UCollator *& collator = collators[line.substr(0, first)];
    if (collator == nullptr) {
      collator = open(line.substr(0, first));
    }
    const std::vector<UChar> a =
        units(line.substr(first + 1, second - first - 1));
    const std::vector<UChar> b = units(line.substr(second + 1));
    const UCollationResult order = ucol_strcoll(collator, a.data(),
        (int32_t)a.size(), b.data(), (int32_t)b.size());
    const std::vector<uint8_t> key_a = key(collator, a);
    const std::vector<uint8_t> key_b = key(collator, b);
    std::cout << (key_a < key_b ? '<' : key_a == key_b ? '=' : '>')
              << (order == UCOL_LESS         ? '<'
                         : order == UCOL_EQUAL ? '='
                                               : '>')
              << '\n';
  }
  return 0;
}
