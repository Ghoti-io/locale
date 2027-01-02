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
 * @file dates.h
 *
 * The root locale's Gregorian names and date-time patterns.
 *
 * Patterns are LDML date patterns and skeletons, unchanged: formatting with one
 * is not this library's. Name arrays are indexed by context, then width, then
 * value. Only the Gregorian calendar is carried so far.
 */

#ifndef GHOTI_IO_GLOC_DATES_H
#define GHOTI_IO_GLOC_DATES_H

#include <ghoti.io/locale/macros.h>

#include <ghoti.io/locale/data.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The two grammatical contexts CLDR gives names for. */
typedef enum {
  GLOC_CONTEXT_FORMAT = 0, ///< Inside a date: "3 January".
  GLOC_CONTEXT_STANDALONE, ///< By itself, as a calendar heading.
  GLOC_CONTEXT_COUNT
} GLOC_NameContext;

/** @brief Name widths. Only day names have GLOC_WIDTH_SHORT. */
typedef enum {
  GLOC_WIDTH_WIDE = 0,
  GLOC_WIDTH_ABBREVIATED,
  GLOC_WIDTH_NARROW,
  GLOC_WIDTH_SHORT,
  GLOC_WIDTH_COUNT
} GLOC_NameWidth;

/** @brief Lengths of the date, time and date-time formats. */
typedef enum {
  GLOC_FORMAT_FULL = 0,
  GLOC_FORMAT_LONG,
  GLOC_FORMAT_MEDIUM,
  GLOC_FORMAT_SHORT,
  GLOC_FORMAT_LENGTH_COUNT
} GLOC_FormatLength;

/** @brief CLDR's append items, in the order of GLOC_DateData::append_items. */
typedef enum {
  GLOC_APPEND_ERA = 0,
  GLOC_APPEND_YEAR,
  GLOC_APPEND_QUARTER,
  GLOC_APPEND_MONTH,
  GLOC_APPEND_WEEK,
  GLOC_APPEND_WEEKDAY,
  GLOC_APPEND_DAY,
  GLOC_APPEND_HOUR,
  GLOC_APPEND_MINUTE,
  GLOC_APPEND_SECOND,
  GLOC_APPEND_TIME_ZONE,
  GLOC_APPEND_COUNT
} GLOC_AppendItem;

/** @brief One entry of availableFormats: a skeleton and its pattern. */
typedef struct GLOC_SkeletonPattern {
  const char * skeleton; ///< The skeleton, such as "yMMMd".
  GLOC_String pattern; ///< The pattern it selects.
} GLOC_SkeletonPattern;

/** @brief One interval format: by skeleton and greatest differing field. */
typedef struct GLOC_IntervalPattern {
  const char * skeleton; ///< The skeleton this entry is for.
  char greatest_difference; ///< The pattern letter of that field.
  GLOC_String pattern; ///< The pattern for both ends.
} GLOC_IntervalPattern;

/** @brief The root locale's data for one calendar. */
typedef struct GLOC_DateData {
  const char * locale;   ///< "und".
  const char * calendar; ///< "gregorian".

  GLOC_String months[GLOC_CONTEXT_COUNT][3][12]; ///< January first.
  GLOC_String days[GLOC_CONTEXT_COUNT][GLOC_WIDTH_COUNT][7]; ///< Sunday first.
  GLOC_String quarters[GLOC_CONTEXT_COUNT][3][4]; ///< First quarter first.
  GLOC_String day_periods[GLOC_CONTEXT_COUNT][3][2]; ///< AM, then PM.
  GLOC_String eras[3][2]; ///< Wide, abbreviated, narrow; before, then after.

  GLOC_String date_formats[GLOC_FORMAT_LENGTH_COUNT]; ///< By GLOC_FormatLength.
  GLOC_String time_formats[GLOC_FORMAT_LENGTH_COUNT]; ///< By GLOC_FormatLength.
  GLOC_String date_time_formats[GLOC_FORMAT_LENGTH_COUNT]; ///< {1} date.

  /**
   * The LDML hour field UTS 35 prefers for und, 'h'. A locale with no region
   * takes the one likely subtags give it, which for und is US.
   */
  char preferred_hour_cycle;

  /**
   * The patterns ECMA-402 gives for und with default options: numeric year,
   * month and day; hour, minute and second; and the two together.
   */
  GLOC_String default_date_pattern;
  GLOC_String default_time_pattern;      ///< Hour, minute and second.
  GLOC_String default_date_time_pattern; ///< The two together.

  const GLOC_SkeletonPattern * available_formats; ///< Sorted by skeleton.
  size_t available_format_count; ///< Entries in available_formats.

  GLOC_String append_items[GLOC_APPEND_COUNT]; ///< By GLOC_AppendItem.

  GLOC_String interval_fallback; ///< Joins the two ends of a range.
  const GLOC_IntervalPattern * intervals; ///< Sorted by skeleton, difference.
  size_t interval_count; ///< Entries in intervals.

  GLOC_String hour_format;     ///< Offset pattern, positive;negative.
  GLOC_String gmt_format;      ///< "GMT{0}".
  GLOC_String gmt_zero_format; ///< The name of a zero offset.
  GLOC_String region_format; ///< Time zone name for a region.
  GLOC_String fallback_format; ///< Time zone name with its city.
} GLOC_DateData;

/**
 * @brief The root locale's date data.
 *
 * @param calendar A CLDR calendar type, or NULL for "gregorian".
 * @return The data, or NULL for a calendar this build does not carry.
 */
GLOC_API const GLOC_DateData * gloc_root_date_data(const char * calendar);

/** @brief The three patterns ECMA-402 gives a locale with default options, for
 *  the Gregorian calendar: numeric year, month and day; hour, minute and
 *  second; and the two together. */
typedef struct GLOC_DefaultDatePatterns {
  GLOC_String date; ///< Numeric year, month and day.
  GLOC_String time; ///< Hour, minute and second.
  GLOC_String date_time; ///< The two together.
} GLOC_DefaultDatePatterns;

/**
 * @brief The default patterns of "en", which are the United States'.
 *
 * It is what a browser set to American English writes for a date, and what Node
 * writes when no locale is chosen: "1/2/2025", "3:04:05 PM" and
 * "1/2/2025, 3:04:05 PM". The space before the day period is U+0020, CLDR's
 * "ascii" alternate, as the browsers ship it. The names the patterns need, "AM"
 * and "PM", are those of gloc_root_date_names().
 *
 * @return The patterns; static, and never NULL.
 */
GLOC_API const GLOC_DefaultDatePatterns * gloc_english_default_date_patterns(void);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_DATES_H
