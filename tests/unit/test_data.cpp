/**
 * @file
 *
 * The compiled-in data: its values, its shape and its lookups.
 *
 * Copyright 2026 by Corey Pennycuff
 */

#include <gtest/gtest.h>

#include <ghoti.io/locale/locale.h>

#include <cstring>
#include <fstream>
#include <set>
#include <string>
#include <vector>

namespace {

// UTF-8 of a GLOC_String, after checking that it is well-formed UTF-16,
// terminated, and free of an interior zero.
std::string str(const GLOC_String & s) {
  EXPECT_NE(s.units, nullptr);
  std::string out;
  for (size_t i = 0; i < s.length; i++) {
    uint32_t c = s.units[i];
    EXPECT_NE(c, 0u) << "zero inside a string";
    if (c >= 0xD800 && c <= 0xDBFF) {
      EXPECT_LT(i + 1, s.length) << "high surrogate at the end";
      const uint32_t low = i + 1 < s.length ? s.units[i + 1] : 0;
      EXPECT_TRUE(low >= 0xDC00 && low <= 0xDFFF) << "unpaired surrogate";
      c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
      i++;
    }
    else {
      EXPECT_FALSE(c >= 0xDC00 && c <= 0xDFFF) << "lone low surrogate";
    }
    if (c < 0x80) {
      out += (char)c;
    }
    else if (c < 0x800) {
      out += (char)(0xC0 | (c >> 6));
      out += (char)(0x80 | (c & 0x3F));
    }
    else if (c < 0x10000) {
      out += (char)(0xE0 | (c >> 12));
      out += (char)(0x80 | ((c >> 6) & 0x3F));
      out += (char)(0x80 | (c & 0x3F));
    }
    else {
      out += (char)(0xF0 | (c >> 18));
      out += (char)(0x80 | ((c >> 12) & 0x3F));
      out += (char)(0x80 | ((c >> 6) & 0x3F));
      out += (char)(0x80 | (c & 0x3F));
    }
  }
  EXPECT_EQ(s.units[s.length], 0u) << "no terminator";
  return out;
}

std::string pin(const char * name) {
  std::ifstream in(std::string("tools/cldr/") + name);
  std::string value;
  in >> value;
  return value;
}

std::string find(GLOC_Table table, const char * key) {
  const char * value = gloc_table_find(table, key);
  return value ? value : "(absent)";
}

} // namespace

TEST(Versions, AreThePinnedOnes) {
  const GLOC_DataVersions * v = gloc_data_versions();
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(v->cldr_release, pin("CLDR_RELEASE"));
  EXPECT_EQ(v->unicode_version, pin("UNICODE_VERSION"));
  EXPECT_EQ(v->tzdata_release, pin("TZDATA_RELEASE"));
  EXPECT_EQ(v->pack_format, 0u);
}

TEST(Numbers, RootLatin) {
  const GLOC_NumberData * d = gloc_root_number_data(nullptr);
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d, gloc_root_number_data("latn"));
  EXPECT_STREQ(d->locale, "und");
  EXPECT_STREQ(d->numbering_system, "latn");
  for (int i = 0; i < 10; i++) {
    EXPECT_EQ(d->digits[i], (uint32_t)('0' + i));
  }
  EXPECT_EQ(str(d->decimal), ".");
  EXPECT_EQ(str(d->group), ",");
  EXPECT_EQ(str(d->list), ";");
  EXPECT_EQ(str(d->percent_sign), "%");
  EXPECT_EQ(str(d->plus_sign), "+");
  EXPECT_EQ(str(d->minus_sign), "-");
  EXPECT_EQ(str(d->approximately_sign), "~");
  EXPECT_EQ(str(d->exponential), "E");
  EXPECT_EQ(str(d->superscripting_exponent), "×");
  EXPECT_EQ(str(d->per_mille), "‰");
  EXPECT_EQ(str(d->infinity), "∞");
  EXPECT_EQ(str(d->nan), "NaN");
  EXPECT_EQ(str(d->time_separator), ":");
  EXPECT_EQ(str(d->decimal_pattern), "#,##0.###");
  EXPECT_EQ(str(d->percent_pattern), "#,##0%");
  EXPECT_EQ(str(d->scientific_pattern), "#E0");
  EXPECT_EQ(str(d->currency_pattern), "¤\u00a0#,##0.00");
  EXPECT_EQ(str(d->accounting_pattern), "¤\u00a0#,##0.00");
  EXPECT_EQ(d->primary_grouping, 3);
  EXPECT_EQ(d->secondary_grouping, 3);
  EXPECT_EQ(d->minimum_grouping_digits, 1);
}

