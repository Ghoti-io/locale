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
 * Answers, from ICU alone, the keys tools/oracle/gloc_dump.c prints. Reads that
 * dump only for its keys, and prints "key<tab>value" for each.
 */

#include <unicode/dtptngen.h>
#include <unicode/numsys.h>
#include <unicode/tznames.h>
#include <unicode/ucal.h>
#include <unicode/ucurr.h>
#include <unicode/udat.h>
#include <unicode/ulistformatter.h>
#include <unicode/uloc.h>
#include <unicode/unistr.h>
#include <unicode/unum.h>
#include <unicode/upluralrules.h>
#include <unicode/uenum.h>
#include <unicode/ures.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using icu::UnicodeString;

static std::string utf8(const UChar * s, int32_t n) {
  std::string out;
  UnicodeString(s, n).toUTF8String(out);
  return out;
}

static std::vector<std::string> split(const std::string & s, char sep) {
  std::vector<std::string> out;
  size_t start = 0;
  for (size_t i = 0; i <= s.size(); i++) {
    if (i == s.size() || s[i] == sep) {
      out.push_back(s.substr(start, i - start));
      start = i + 1;
    }
  }
  return out;
}

static std::string number(const std::vector<std::string> & k) {
  const std::string locale = "root@numbers=" + k[1];
  UErrorCode status = U_ZERO_ERROR;
  const std::string field = k.size() > 3 ? k[2] + "." + k[3] : k[2];
  UNumberFormatStyle style = UNUM_DECIMAL;
  if (field == "pattern.percent") style = UNUM_PERCENT;
  if (field == "pattern.scientific") style = UNUM_SCIENTIFIC;
  if (field == "pattern.currency") style = UNUM_CURRENCY;
  if (field == "pattern.accounting") style = UNUM_CURRENCY_ACCOUNTING;
  UNumberFormat * f =
      unum_open(style, nullptr, 0, locale.c_str(), nullptr, &status);
  if (U_FAILURE(status)) return "(error)";
  UChar buffer[128];
  std::string out;
  if (field.rfind("pattern.", 0) == 0) {
    const int32_t n = unum_toPattern(f, false, buffer, 128, &status);
    out = utf8(buffer, n);
  }
  else if (field == "grouping") {
    const int primary = unum_getAttribute(f, UNUM_GROUPING_SIZE);
    const int secondary = unum_getAttribute(f, UNUM_SECONDARY_GROUPING_SIZE);
    out = std::to_string(primary) + "," +
        std::to_string(secondary > 0 ? secondary : primary) + "," +
        std::to_string(
            std::max(1, unum_getAttribute(f, UNUM_MINIMUM_GROUPING_DIGITS)));
  }
  else {
    UNumberFormatSymbol symbol = UNUM_DECIMAL_SEPARATOR_SYMBOL;
    if (field == "group") symbol = UNUM_GROUPING_SEPARATOR_SYMBOL;
    if (field == "percentSign") symbol = UNUM_PERCENT_SYMBOL;
    if (field == "plusSign") symbol = UNUM_PLUS_SIGN_SYMBOL;
    if (field == "minusSign") symbol = UNUM_MINUS_SIGN_SYMBOL;
    if (field == "approximatelySign") symbol = UNUM_APPROXIMATELY_SIGN_SYMBOL;
    if (field == "exponential") symbol = UNUM_EXPONENTIAL_SYMBOL;
    if (field == "perMille") symbol = UNUM_PERMILL_SYMBOL;
    if (field == "infinity") symbol = UNUM_INFINITY_SYMBOL;
    if (field == "nan") symbol = UNUM_NAN_SYMBOL;
    const int32_t n = unum_getSymbol(f, symbol, buffer, 128, &status);
    out = utf8(buffer, n);
  }
  unum_close(f);
  return U_FAILURE(status) ? "(error)" : out;
}

