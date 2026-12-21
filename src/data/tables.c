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
 * Lookup in the locale-independent tables.
 */

#include <ghoti.io/locale/macros.h>

#include <string.h>

#include "data_internal.h"

static const GlocTableInfo * info(GLOC_Table table) {
  return (unsigned)table < GLOC_TABLE_COUNT ? &gloc_data_tables[table] : NULL;
}

const char * gloc_table_name(GLOC_Table table) {
  const GlocTableInfo * t = info(table);
  return t ? t->name : NULL;
}

size_t gloc_table_count(GLOC_Table table) {
  const GlocTableInfo * t = info(table);
  return t ? t->count : 0;
}

bool gloc_table_at(
    GLOC_Table table, size_t index, const char ** key, const char ** value) {
  const GlocTableInfo * t = info(table);
  if (t == NULL || index >= t->count) {
    return false;
  }
  if (key != NULL) {
    *key = gloc_data_table_pool + t->entries[index].key;
  }
  if (value != NULL) {
    *value = gloc_data_table_pool + t->entries[index].value;
  }
  return true;
}

const char * gloc_table_find(GLOC_Table table, const char * key) {
  const GlocTableInfo * t = info(table);
  if (t == NULL || key == NULL) {
    return NULL;
  }
  size_t low = 0;
  size_t high = t->count;
  while (low < high) {
    const size_t mid = low + (high - low) / 2;
    const int order =
        strcmp(key, gloc_data_table_pool + t->entries[mid].key);
    if (order == 0) {
      return gloc_data_table_pool + t->entries[mid].value;
    }
    if (order < 0) {
      high = mid;
    }
    else {
      low = mid + 1;
    }
  }
  return NULL;
}
