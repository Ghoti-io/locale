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
 * @file tables.h
 *
 * CLDR's locale-independent tables, as keys and values.
 *
 * These are the data that locale identifiers, locale information, plural rules
 * and time zone naming are computed from. They are given as CLDR states them;
 * evaluating them (canonicalizing a tag, selecting a plural category) is not yet
 * part of this library. Keys and values are ASCII. A table's entries are sorted
 * by the bytes of their keys, and no key occurs twice.
 *
 * Locales in these tables are written CLDR's way, with underscores.
 */

#ifndef GHOTI_IO_GLOC_TABLES_H
#define GHOTI_IO_GLOC_TABLES_H

#include <ghoti.io/locale/macros.h>

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The tables. */
typedef enum {
  GLOC_TABLE_LANGUAGE_ALIAS, ///< Deprecated language tag to its replacement.
  GLOC_TABLE_SCRIPT_ALIAS, ///< Deprecated script to its replacement.
  GLOC_TABLE_TERRITORY_ALIAS, ///< Deprecated region to its replacements, space separated.
  GLOC_TABLE_VARIANT_ALIAS, ///< Deprecated variant to its replacement.
  GLOC_TABLE_SUBDIVISION_ALIAS, ///< Deprecated subdivision to its replacements.
  GLOC_TABLE_ZONE_ALIAS, ///< Deprecated time zone ID to its replacement.
  GLOC_TABLE_LIKELY_SUBTAGS, ///< Tag to maximized tag: "en" gives "en_Latn_US".
  GLOC_TABLE_PARENT_LOCALES, ///< Locale to explicit parent; "collations:" keys differ.
  GLOC_TABLE_VALID_LANGUAGE, ///< Language subtag to CLDR's id status.
  GLOC_TABLE_VALID_SCRIPT, ///< Script subtag to status.
  GLOC_TABLE_VALID_REGION, ///< Region subtag to status.
  GLOC_TABLE_VALID_VARIANT, ///< Variant subtag to status.
  GLOC_TABLE_VALID_SUBDIVISION, ///< Subdivision to status.
  GLOC_TABLE_VALID_CURRENCY, ///< Currency code to status.
  GLOC_TABLE_LANGUAGE_MATCH, ///< Sequence number to "desired supported distance oneway".
  GLOC_TABLE_LANGUAGE_MATCH_VARIABLES, ///< Variable to regions, and "paradigm".
  GLOC_TABLE_PLURAL_CARDINAL, ///< Locale to "category: rule; ...", samples removed.
  GLOC_TABLE_PLURAL_ORDINAL, ///< The same for ordinals.
  GLOC_TABLE_PLURAL_RANGES, ///< Locale to "start+end=result;...".
  GLOC_TABLE_WEEK_FIRST_DAY, ///< Region to first day of the week.
  GLOC_TABLE_WEEK_MIN_DAYS, ///< Region to days the first week of a year needs.
  GLOC_TABLE_WEEKEND_START, ///< Region to first day of the weekend.
  GLOC_TABLE_WEEKEND_END, ///< Region to last day of the weekend.
  GLOC_TABLE_HOUR_PREFERRED, ///< Region to preferred LDML hour field.
  GLOC_TABLE_HOUR_ALLOWED, ///< Region to allowed hour forms, preferred first.
  GLOC_TABLE_CALENDAR_PREFERENCE, ///< Region to calendars, preferred first.
  GLOC_TABLE_CURRENCY_FRACTIONS, ///< Code, or DEFAULT, to "digits rounding cashDigits cashRounding".
  GLOC_TABLE_SCRIPT_DIRECTION, ///< Script to "ltr" or "rtl".
  GLOC_TABLE_METAZONE, ///< Time zone to "metazone,from,to;...".
  GLOC_TABLE_METAZONE_ZONE, ///< "metazone/region" to the zone that stands for it.
  GLOC_TABLE_COUNT
} GLOC_Table;

/**
 * @brief A table's name, such as "LIKELY_SUBTAGS".
 *
 * @return A static string, or NULL when @p table is out of range.
 */
GLOC_API const char * gloc_table_name(GLOC_Table table);

/** @brief How many entries a table has; 0 when @p table is out of range. */
GLOC_API size_t gloc_table_count(GLOC_Table table);

/**
 * @brief The entry at an index.
 *
 * @param table The table.
 * @param index Below gloc_table_count().
 * @param key Receives the key, unless NULL.
 * @param value Receives the value, unless NULL.
 * @return false, with nothing written, when there is no such entry.
 */
GLOC_API bool gloc_table_at(GLOC_Table table, size_t index,
    const char ** key, const char ** value);

/**
 * @brief The value of a key.
 *
 * The comparison is of bytes: the caller gives the key in CLDR's casing.
 *
 * @return The value, which may be empty, or NULL when the table has no such
 *         key, @p table is out of range or @p key is NULL.
 */
GLOC_API const char * gloc_table_find(GLOC_Table table, const char * key);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_TABLES_H
