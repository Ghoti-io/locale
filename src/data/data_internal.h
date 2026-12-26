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
 * The shapes the generated files and their accessors share.
 */

#ifndef GHOTI_IO_GLOC_SRC_DATA_DATA_INTERNAL_H
#define GHOTI_IO_GLOC_SRC_DATA_DATA_INTERNAL_H

#include <ghoti.io/locale/macros.h>

#include <ghoti.io/locale/dates.h>
#include <ghoti.io/locale/lists.h>
#include <ghoti.io/locale/numbers.h>
#include <ghoti.io/locale/tables.h>

/** One table entry: offsets of the key and value in the table pool. */
typedef struct {
  uint32_t key;
  uint32_t value;
} GlocEntry;

/** One table. */
typedef struct {
  const char * name;
  const GlocEntry * entries;
  size_t count;
} GlocTableInfo;

/**
 * One zone's English names, as offsets in their pool. A name that CLDR does not
 * give is offset 0, the empty string.
 */
typedef struct {
  uint16_t id;
  uint16_t standard;
  uint16_t daylight;
} GlocZoneName;

extern const GLOC_NumberData gloc_data_numbers[];
extern const size_t gloc_data_numbers_count;
extern const char gloc_data_default_numbering_system[];
extern const GLOC_NumberingSystem gloc_data_numbering_systems[];
extern const size_t gloc_data_numbering_systems_count;
extern const GLOC_ListPatterns gloc_data_lists[GLOC_LIST_TYPE_COUNT]
    [GLOC_LIST_STYLE_COUNT];
extern const GLOC_String gloc_data_list_separator;
extern const GLOC_DateData gloc_data_dates;
extern const GLOC_DefaultDatePatterns gloc_data_english_date_patterns;
extern const char gloc_data_table_pool[];
extern const GlocTableInfo gloc_data_tables[];
extern const char gloc_data_zone_name_pool[];
extern const GlocZoneName gloc_data_zone_names[];
extern const size_t gloc_data_zone_names_count;

#endif // GHOTI_IO_GLOC_SRC_DATA_DATA_INTERNAL_H