TEST(Numbers, RootArabicDigitsHaveTheirOwnSymbols) {
  const GLOC_NumberData * d = gloc_root_number_data("arab");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->digits[0], 0x660u);
  EXPECT_EQ(d->digits[9], 0x669u);
  EXPECT_EQ(str(d->decimal), "\xD9\xAB"); // U+066B
  EXPECT_EQ(str(d->group), "\xD9\xAC");   // U+066C
}

TEST(Numbers, EveryNumericSystemHasDataAndNoAlgorithmicOneDoes) {
  const size_t count = gloc_numbering_system_count();
  ASSERT_GT(count, 50u);
  EXPECT_EQ(gloc_numbering_system_at(count), nullptr);
  std::string previous;
  size_t numeric = 0, algorithmic = 0;
  for (size_t i = 0; i < count; i++) {
    const GLOC_NumberingSystem * s = gloc_numbering_system_at(i);
    ASSERT_NE(s, nullptr);
    EXPECT_LT(previous, s->id);
    previous = s->id;
    EXPECT_EQ(gloc_numbering_system_find(s->id), s);
    const GLOC_NumberData * d = gloc_root_number_data(s->id);
    if (s->rules) {
      algorithmic++;
      EXPECT_EQ(d, nullptr) << s->id;
      continue;
    }
    numeric++;
    ASSERT_NE(d, nullptr) << s->id;
    for (int n = 0; n < 10; n++) {
      EXPECT_EQ(d->digits[n], s->digits[n]) << s->id;
      EXPECT_GT(s->digits[n], 0u) << s->id;
    }
    const GLOC_String * all[] = {&d->decimal, &d->group, &d->list,
        &d->percent_sign, &d->plus_sign, &d->minus_sign,
        &d->approximately_sign, &d->exponential, &d->superscripting_exponent,
        &d->per_mille, &d->infinity, &d->nan, &d->time_separator,
        &d->decimal_pattern, &d->percent_pattern, &d->scientific_pattern,
        &d->currency_pattern, &d->accounting_pattern};
    for (const GLOC_String * p : all) {
      EXPECT_FALSE(str(*p).empty()) << s->id;
    }
  }
  EXPECT_GT(numeric, 0u);
  EXPECT_GT(algorithmic, 0u);
}

TEST(Numbers, DigitsOutsideTheBmp) {
  const GLOC_NumberingSystem * s = gloc_numbering_system_find("adlm");
  ASSERT_NE(s, nullptr);
  EXPECT_EQ(s->digits[0], 0x1E950u);
  const GLOC_NumberData * d = gloc_root_number_data("adlm");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(str(d->decimal), "."); // root aliases its symbols to latn
}

TEST(Numbers, UnknownAndAlgorithmicSystems) {
  EXPECT_EQ(gloc_numbering_system_find(nullptr), nullptr);
  EXPECT_EQ(gloc_numbering_system_find(""), nullptr);
  EXPECT_EQ(gloc_numbering_system_find("LATN"), nullptr);
  EXPECT_EQ(gloc_root_number_data("nope"), nullptr);
  const GLOC_NumberingSystem * roman = gloc_numbering_system_find("roman");
  ASSERT_NE(roman, nullptr);
  EXPECT_STREQ(roman->rules, "roman-upper");
  EXPECT_EQ(gloc_root_number_data("roman"), nullptr);
}

TEST(Lists, RootPatterns) {
  for (int t = 0; t < GLOC_LIST_TYPE_COUNT; t++) {
    for (int s = 0; s < GLOC_LIST_STYLE_COUNT; s++) {
      const GLOC_ListPatterns * p = gloc_root_list_patterns(
          (GLOC_ListType)t, (GLOC_ListStyle)s);
      ASSERT_NE(p, nullptr);
      for (const GLOC_String * q : {&p->two, &p->start, &p->middle, &p->end}) {
        const std::string text = str(*q);
        EXPECT_NE(text.find("{0}"), std::string::npos);
        EXPECT_NE(text.find("{1}"), std::string::npos);
      }
    }
  }
  const GLOC_ListPatterns * a =
      gloc_root_list_patterns(GLOC_LIST_AND, GLOC_LIST_LONG);
  EXPECT_EQ(str(a->two), "{0}, {1}");
  EXPECT_EQ(str(a->end), "{0}, {1}");
  const GLOC_ListPatterns * o =
      gloc_root_list_patterns(GLOC_LIST_OR, GLOC_LIST_LONG);
  EXPECT_EQ(str(o->two), "{0} or {1}");
  EXPECT_EQ(str(o->end), "{0}, or {1}");
  EXPECT_EQ(str(*gloc_root_list_separator()), ", ");
}

