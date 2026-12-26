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
 * Root date data.
 */

#include <ghoti.io/locale/macros.h>

#include <string.h>

#include "data_internal.h"

const GLOC_DateData * gloc_root_date_data(const char * calendar) {
  if (calendar != NULL && strcmp(calendar, gloc_data_dates.calendar) != 0) {
    return NULL;
  }
  return &gloc_data_dates;
}

const GLOC_DefaultDatePatterns * gloc_english_default_date_patterns(void) {
  return &gloc_data_english_date_patterns;
}
