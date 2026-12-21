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
 * Numbering systems and root number data.
 */

#include <ghoti.io/locale/macros.h>

#include <string.h>

#include "data_internal.h"

size_t gloc_numbering_system_count(void) {
  return gloc_data_numbering_systems_count;
}

const GLOC_NumberingSystem * gloc_numbering_system_at(size_t index) {
  if (index >= gloc_data_numbering_systems_count) {
    return NULL;
  }
  return &gloc_data_numbering_systems[index];
}

const GLOC_NumberingSystem * gloc_numbering_system_find(const char * id) {
  if (id == NULL) {
    return NULL;
  }
  size_t low = 0;
  size_t high = gloc_data_numbering_systems_count;
  while (low < high) {
    const size_t mid = low + (high - low) / 2;
    const int order = strcmp(id, gloc_data_numbering_systems[mid].id);
    if (order == 0) {
      return &gloc_data_numbering_systems[mid];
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

const GLOC_NumberData * gloc_root_number_data(const char * numbering_system) {
  if (numbering_system == NULL) {
    numbering_system = gloc_data_default_numbering_system;
  }
  for (size_t i = 0; i < gloc_data_numbers_count; i++) {
    if (strcmp(numbering_system, gloc_data_numbers[i].numbering_system) == 0) {
      return &gloc_data_numbers[i];
    }
  }
  return NULL;
}