TEST(Lists, OutOfRange) {
  EXPECT_EQ(gloc_root_list_patterns(GLOC_LIST_TYPE_COUNT, GLOC_LIST_LONG),
      nullptr);
  EXPECT_EQ(gloc_root_list_patterns(GLOC_LIST_AND, GLOC_LIST_STYLE_COUNT),
      nullptr);
  EXPECT_EQ(gloc_root_list_patterns((GLOC_ListType)-1, GLOC_LIST_LONG),
      nullptr);
}

TEST(Dates, RootGregorianNamesResolveTheirAliases) {
  const GLOC_DateData * d = gloc_root_date_data(nullptr);
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d, gloc_root_date_data("gregorian"));
  EXPECT_EQ(gloc_root_date_data("japanese"), nullptr);
  EXPECT_STREQ(d->locale, "und");
  EXPECT_STREQ(d->calendar, "gregorian");
  for (int c = 0; c < GLOC_CONTEXT_COUNT; c++) {
    for (int w = 0; w < 3; w++) {
      for (int m = 0; m < 12; m++) {
        EXPECT_FALSE(str(d->months[c][w][m]).empty());
      }
      for (int q = 0; q < 4; q++) {
        EXPECT_FALSE(str(d->quarters[c][w][q]).empty());
      }
      for (int p = 0; p < 2; p++) {
        EXPECT_FALSE(str(d->day_periods[c][w][p]).empty());
      }
    }
    for (int w = 0; w < GLOC_WIDTH_COUNT; w++) {
      for (int n = 0; n < 7; n++) {
        EXPECT_FALSE(str(d->days[c][w][n]).empty());
      }
    }
  }
  const int f = GLOC_CONTEXT_FORMAT, s = GLOC_CONTEXT_STANDALONE;
  EXPECT_EQ(str(d->months[f][GLOC_WIDTH_WIDE][0]), "M01");
  EXPECT_EQ(str(d->months[f][GLOC_WIDTH_ABBREVIATED][11]), "M12");
  EXPECT_EQ(str(d->months[f][GLOC_WIDTH_NARROW][11]), "12");
  EXPECT_EQ(str(d->months[s][GLOC_WIDTH_WIDE][2]), "M03");
  EXPECT_EQ(str(d->days[f][GLOC_WIDTH_WIDE][0]), "Sun");
  EXPECT_EQ(str(d->days[f][GLOC_WIDTH_SHORT][6]), "Sat");
  EXPECT_EQ(str(d->days[s][GLOC_WIDTH_NARROW][1]), "M");
  EXPECT_EQ(str(d->quarters[f][GLOC_WIDTH_WIDE][3]), "Q4");
  EXPECT_EQ(str(d->day_periods[f][GLOC_WIDTH_WIDE][1]), "PM");
  EXPECT_EQ(str(d->eras[GLOC_WIDTH_WIDE][0]), "BCE");
  EXPECT_EQ(str(d->eras[GLOC_WIDTH_NARROW][1]), "CE");
}

TEST(Dates, RootFormats) {
  const GLOC_DateData * d = gloc_root_date_data(nullptr);
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(str(d->date_formats[GLOC_FORMAT_FULL]), "y MMMM d, EEEE");
  EXPECT_EQ(str(d->date_formats[GLOC_FORMAT_SHORT]), "y-MM-dd");
  EXPECT_EQ(str(d->time_formats[GLOC_FORMAT_FULL]), "HH:mm:ss zzzz");
  EXPECT_EQ(str(d->time_formats[GLOC_FORMAT_SHORT]), "HH:mm");
  for (int i = 0; i < GLOC_FORMAT_LENGTH_COUNT; i++) {
    EXPECT_EQ(str(d->date_time_formats[i]), "{1} {0}");
  }
  // und has no region; likely subtags give it US.
  EXPECT_EQ(d->preferred_hour_cycle, 'h');
  EXPECT_EQ(str(d->default_date_pattern), "y-MM-dd");
  EXPECT_EQ(str(d->default_time_pattern), "h:mm:ss a");
  EXPECT_EQ(str(d->default_date_time_pattern), "y-MM-dd h:mm:ss a");
  EXPECT_EQ(str(d->gmt_format), "GMT{0}");
  EXPECT_EQ(str(d->gmt_zero_format), "GMT");
  EXPECT_EQ(str(d->hour_format), "+HH:mm;-HH:mm");
  EXPECT_EQ(str(d->append_items[GLOC_APPEND_ERA]), "{1} {0}");
  EXPECT_EQ(str(d->append_items[GLOC_APPEND_DAY]), "{0} ({2}: {1})");
  EXPECT_EQ(str(d->append_items[GLOC_APPEND_TIME_ZONE]), "{0} {1}");
}

