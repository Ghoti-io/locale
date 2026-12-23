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
 * Lookup of a zone's English names.
 */

#include <ghoti.io/locale/macros.h>

#include <string.h>

#include <ghoti.io/locale/zone_names.h>

#include "data_internal.h"

const char * gloc_english_zone_name(const char * zone_id, bool is_daylight) {
  if (zone_id == NULL) {
    return NULL;
  }
  size_t low = 0;
  size_t high = gloc_data_zone_names_count;
  while (low < high) {
    const size_t mid = low + (high - low) / 2;
    const GlocZoneName * zone = &gloc_data_zone_names[mid];
    const int order = strcmp(zone_id, gloc_data_zone_name_pool + zone->id);
    if (order == 0) {
      const uint16_t name = is_daylight ? zone->daylight : zone->standard;
      return name != 0 ? gloc_data_zone_name_pool + name : NULL;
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