static std::string list(const std::vector<std::string> & k) {
  const UListFormatterType type = k[1] == "and" ? ULISTFMT_TYPE_AND
      : k[1] == "or"                            ? ULISTFMT_TYPE_OR
                                                : ULISTFMT_TYPE_UNITS;
  const UListFormatterWidth width = k[2] == "long" ? ULISTFMT_WIDTH_WIDE
      : k[2] == "short"                            ? ULISTFMT_WIDTH_SHORT
                                                   : ULISTFMT_WIDTH_NARROW;
  UErrorCode status = U_ZERO_ERROR;
  UListFormatter * f = ulistfmt_openForType("root", type, width, &status);
  static const UChar letters[4][2] = {{'a'}, {'b'}, {'c'}, {'d'}};
  const UChar * items[4] = {letters[0], letters[1], letters[2], letters[3]};
  UChar buffer[256];
  const int32_t n = ulistfmt_format(
      f, items, nullptr, std::stoi(k[3]), buffer, 256, &status);
  ulistfmt_close(f);
  return U_FAILURE(status) ? "(error)" : utf8(buffer, n);
}

static std::string symbol(UDateFormat * f, UDateFormatSymbolType type, int i) {
  UErrorCode status = U_ZERO_ERROR;
  UChar buffer[64];
  const int32_t n = udat_getSymbols(f, type, i, buffer, 64, &status);
  return U_FAILURE(status) ? "(error)" : utf8(buffer, n);
}

static std::string date(const std::vector<std::string> & k) {
  UErrorCode status = U_ZERO_ERROR;
  static const UChar utc[] = {'U', 'T', 'C', 0};
  UDateFormat * f = udat_open(UDAT_MEDIUM, UDAT_MEDIUM, "root", utc, -1,
      nullptr, 0, &status);
  std::unique_ptr<icu::DateTimePatternGenerator> g(
      icu::DateTimePatternGenerator::createInstance(
          icu::Locale::getRoot(), status));
  if (U_FAILURE(status)) return "(error)";
  std::string out = "(unasked)";
  const std::string & what = k[1];
  if (what == "months" || what == "days" || what == "quarters") {
    const bool alone = k[2] == "standalone";
    const std::string & w = k[3];
    const int i = std::stoi(k[4]);
    if (what == "months") {
      out = symbol(f, w == "wide" ? (alone ? UDAT_STANDALONE_MONTHS : UDAT_MONTHS)
              : w == "abbreviated"
              ? (alone ? UDAT_STANDALONE_SHORT_MONTHS : UDAT_SHORT_MONTHS)
              : (alone ? UDAT_STANDALONE_NARROW_MONTHS : UDAT_NARROW_MONTHS),
          i);
    }
    else if (what == "days") {
      out = symbol(f, w == "wide"
              ? (alone ? UDAT_STANDALONE_WEEKDAYS : UDAT_WEEKDAYS)
              : w == "abbreviated" ? (alone ? UDAT_STANDALONE_SHORT_WEEKDAYS
                                            : UDAT_SHORT_WEEKDAYS)
              : w == "narrow" ? (alone ? UDAT_STANDALONE_NARROW_WEEKDAYS
                                       : UDAT_NARROW_WEEKDAYS)
                              : (alone ? UDAT_STANDALONE_SHORTER_WEEKDAYS
                                       : UDAT_SHORTER_WEEKDAYS),
          i + 1);
    }
    else {
      out = symbol(f, w == "wide"
              ? (alone ? UDAT_STANDALONE_QUARTERS : UDAT_QUARTERS)
              : w == "abbreviated" ? (alone ? UDAT_STANDALONE_SHORT_QUARTERS
                                            : UDAT_SHORT_QUARTERS)
                                   : (alone ? UDAT_STANDALONE_NARROW_QUARTERS
                                            : UDAT_NARROW_QUARTERS),
          i);
    }
  }
  else if (what == "ampm") {
    out = symbol(f, UDAT_AM_PMS, std::stoi(k[2]));
  }
  /* ICU's C interface has no narrow eras, so those are not asked. */
  else if (what == "eras" && k[2] != "narrow") {
    out = symbol(f, k[2] == "wide" ? UDAT_ERA_NAMES : UDAT_ERAS,
        std::stoi(k[3]));
  }
  else if (what == "format") {
    const bool time = k[2] == "time";
    const UDateFormatStyle style = (UDateFormatStyle)std::stoi(k[3]);
    UDateFormat * one = udat_open(time ? style : UDAT_NONE,
        time ? UDAT_NONE : style, "root", utc, -1, nullptr, 0, &status);
    UChar buffer[128];
    const int32_t n = udat_toPattern(one, false, buffer, 128, &status);
    out = utf8(buffer, n);
    udat_close(one);
  }
  else if (what == "skeleton") {
    UnicodeString p = g->getPatternForSkeleton(UnicodeString::fromUTF8(k[2]));
    /* ICU keeps a skeleton it did not take as added under no pattern of its
     * own; what it formats with is then the best match. */
    if (p.isEmpty()) {
      p = g->getBestPattern(UnicodeString::fromUTF8(k[2]), status);
    }
    out.clear();
    p.toUTF8String(out);
  }
  else if (what == "default") {
    const char * skeleton = k[2] == "date" ? "yMd"
        : k[2] == "time"                   ? "jms"
                                           : "yMdjms";
    UnicodeString p = g->getBestPattern(UnicodeString(skeleton), status);
    out.clear();
    p.toUTF8String(out);
  }
  udat_close(f);
  return U_FAILURE(status) ? "(error)" : out;
}

