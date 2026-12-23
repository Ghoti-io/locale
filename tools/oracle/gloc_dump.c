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
 * Prints the compiled-in data as "key<tab>value" lines, UTF-8, for comparison
 * with another implementation. tools/oracle/icu_root.cpp answers the same
 * keys.
 */

#include <ghoti.io/locale/locale.h>

#include <stdio.h>
#include <string.h>

static void put_cp(uint32_t c) {
  if (c < 0x80) {
    putchar((int)c);
  }
  else if (c < 0x800) {
    putchar((int)(0xC0 | (c >> 6)));
    putchar((int)(0x80 | (c & 0x3F)));
  }
  else if (c < 0x10000) {
    putchar((int)(0xE0 | (c >> 12)));
    putchar((int)(0x80 | ((c >> 6) & 0x3F)));
    putchar((int)(0x80 | (c & 0x3F)));
  }
  else {
    putchar((int)(0xF0 | (c >> 18)));
    putchar((int)(0x80 | ((c >> 12) & 0x3F)));
    putchar((int)(0x80 | ((c >> 6) & 0x3F)));
    putchar((int)(0x80 | (c & 0x3F)));
  }
}

static void put_units(const uint16_t * u, size_t n) {
  for (size_t i = 0; i < n; i++) {
    uint32_t c = u[i];
    if (c >= 0xD800 && c <= 0xDBFF && i + 1 < n) {
      c = 0x10000 + ((c - 0xD800) << 10) + (u[++i] - 0xDC00);
    }
    put_cp(c);
  }
}

static void line(const char * key, const GLOC_String * value) {
  printf("%s\t", key);
  put_units(value->units, value->length);
  putchar('\n');
}

/* Join n of the letters a, b, c, ... with a list's four patterns. */
static void join(const GLOC_ListPatterns * p, int n, const char * key) {
  uint16_t out[512];
  size_t length = 0;
  out[length++] = (uint16_t)('a' + n - 1);
  for (int i = n - 2; i >= 0; i--) {
    const GLOC_String * pattern = n == 2 ? &p->two
        : i == 0                         ? &p->start
        : i == n - 2                     ? &p->end
                                         : &p->middle;
    uint16_t next[512];
    size_t m = 0;
    for (size_t k = 0; k < pattern->length; k++) {
      const uint16_t * u = pattern->units + k;
      if (k + 2 < pattern->length && u[0] == '{' && u[2] == '}') {
        if (u[1] == '0') {
          next[m++] = (uint16_t)('a' + i);
        }
        else {
          memcpy(next + m, out, length * sizeof *out);
          m += length;
        }
        k += 2;
      }
      else {
        next[m++] = *u;
      }
    }
    memcpy(out, next, m * sizeof *out);
    length = m;
  }
  printf("%s\t", key);
  put_units(out, length);
  putchar('\n');
}

static void numbers(void) {
  for (size_t i = 0; i < gloc_numbering_system_count(); i++) {
    const GLOC_NumberingSystem * s = gloc_numbering_system_at(i);
    if (s->rules != NULL) {
      continue;
    }
    printf("ns.%s\t", s->id);
    for (int d = 0; d < 10; d++) {
      put_cp(s->digits[d]);
    }
    putchar('\n');
    const GLOC_NumberData * n = gloc_root_number_data(s->id);
    const struct {
      const char * name;
      const GLOC_String * value;
    } fields[] = {{"decimal", &n->decimal}, {"group", &n->group},
        {"percentSign", &n->percent_sign}, {"plusSign", &n->plus_sign},
        {"minusSign", &n->minus_sign},
        {"approximatelySign", &n->approximately_sign},
        {"exponential", &n->exponential}, {"perMille", &n->per_mille},
        {"infinity", &n->infinity}, {"nan", &n->nan},
        {"pattern.decimal", &n->decimal_pattern},
        {"pattern.percent", &n->percent_pattern},
        {"pattern.scientific", &n->scientific_pattern},
        {"pattern.currency", &n->currency_pattern},
        {"pattern.accounting", &n->accounting_pattern}};
    for (size_t f = 0; f < sizeof fields / sizeof *fields; f++) {
      char key[96];
      snprintf(key, sizeof key, "num.%s.%s", s->id, fields[f].name);
      line(key, fields[f].value);
    }
    printf("num.%s.grouping\t%d,%d,%d\n", s->id, n->primary_grouping,
        n->secondary_grouping, n->minimum_grouping_digits);
  }
}

