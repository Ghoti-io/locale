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
 * Root list patterns.
 */

#include <ghoti.io/locale/macros.h>

#include "data_internal.h"

const GLOC_ListPatterns * gloc_root_list_patterns(
    GLOC_ListType type, GLOC_ListStyle style) {
  if ((unsigned)type >= GLOC_LIST_TYPE_COUNT ||
      (unsigned)style >= GLOC_LIST_STYLE_COUNT) {
    return NULL;
  }
  return &gloc_data_lists[type][style];
}

const GLOC_String * gloc_root_list_separator(void) {
  return &gloc_data_list_separator;
}
