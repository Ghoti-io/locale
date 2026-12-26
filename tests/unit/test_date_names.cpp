/**
 * @file
 *
 * The root names as chron's formatter asks for them, and what the two write
 * together.
 *
 * Copyright 2026 by Corey Pennycuff
 */

#include <gtest/gtest.h>

#include <ghoti.io/chron/chron.h>
#include <ghoti.io/locale/locale.h>

#include <string>
#include <vector>

namespace {

std::u16string text(const GLOC_String & s) {
  return std::u16string(s.units, s.units + s.length);
}

// What gloc_root_date_names() answers, or "(none)".
std::u16string ask(GCHRON_NameField field, GCHRON_NameContext context,
    GCHRON_NameWidth width, int32_t index,
    const GCHRON_Calendar * calendar = gchron_calendar_gregorian()) {
  const GCHRON_NameZone zone = {"UTC", "UTC", "UTC", 0, 0, false};
  GCHRON_NameQuery query{};
  query.field = field;
  query.context = context;
  query.width = width;
  query.index = index;
  query.calendar = calendar;
  query.zone = &zone;
  uint16_t scratch[GCHRON_NAME_MAX];
  GCHRON_NameText out{};
  const GCHRON_Names * names = gloc_root_date_names();
  if (!names->name(names, &query, scratch, &out)) {
    return u"(none)";
  }
  return std::u16string(out.units, out.units + out.length);
}

std::u16string format(const std::u16string & pattern, int64_t millis,
    const GCHRON_Zone * zone = nullptr) {
  GCHRON_Instant instant{};
  EXPECT_EQ(gchron_instant_from_unix_millis(millis, &instant), GCHRON_OK);
  GCHRON_FormatContext context{};
  context.names = gloc_root_date_names();
  std::vector<uint16_t> units(512);
  GCHRON_FormatOutput out{};
  GCHRON_Error error{};
  out.units = units.data();
  out.unit_capacity = units.size();
  EXPECT_EQ(gchron_format_pattern_utf16(
                reinterpret_cast<const uint16_t *>(pattern.data()),
                pattern.size(), &instant, zone, &context, &out, &error),
      GCHRON_OK)
      << gchron_diag_string(error.diag);
  return std::u16string(units.begin(), units.begin() + out.unit_count);
}

TEST(DateNames, EveryNameIsTheOneInTheData) {
  const GLOC_DateData * d = gloc_root_date_data(nullptr);
  struct {
    GCHRON_NameWidth chron;
    int gloc;
    int gloc_day;
  } const widths[] = {
      {GCHRON_NAME_WIDE, GLOC_WIDTH_WIDE, GLOC_WIDTH_WIDE},
      {GCHRON_NAME_ABBREVIATED, GLOC_WIDTH_ABBREVIATED,
          GLOC_WIDTH_ABBREVIATED},
      {GCHRON_NAME_NARROW, GLOC_WIDTH_NARROW, GLOC_WIDTH_NARROW},
      {GCHRON_NAME_SHORT, GLOC_WIDTH_ABBREVIATED, GLOC_WIDTH_SHORT},
  };
  for (int c = 0; c < 2; c++) {
    const GCHRON_NameContext context =
        c == 0 ? GCHRON_NAME_FORMAT : GCHRON_NAME_STANDALONE;
    for (const auto & w : widths) {
      for (int i = 1; i <= 12; i++) {
        EXPECT_EQ(ask(GCHRON_NAME_FIELD_MONTH, context, w.chron, i),
            text(d->months[c][w.gloc][i - 1]));
      }
      for (int i = 1; i <= 4; i++) {
        EXPECT_EQ(ask(GCHRON_NAME_FIELD_QUARTER, context, w.chron, i),
            text(d->quarters[c][w.gloc][i - 1]));
      }
      // Monday to Saturday follow Sunday in the data; Sunday is 7 to chron.
      for (int i = 1; i <= 7; i++) {
        EXPECT_EQ(ask(GCHRON_NAME_FIELD_WEEKDAY, context, w.chron, i),
            text(d->days[c][w.gloc_day][i == 7 ? 0 : i]));
      }
      for (int i = 0; i <= 1; i++) {
        EXPECT_EQ(ask(GCHRON_NAME_FIELD_DAY_PERIOD, context, w.chron, i),
            text(d->day_periods[c][w.gloc][i]));
        EXPECT_EQ(ask(GCHRON_NAME_FIELD_ERA, context, w.chron, i),
            text(d->eras[w.gloc][i]));
      }
    }
  }
}

TEST(DateNames, ANameRootDoesNotHaveIsNotAnswered) {
  const std::u16string none = u"(none)";
  for (int field = 0; field < GCHRON_NAME_FIELD_COUNT; field++) {
    for (int32_t index : {-1, 13, 1000000}) {
      if (field == GCHRON_NAME_FIELD_GMT_FORMAT
          || field == GCHRON_NAME_FIELD_GMT_HOURS) {
        continue;
      }
      EXPECT_EQ(ask((GCHRON_NameField)field, GCHRON_NAME_FORMAT,
                    GCHRON_NAME_WIDE, index),
          none)
          << field << " " << index;
    }
  }
  // Midnight and noon, and a zero offset's own form.
  EXPECT_EQ(ask(GCHRON_NAME_FIELD_DAY_PERIOD, GCHRON_NAME_FORMAT,
                GCHRON_NAME_WIDE, 3),
      none);
  EXPECT_EQ(ask(GCHRON_NAME_FIELD_GMT_ZERO, GCHRON_NAME_FORMAT,
                GCHRON_NAME_WIDE, 0),
      none);
  // Another calendar's months and eras are not Gregorian ones; its days are.
  EXPECT_EQ(ask(GCHRON_NAME_FIELD_MONTH, GCHRON_NAME_FORMAT, GCHRON_NAME_WIDE,
                1, gchron_calendar_julian()),
      none);
  EXPECT_EQ(ask(GCHRON_NAME_FIELD_ERA, GCHRON_NAME_FORMAT, GCHRON_NAME_WIDE, 1,
                gchron_calendar_julian()),
      none);
  EXPECT_EQ(ask(GCHRON_NAME_FIELD_WEEKDAY, GCHRON_NAME_FORMAT,
                GCHRON_NAME_WIDE, 7, gchron_calendar_julian()),
      u"Sun");
}

TEST(DateNames, TheWeekIsTheLikelyRegions) {
  const GCHRON_Names * names = gloc_root_date_names();
  EXPECT_STREQ(names->id, "und");
  const std::string likely = gloc_table_find(GLOC_TABLE_LIKELY_SUBTAGS, "und");
  const std::string region = likely.substr(likely.rfind('_') + 1);
  EXPECT_EQ(region, "US");
  const char * first = gloc_table_find(GLOC_TABLE_WEEK_FIRST_DAY,
      region.c_str());
  ASSERT_NE(first, nullptr);
  EXPECT_STREQ(first, "sun");
  EXPECT_EQ(names->first_day_of_week, 7);
  const char * days = gloc_table_find(GLOC_TABLE_WEEK_MIN_DAYS,
      region.c_str());
  if (days == nullptr) {
    days = gloc_table_find(GLOC_TABLE_WEEK_MIN_DAYS, "001");
  }
  ASSERT_NE(days, nullptr);
  EXPECT_EQ(std::to_string(names->minimum_days_in_first_week), days);
}

TEST(DateNames, TheDefaultPatternsFormatTheWholeTimeValueRange) {
  const GLOC_DateData * d = gloc_root_date_data(nullptr);
  struct {
    int64_t millis;
    const char16_t * date;
    const char16_t * time;
  } const rows[] = {
      {0, u"1970-01-01", u"12:00:00 AM"},
      {1788635049123, u"2026-09-05", u"7:04:09 PM"},
      {8640000000000000, u"275760-09-13", u"12:00:00 AM"},
      {-8640000000000000, u"271822-04-20", u"12:00:00 AM"},
      {-62135596800001, u"1-12-31", u"11:59:59 PM"},
      {253402300800000, u"10000-01-01", u"12:00:00 AM"},
  };
  for (const auto & row : rows) {
    EXPECT_EQ(format(text(d->default_date_pattern), row.millis), row.date);
    EXPECT_EQ(format(text(d->default_time_pattern), row.millis), row.time);
    EXPECT_EQ(format(text(d->default_date_time_pattern), row.millis),
        std::u16string(row.date) + u" " + row.time);
  }
}

// Every pattern CLDR gives root can be formatted, whichever letters it uses.
TEST(DateNames, EveryRootPatternFormats) {
  const GLOC_DateData * d = gloc_root_date_data(nullptr);
  const int64_t millis = 1788635049123;
  size_t formatted = 0;
  for (size_t i = 0; i < d->available_format_count; i++) {
    EXPECT_FALSE(format(text(d->available_formats[i].pattern), millis).empty())
        << d->available_formats[i].skeleton;
    formatted++;
  }
  for (int i = 0; i < GLOC_FORMAT_LENGTH_COUNT; i++) {
    EXPECT_FALSE(format(text(d->date_formats[i]), millis).empty());
    EXPECT_FALSE(format(text(d->time_formats[i]), millis).empty());
    formatted += 2;
  }
  EXPECT_GT(formatted, 40u);
  EXPECT_EQ(format(u"EEEE d MMMM y G, QQQQ, h B zzzz", millis),
      u"Sat 5 M09 2026 CE, Q3, 7 PM GMT+00:00");
}

} // namespace

int main(int argc, char ** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

// The patterns a browser set to American English writes a date with, as Node does when no locale is chosen, over root's
// names. A year before 1 is its year of the era, with no era beside it.
TEST(EnglishDefaultPatterns, WriteADateAsAUnitedStatesBrowserDoes) {
  const GLOC_DefaultDatePatterns * p = gloc_english_default_date_patterns();
  ASSERT_NE(p, nullptr);
  const auto text = [](const GLOC_String & s) { return std::u16string(s.units, s.units + s.length); };
  EXPECT_EQ(text(p->date), u"M/d/y");
  EXPECT_EQ(text(p->time), u"h:mm:ss a");
  EXPECT_EQ(text(p->date_time), u"M/d/y, h:mm:ss a");
  EXPECT_EQ(format(text(p->date_time), 1735787045000), u"1/2/2025, 3:04:05 AM");
  EXPECT_EQ(format(text(p->date_time), 1735750800000), u"1/1/2025, 5:00:00 PM");
  EXPECT_EQ(format(text(p->date), -62167219200000), u"1/1/1");  // the year 0, 1 BC
  EXPECT_EQ(format(text(p->date), -62198755200000), u"1/1/2");  // the year before it
}

