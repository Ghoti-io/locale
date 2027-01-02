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
 * Prints the data this build carries and a few root values.
 */

#include <ghoti.io/locale/locale.h>

#include <stdio.h>

/* A root string is UTF-16; these are all ASCII, so printing is a narrowing. */
static void print_ascii(const char * label, const GLOC_String * s) {
  printf("%s: ", label);
  for (size_t i = 0; i < s->length; i++) {
    putchar(s->units[i] < 0x80 ? (int)s->units[i] : '?');
  }
  putchar('\n');
}

/** @brief Print the versions and a few root values. */
int main(void) {
  const GLOC_DataVersions * v = gloc_data_versions();
  printf("Ghoti.io Locale %s: CLDR %s, Unicode %s, tzdata %s\n",
      gloc_version_string(), v->cldr_release, v->unicode_version,
      v->tzdata_release);
  print_ascii("number pattern", &gloc_root_number_data(NULL)->decimal_pattern);
  print_ascii("date and time",
      &gloc_root_date_data(NULL)->default_date_time_pattern);
  print_ascii("list separator", gloc_root_list_separator());
  printf("en maximizes to %s\n",
      gloc_table_find(GLOC_TABLE_LIKELY_SUBTAGS, "en"));
  return 0;
}
