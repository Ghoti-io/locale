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
 * The library's side of the collation comparison.
 *
 * gloc_collate <questions> : answers each line collation_questions.py wrote,
 * with <, = or >.
 *
 * gloc_collate : writes questions instead. It sorts every assigned character,
 * the surrogates and a part of the rest, and asks about each one and the next,
 * at three strengths: the whole order of single characters.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ghoti.io/locale/locale.h>
#include <ghoti.io/unicode/unicode.h>

static GUNI_CollationTable table;
static GUNI_Collator sorting;

static void die(const char * why) {
  fprintf(stderr, "gloc_collate: %s\n", why);
  exit(1);
}

static int answer(const GUNI_Collator * collator, const uint16_t * a,
    size_t a_length, const uint16_t * b, size_t b_length) {
  int order = 0;
  if (guni_collate_utf16(
          collator, a, a_length, b, b_length, NULL, NULL, &order)
      != GUNI_OK) {
    die("a comparison failed");
  }
  return order;
}

static size_t encode(uint32_t cp, uint16_t out[2]) {
  if (cp <= 0xFFFF) {
    out[0] = (uint16_t)cp;
    return 1;
  }
  out[0] = (uint16_t)(0xD7C0 + (cp >> 10));
  out[1] = (uint16_t)(0xDC00 + (cp & 0x3FF));
  return 2;
}

static int by_order(const void * left, const void * right) {
  const uint32_t x = *(const uint32_t *)left;
  const uint32_t y = *(const uint32_t *)right;
  uint16_t a[2];
  uint16_t b[2];
  const size_t a_length = encode(x, a);
  const size_t b_length = encode(y, b);
  const int order = answer(&sorting, a, a_length, b, b_length);
  return order != 0 ? order : x < y ? -1 : x > y;
}

static void ask(void) {
  static uint32_t all[0x110000];
  size_t count = 0;
  for (uint32_t cp = 0; cp < 0x110000; cp++) {
    const GUNI_GeneralCategory category = guni_general_category(cp);
    if ((category != GUNI_GC_CN && category != GUNI_GC_CO) || cp % 211 == 0) {
      all[count++] = cp;
    }
  }
  qsort(all, count, sizeof *all, by_order);
  for (size_t i = 0; i + 1 < count; i++) {
    uint16_t a[2];
    uint16_t b[2];
    const size_t a_length = encode(all[i], a);
    const size_t b_length = encode(all[i + 1], b);
    for (int strength = 1; strength <= 3; strength++) {
      printf("%d 0 1 0 0 0 0 -\t%X", strength, a[0]);
      if (a_length == 2) {
        printf(" %X", a[1]);
      }
      printf("\t%X", b[0]);
      if (b_length == 2) {
        printf(" %X", b[1]);
      }
      putchar('\n');
    }
  }
}

static uint32_t group(const char * name) {
  static const char * const core[] = {
      "space", "punct", "symbol", "currency", "digit"};
  for (uint32_t i = 0; i < 5; i++) {
    if (strcmp(name, core[i]) == 0) {
      return i + 1;
    }
  }
  if (strlen(name) != 4) {
    die("not a script");
  }
  return GUNI_COLLATION_SCRIPT(name[0], name[1], name[2], name[3]);
}

static size_t units(char * text, uint16_t * out, size_t capacity) {
  size_t count = 0;
  for (char * at = strtok(text, " \n"); at != NULL; at = strtok(NULL, " \n")) {
    if (count == capacity) {
      die("a string too long");
    }
    out[count++] = (uint16_t)strtoul(at, NULL, 16);
  }
  return count;
}

int main(int argc, char ** argv) {
  const GLOC_CollationData * data = gloc_root_collation();
  if (guni_collation_table_open(&table, data->bytes, data->size, NULL)
          != GUNI_OK
      || guni_collator_init(&sorting, &table, NULL) != GUNI_OK) {
    die("the root table does not open");
  }
  if (argc < 2) {
    ask();
    return 0;
  }
  FILE * file = fopen(argv[1], "r");
  if (file == NULL) {
    die("no questions");
  }
  static char line[65536];
  while (fgets(line, sizeof line, file) != NULL) {
    char * a = strchr(line, '\t');
    char * b = a == NULL ? NULL : strchr(a + 1, '\t');
    if (b == NULL || strchr(b, '\n') == NULL) {
      die("a line that is not a question");
    }
    *a++ = '\0';
    *b++ = '\0';
    int n[7];
    char names[128];
    if (sscanf(line, "%d %d %d %d %d %d %d %127s", n, n + 1, n + 2, n + 3,
            n + 4, n + 5, n + 6, names)
        != 8) {
      die("settings that are not settings");
    }
    GUNI_CollationOptions options;
    guni_collation_options_default(&options);
    options.strength = (GUNI_CollationStrength)n[0];
    options.alternate = (GUNI_CollationAlternate)n[1];
    options.max_variable = (GUNI_CollationMaxVariable)n[2];
    options.case_first = (GUNI_CollationCaseFirst)n[3];
    options.case_level = n[4] != 0;
    options.numeric = n[5] != 0;
    options.backward_secondary = n[6] != 0;
    uint32_t codes[16];
    size_t count = 0;
    if (strcmp(names, "-") != 0) {
      for (char * at = strtok(names, ","); at != NULL && count < 16;
           at = strtok(NULL, ",")) {
        codes[count++] = group(at);
      }
    }
    options.reorder = codes;
    options.reorder_count = count;
    GUNI_Collator collator;
    if (guni_collator_init(&collator, &table, &options) != GUNI_OK) {
      die("the settings are refused");
    }
    static uint16_t left[16384];
    static uint16_t right[16384];
    const size_t left_length = units(a, left, 16384);
    const size_t right_length = units(b, right, 16384);
    puts(&"<\0=\0>"[2
        * (answer(&collator, left, left_length, right, right_length) + 1)]);
  }
  const int failed = ferror(file);
  fclose(file);
  return failed != 0;
}
