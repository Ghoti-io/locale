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
 * ICU's answers to the questions gloc_dates.c reads, in the same form: the
 * pattern ICU's own generator gives root for the default fields, formatted
 * with ICU's names. The calendar is Gregorian throughout, as ECMAScript's is.
 */

#include <unicode/dtptngen.h>
#include <unicode/gregocal.h>
#include <unicode/smpdtfmt.h>
#include <unicode/timezone.h>
#include <unicode/ulocdata.h>
#include <unicode/uvernum.h>

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

int main() {
  UErrorCode status = U_ZERO_ERROR;
  UVersionInfo cldr;
  ulocdata_getCLDRVersion(cldr, &status);
  std::fprintf(stderr, "ICU %s: CLDR %d.%d, zones %s\n", U_ICU_VERSION,
      cldr[0], cldr[1], icu::TimeZone::getTZDataVersion(status));

  const icu::Locale root = icu::Locale::getRoot();
  std::unique_ptr<icu::DateTimePatternGenerator> generator(
      icu::DateTimePatternGenerator::createInstance(root, status));
  std::vector<std::unique_ptr<icu::SimpleDateFormat>> formats;
  for (const char * skeleton : {"yMd", "jms", "yMdjms"}) {
    const icu::UnicodeString pattern =
        generator->getBestPattern(skeleton, status);
    auto format = std::make_unique<icu::SimpleDateFormat>(pattern, root,
        status);
    auto calendar = std::make_unique<icu::GregorianCalendar>(root, status);
    calendar->setGregorianChange(-8.64e15, status);
    format->adoptCalendar(calendar.release());
    formats.push_back(std::move(format));
    std::string text;
    std::fprintf(stderr, "  %s: %s\n", skeleton,
        pattern.toUTF8String(text).c_str());
  }
  if (U_FAILURE(status)) {
    std::fprintf(stderr, "icu_dates: %s\n", u_errorName(status));
    return 2;
  }

  std::map<std::string, std::unique_ptr<icu::TimeZone>> zones;
  std::string line;
  while (std::getline(std::cin, line)) {
    const size_t tab = line.find('\t');
    const std::string id = line.substr(0, tab);
    const double millis = std::strtod(line.c_str() + tab + 1, nullptr);
    auto & zone = zones[id];
    if (!zone) {
      zone.reset(icu::TimeZone::createTimeZone(
          icu::UnicodeString::fromUTF8(id)));
    }
    if (*zone == icu::TimeZone::getUnknown()) {
      std::printf("(no zone)\t\t\t\n");
      continue;
    }
    int32_t raw = 0;
    int32_t saving = 0;
    zone->getOffset(millis, false, raw, saving, status);
    std::printf("%d", (raw + saving) / 1000);
    for (auto & format : formats) {
      icu::UnicodeString out;
      std::string text;
      format->setTimeZone(*zone);
      format->format(millis, out);
      std::printf("\t%s", out.toUTF8String(text).c_str());
    }
    std::printf("\n");
  }
  return U_FAILURE(status) ? 2 : 0;
}