static const char * const DAYS[] = {
    "", "sun", "mon", "tue", "wed", "thu", "fri", "sat"};

static std::string week(const std::string & what, const std::string & region) {
  UErrorCode status = U_ZERO_ERROR;
  const std::string locale = "und_" + region;
  UCalendar * c =
      ucal_open(nullptr, 0, locale.c_str(), UCAL_GREGORIAN, &status);
  if (U_FAILURE(status)) return "(error)";
  std::string out;
  if (what == "firstday") {
    out = DAYS[ucal_getAttribute(c, UCAL_FIRST_DAY_OF_WEEK)];
  }
  else if (what == "mindays") {
    out = std::to_string(
        ucal_getAttribute(c, UCAL_MINIMAL_DAYS_IN_FIRST_WEEK));
  }
  else {
    /* The first or last day of the weekend's run. */
    bool weekend[8] = {};
    for (int d = 1; d <= 7; d++) {
      weekend[d] = ucal_getDayOfWeekType(c, (UCalendarDaysOfWeek)d, &status) !=
          UCAL_WEEKDAY;
    }
    for (int d = 1; d <= 7; d++) {
      const int before = d == 1 ? 7 : d - 1;
      const int after = d == 7 ? 1 : d + 1;
      if (weekend[d] && !weekend[what == "weekendstart" ? before : after]) {
        out = DAYS[d];
      }
    }
  }
  ucal_close(c);
  return out;
}

static std::string currency(const std::string & code) {
  if (code == "DEFAULT") return "(unasked)";
  UErrorCode status = U_ZERO_ERROR;
  const UnicodeString u = UnicodeString::fromUTF8(code);
  UChar iso[4] = {};
  u.extract(iso, 4, status);
  std::string out;
  for (UCurrencyUsage usage : {UCURR_USAGE_STANDARD, UCURR_USAGE_CASH}) {
    const int digits =
        ucurr_getDefaultFractionDigitsForUsage(iso, usage, &status);
    const double increment =
        ucurr_getRoundingIncrementForUsage(iso, usage, &status);
    int rounding = 0;
    double scale = 1;
    for (int i = 0; i < digits; i++) scale *= 10;
    rounding = (int)(increment * scale + 0.5);
    out += (out.empty() ? "" : " ") + std::to_string(digits) + " " +
        std::to_string(rounding);
  }
  return U_FAILURE(status) ? "(error)" : out;
}

static std::string plural(const std::string & locale, bool ordinal) {
  UErrorCode status = U_ZERO_ERROR;
  UPluralRules * r = uplrules_openForType(locale.c_str(),
      ordinal ? UPLURAL_TYPE_ORDINAL : UPLURAL_TYPE_CARDINAL, &status);
  UEnumeration * e = uplrules_getKeywords(r, &status);
  std::vector<std::string> words;
  const char * w;
  int32_t n;
  while (U_SUCCESS(status) && (w = uenum_next(e, &n, &status)) != nullptr) {
    words.push_back(w);
  }
  uenum_close(e);
  uplrules_close(r);
  std::sort(words.begin(), words.end());
  std::string out;
  for (const auto & word : words) out += (out.empty() ? "" : " ") + word;
  return U_FAILURE(status) ? "(error)" : out;
}