TEST(Dates, AvailableAndIntervalFormatsAreSorted) {
  const GLOC_DateData * d = gloc_root_date_data(nullptr);
  ASSERT_NE(d, nullptr);
  ASSERT_GT(d->available_format_count, 40u);
  bool saw_week = false;
  for (size_t i = 0; i < d->available_format_count; i++) {
    const GLOC_SkeletonPattern & p = d->available_formats[i];
    EXPECT_FALSE(str(p.pattern).empty());
    if (i > 0) {
      EXPECT_LT(strcmp(d->available_formats[i - 1].skeleton, p.skeleton), 0);
    }
    if (strcmp(p.skeleton, "MMMMW") == 0) {
      EXPECT_EQ(str(p.pattern), "'week' W 'of' MMMM");
      saw_week = true;
    }
  }
  EXPECT_TRUE(saw_week);
  ASSERT_GT(d->interval_count, 50u);
  EXPECT_EQ(str(d->interval_fallback), "{0}\u2009–\u2009{1}");
  for (size_t i = 1; i < d->interval_count; i++) {
    const GLOC_IntervalPattern & a = d->intervals[i - 1];
    const GLOC_IntervalPattern & b = d->intervals[i];
    const int order = strcmp(a.skeleton, b.skeleton);
    EXPECT_TRUE(order < 0 ||
        (order == 0 && a.greatest_difference < b.greatest_difference))
        << b.skeleton;
  }
}

TEST(Tables, AreSortedAndFindEveryKey) {
  std::set<std::string> names;
  for (int t = 0; t < GLOC_TABLE_COUNT; t++) {
    const GLOC_Table table = (GLOC_Table)t;
    ASSERT_NE(gloc_table_name(table), nullptr);
    EXPECT_TRUE(names.insert(gloc_table_name(table)).second);
    const size_t count = gloc_table_count(table);
    ASSERT_GT(count, 0u) << gloc_table_name(table);
    std::string previous;
    for (size_t i = 0; i < count; i++) {
      const char * key = nullptr;
      const char * value = nullptr;
      ASSERT_TRUE(gloc_table_at(table, i, &key, &value));
      if (i > 0) {
        ASSERT_LT(previous, std::string(key)) << gloc_table_name(table);
      }
      previous = key;
      ASSERT_EQ(gloc_table_find(table, key), value)
          << gloc_table_name(table) << " " << key;
    }
    EXPECT_FALSE(gloc_table_at(table, count, nullptr, nullptr));
    EXPECT_TRUE(gloc_table_at(table, 0, nullptr, nullptr));
    EXPECT_EQ(gloc_table_find(table, "\x7f"), nullptr);
    EXPECT_EQ(gloc_table_find(table, ""), nullptr);
    EXPECT_EQ(gloc_table_find(table, nullptr), nullptr);
  }
}

TEST(Tables, OutOfRange) {
  EXPECT_EQ(gloc_table_name(GLOC_TABLE_COUNT), nullptr);
  EXPECT_EQ(gloc_table_count(GLOC_TABLE_COUNT), 0u);
  EXPECT_FALSE(gloc_table_at((GLOC_Table)-1, 0, nullptr, nullptr));
  EXPECT_EQ(gloc_table_find(GLOC_TABLE_COUNT, "en"), nullptr);
}