static void lists(void) {
  static const char * const types[] = {"and", "or", "unit"};
  static const char * const styles[] = {"long", "short", "narrow"};
  for (int t = 0; t < GLOC_LIST_TYPE_COUNT; t++) {
    for (int s = 0; s < GLOC_LIST_STYLE_COUNT; s++) {
      const GLOC_ListPatterns * p =
          gloc_root_list_patterns((GLOC_ListType)t, (GLOC_ListStyle)s);
      for (int n = 2; n <= 4; n++) {
        char key[64];
        snprintf(key, sizeof key, "list.%s.%s.%d", types[t], styles[s], n);
        join(p, n, key);
      }
    }
  }
}

static void dates(void) {
  static const char * const contexts[] = {"format", "standalone"};
  static const char * const widths[] = {"wide", "abbreviated", "narrow",
      "short"};
  const GLOC_DateData * d = gloc_root_date_data(NULL);
  char key[96];
  for (int c = 0; c < GLOC_CONTEXT_COUNT; c++) {
    for (int w = 0; w < GLOC_WIDTH_COUNT; w++) {
      for (int i = 0; i < 7; i++) {
        snprintf(key, sizeof key, "date.days.%s.%s.%d", contexts[c],
            widths[w], i);
        line(key, &d->days[c][w][i]);
      }
      if (w == GLOC_WIDTH_SHORT) {
        continue;
      }
      for (int i = 0; i < 12; i++) {
        snprintf(key, sizeof key, "date.months.%s.%s.%d", contexts[c],
            widths[w], i);
        line(key, &d->months[c][w][i]);
      }
      for (int i = 0; i < 4; i++) {
        snprintf(key, sizeof key, "date.quarters.%s.%s.%d", contexts[c],
            widths[w], i);
        line(key, &d->quarters[c][w][i]);
      }
    }
  }
  for (int i = 0; i < 2; i++) {
    snprintf(key, sizeof key, "date.ampm.%d", i);
    line(key, &d->day_periods[GLOC_CONTEXT_FORMAT][GLOC_WIDTH_ABBREVIATED][i]);
    for (int w = 0; w < 3; w++) {
      snprintf(key, sizeof key, "date.eras.%s.%d", widths[w], i);
      line(key, &d->eras[w][i]);
    }
  }
  for (int i = 0; i < GLOC_FORMAT_LENGTH_COUNT; i++) {
    snprintf(key, sizeof key, "date.format.date.%d", i);
    line(key, &d->date_formats[i]);
    snprintf(key, sizeof key, "date.format.time.%d", i);
    line(key, &d->time_formats[i]);
  }
  for (size_t i = 0; i < d->available_format_count; i++) {
    snprintf(key, sizeof key, "date.skeleton.%s",
        d->available_formats[i].skeleton);
    line(key, &d->available_formats[i].pattern);
  }
  line("date.default.date", &d->default_date_pattern);
  line("date.default.time", &d->default_time_pattern);
  line("date.default.datetime", &d->default_date_time_pattern);
}

/* A table as keys under a prefix, its values unchanged. */
static void table(const char * prefix, GLOC_Table t) {
  const char * key;
  const char * value;
  for (size_t i = 0; gloc_table_at(t, i, &key, &value); i++) {
    printf("%s.%s\t%s\n", prefix, key, value);
  }
}

/* The English names of the zones in a list, one identifier a line. */
static int zone_names(const char * path) {
  char id[256];
  FILE * in = fopen(path, "r");
  if (in == NULL) {
    fprintf(stderr, "gloc_dump: no %s\n", path);
    return 1;
  }
  while (fgets(id, sizeof id, in) != NULL) {
    id[strcspn(id, "\n")] = '\0';
    for (int season = 0; season < 2; season++) {
      const char * name = gloc_english_zone_name(id, season != 0);
      printf("zonename.%s.%s\t%s\n", season ? "daylight" : "standard", id,
          name != NULL ? name : "");
    }
  }
  fclose(in);
  return 0;
}

int main(int argc, char ** argv) {
  if (argc != 2) {
    fprintf(stderr, "usage: gloc_dump <list of time zones>\n");
    return 2;
  }
  numbers();
  lists();
  dates();
  table("likely", GLOC_TABLE_LIKELY_SUBTAGS);
  table("firstday", GLOC_TABLE_WEEK_FIRST_DAY);
  table("mindays", GLOC_TABLE_WEEK_MIN_DAYS);
  table("weekendstart", GLOC_TABLE_WEEKEND_START);
  table("weekendend", GLOC_TABLE_WEEKEND_END);
  table("currency", GLOC_TABLE_CURRENCY_FRACTIONS);
  table("cardinal", GLOC_TABLE_PLURAL_CARDINAL);
  table("ordinal", GLOC_TABLE_PLURAL_ORDINAL);
  table("metazone", GLOC_TABLE_METAZONE);
  return zone_names(argv[1]);
}