static std::string metazone(const std::string & zone) {
  UErrorCode status = U_ZERO_ERROR;
  std::unique_ptr<icu::TimeZoneNames> names(
      icu::TimeZoneNames::createInstance(icu::Locale::getRoot(), status));
  UnicodeString id;
  /* 2026-01-01T00:00:00Z. */
  names->getMetaZoneID(UnicodeString::fromUTF8(zone), 1767225600000.0, id);
  std::string out;
  if (!id.isBogus()) id.toUTF8String(out);
  return out;
}

/*
 * standard.<zone> or daylight.<zone>: the English name at the same instant.
 * The zone's own name is asked for by the identifier ICU holds it under.
 */
static std::string zone_name(const std::string & rest) {
  UErrorCode status = U_ZERO_ERROR;
  std::unique_ptr<icu::TimeZoneNames> names(
      icu::TimeZoneNames::createInstance(icu::Locale::getEnglish(), status));
  const bool daylight = rest.substr(0, rest.find('.')) == "daylight";
  UnicodeString id;
  icu::TimeZone::getCanonicalID(
      UnicodeString::fromUTF8(rest.substr(rest.find('.') + 1)), id, status);
  UnicodeString name;
  names->getDisplayName(id,
      daylight ? UTZNM_LONG_DAYLIGHT : UTZNM_LONG_STANDARD, 1767225600000.0,
      name);
  std::string out;
  if (U_FAILURE(status)) return "(error)";
  if (!name.isBogus()) name.toUTF8String(out);
  return out;
}

int main(int argc, char ** argv) {
  if (argc == 2 && std::string(argv[1]) == "zones") {
    /* Every zone and link of ICU's own database. */
    UErrorCode status = U_ZERO_ERROR;
    std::unique_ptr<icu::StringEnumeration> all(
        icu::TimeZone::createEnumeration(status));
    for (const char * id; U_SUCCESS(status)
        && (id = all->next(nullptr, status)) != nullptr;) {
      std::cout << id << '\n';
    }
    return U_FAILURE(status) ? 2 : 0;
  }
  if (argc != 2) return 2;
  std::ifstream in(argv[1]);
  std::string l;
  while (std::getline(in, l)) {
    const std::string key = l.substr(0, l.find('\t'));
    const std::string kind = key.substr(0, key.find('.'));
    const std::string rest = key.substr(key.find('.') + 1);
    const std::vector<std::string> k = split(key, '.');
    std::string value = "(unasked)";
    if (kind == "num") {
      value = number(k);
    }
    else if (kind == "ns") {
      UErrorCode status = U_ZERO_ERROR;
      std::unique_ptr<icu::NumberingSystem> s(
          icu::NumberingSystem::createInstanceByName(rest.c_str(), status));
      value = "(error)";
      if (U_SUCCESS(status) && s) {
        value.clear();
        s->getDescription().toUTF8String(value);
      }
    }
    else if (kind == "list") {
      value = list(k);
    }
    else if (kind == "date") {
      value = date(k);
    }
    else if (kind == "likely") {
      UErrorCode status = U_ZERO_ERROR;
      char buffer[ULOC_FULLNAME_CAPACITY];
      uloc_addLikelySubtags(rest.c_str(), buffer, sizeof buffer, &status);
      value = U_FAILURE(status) ? "(error)" : buffer;
    }
    else if (kind == "firstday" || kind == "mindays" ||
        kind == "weekendstart" || kind == "weekendend") {
      value = week(kind, rest);
    }
    else if (kind == "currency") {
      value = currency(rest);
    }
    else if (kind == "cardinal" || kind == "ordinal") {
      value = plural(rest, kind == "ordinal");
    }
    else if (kind == "metazone") {
      value = metazone(rest);
    }
    else if (kind == "zonename") {
      value = zone_name(rest);
    }
    std::cout << key << '\t' << value << '\n';
  }
  return 0;
}