// One entry or more of each table, written from the CLDR files, so that a
// generator reading the wrong attribute cannot agree with itself.
TEST(Tables, KnownEntries) {
  EXPECT_EQ(find(GLOC_TABLE_LANGUAGE_ALIAS, "iw"), "he");
  EXPECT_EQ(find(GLOC_TABLE_SCRIPT_ALIAS, "Qaai"), "Zinh");
  EXPECT_EQ(find(GLOC_TABLE_TERRITORY_ALIAS, "BU"), "MM");
  EXPECT_EQ(find(GLOC_TABLE_VARIANT_ALIAS, "heploc"), "alalc97");
  EXPECT_EQ(find(GLOC_TABLE_SUBDIVISION_ALIAS, "fi01"), "AX");
  EXPECT_EQ(find(GLOC_TABLE_ZONE_ALIAS, "Europe/Belfast"), "Europe/London");
  EXPECT_EQ(find(GLOC_TABLE_LIKELY_SUBTAGS, "en"), "en_Latn_US");
  EXPECT_EQ(find(GLOC_TABLE_LIKELY_SUBTAGS, "zh_TW"), "zh_Hant_TW");
  EXPECT_EQ(find(GLOC_TABLE_PARENT_LOCALES, "en_GB"), "en_001");
  EXPECT_EQ(find(GLOC_TABLE_PARENT_LOCALES, "collations:yue"), "zh_Hant");
  EXPECT_EQ(find(GLOC_TABLE_VALID_LANGUAGE, "en"), "regular");
  EXPECT_EQ(find(GLOC_TABLE_VALID_SCRIPT, "Latn"), "regular");
  EXPECT_EQ(find(GLOC_TABLE_VALID_REGION, "001"), "macroregion");
  EXPECT_EQ(find(GLOC_TABLE_VALID_VARIANT, "fonipa"), "regular");
  EXPECT_EQ(find(GLOC_TABLE_VALID_SUBDIVISION, "usca"), "regular");
  EXPECT_EQ(find(GLOC_TABLE_VALID_CURRENCY, "USD"), "regular");
  EXPECT_EQ(find(GLOC_TABLE_LANGUAGE_MATCH_VARIABLES, "$cnsar"), "HK+MO");
  EXPECT_EQ(find(GLOC_TABLE_PLURAL_CARDINAL, "en"),
      "one: i = 1 and v = 0; other: ");
  EXPECT_EQ(find(GLOC_TABLE_PLURAL_ORDINAL, "en"),
      "one: n % 10 = 1 and n % 100 != 11; two: n % 10 = 2 and n % 100 != 12; "
      "few: n % 10 = 3 and n % 100 != 13; other: ");
  EXPECT_EQ(find(GLOC_TABLE_PLURAL_RANGES, "ja"), "other+other=other");
  EXPECT_EQ(find(GLOC_TABLE_WEEK_FIRST_DAY, "001"), "mon");
  EXPECT_EQ(find(GLOC_TABLE_WEEK_FIRST_DAY, "US"), "sun");
  EXPECT_EQ(find(GLOC_TABLE_WEEK_MIN_DAYS, "001"), "1");
  EXPECT_EQ(find(GLOC_TABLE_WEEK_MIN_DAYS, "DE"), "4");
  EXPECT_EQ(find(GLOC_TABLE_WEEKEND_START, "001"), "sat");
  EXPECT_EQ(find(GLOC_TABLE_WEEKEND_END, "001"), "sun");
  EXPECT_EQ(find(GLOC_TABLE_HOUR_PREFERRED, "001"), "H");
  EXPECT_EQ(find(GLOC_TABLE_HOUR_PREFERRED, "US"), "h");
  EXPECT_EQ(find(GLOC_TABLE_HOUR_ALLOWED, "JP"), "H K h");
  EXPECT_EQ(find(GLOC_TABLE_CALENDAR_PREFERENCE, "001"), "gregorian");
  EXPECT_EQ(find(GLOC_TABLE_CURRENCY_FRACTIONS, "DEFAULT"), "2 0 2 0");
  EXPECT_EQ(find(GLOC_TABLE_CURRENCY_FRACTIONS, "JPY"), "0 0 0 0");
  EXPECT_EQ(find(GLOC_TABLE_CURRENCY_FRACTIONS, "DKK"), "2 0 2 50");
  EXPECT_EQ(find(GLOC_TABLE_SCRIPT_DIRECTION, "Arab"), "rtl");
  EXPECT_EQ(find(GLOC_TABLE_SCRIPT_DIRECTION, "Latn"), "ltr");
  EXPECT_EQ(find(GLOC_TABLE_METAZONE, "America/New_York"), "America_Eastern,,");
  EXPECT_EQ(find(GLOC_TABLE_METAZONE_ZONE, "America_Eastern/001"),
      "America/New_York");
  const char * match = gloc_table_find(GLOC_TABLE_LANGUAGE_MATCH, "0000");
  ASSERT_NE(match, nullptr);
  EXPECT_EQ(std::string(match), "nb no 1 false");
}

int main(int argc, char ** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
