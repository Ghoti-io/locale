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
 * The three default formats of und, from this library's patterns and names
 * through chron's formatter, for the comparison with V8 and ICU.
 *
 * Reads "zone<tab>milliseconds" lines and prints
 * "offset<tab>date<tab>time<tab>date-time" for each, the offset in seconds as
 * chron's zone database has it. With "fixed" as the argument the first field is
 * an offset in seconds instead of a zone, so that text can be compared at the
 * offset another database gave. With "version" it prints what it was built from
 * and which zone database it found.
 */

#include <ghoti.io/chron/chron.h>
#include <ghoti.io/cutil/utf.h>
#include <ghoti.io/locale/locale.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int print(const GLOC_String * pattern, const GCHRON_Instant * instant,
    const GCHRON_Zone * zone) {
  GCHRON_FormatContext context;
  GCHRON_FormatOutput out;
  GCHRON_Error error;
  uint16_t units[128];
  char text[512];
  size_t length = 0;

  memset(&context, 0, sizeof(context));
  memset(&out, 0, sizeof(out));
  context.names = gloc_root_date_names();
  out.units = units;
  out.unit_capacity = sizeof(units) / sizeof(units[0]);
  if (gchron_format_pattern_utf16(pattern->units, pattern->length, instant,
          zone, &context, &out, &error) != GCHRON_OK) {
    printf("\t(refused: %s)", gchron_diag_string(error.diag));
    return 0;
  }
  if (gcu_utf16_to_utf8_n(units, out.unit_count, text, sizeof(text),
          GCU_UTF_REFUSE, &length, NULL) != GCU_UTF_OK) {
    return 1;
  }
  printf("\t%.*s", (int)length, text);
  return 0;
}

int main(int argc, char ** argv) {
  const bool fixed = argc > 1 && strcmp(argv[1], "fixed") == 0;
  const GLOC_DateData * data = gloc_root_date_data(NULL);
  GCHRON_ZoneDb * db = NULL;
  char line[256];

  if (gchron_zonedb_default(NULL, NULL, &db) != GCHRON_OK) {
    fprintf(stderr, "gloc_dates: no zone database\n");
    return 2;
  }
  if (argc > 1 && strcmp(argv[1], "version") == 0) {
    printf("library: CLDR %s, zones %s\n",
        gloc_data_versions()->cldr_release, gchron_zonedb_version(db));
    gchron_zonedb_destroy(db);
    return 0;
  }
  while (fgets(line, sizeof(line), stdin) != NULL) {
    char * tab = strchr(line, '\t');
    const GCHRON_Zone * zone = NULL;
    GCHRON_ZoneInfo info = {0, false, NULL};
    GCHRON_Instant instant;
    if (tab == NULL) {
      return 2;
    }
    *tab = '\0';
    if (gchron_instant_from_unix_millis(strtoll(tab + 1, NULL, 10), &instant)
        != GCHRON_OK) {
      return 2;
    }
    if (fixed) {
      info.offset_sec = atoi(line);
      instant.sec += info.offset_sec;
    }
    else if (gchron_zonedb_zone(db, line, &zone) != GCHRON_OK) {
      printf("(no zone)\t\t\t\n");
      continue;
    }
    else if (gchron_zone_offset_at(zone, instant, &info) != GCHRON_OK) {
      return 2;
    }
    printf("%d", (int)info.offset_sec);
    if (print(&data->default_date_pattern, &instant, zone) != 0
        || print(&data->default_time_pattern, &instant, zone) != 0
        || print(&data->default_date_time_pattern, &instant, zone) != 0) {
      return 2;
    }
    putchar('\n');
  }
  gchron_zonedb_destroy(db);
  return 0;
}
