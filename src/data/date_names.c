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
 * Root date names, answered from the data as chron asks for them.
 */

#include <ghoti.io/locale/macros.h>

#include <string.h>

#include <ghoti.io/chron/calendar.h>
#include <ghoti.io/locale/date_names.h>

#include "data_internal.h"

/* chron's width as an index into the data, whose fourth is for days only. */
static size_t width_index(GCHRON_NameWidth width, bool has_short) {
  switch (width) {
    case GCHRON_NAME_WIDE: return GLOC_WIDTH_WIDE;
    case GCHRON_NAME_NARROW: return GLOC_WIDTH_NARROW;
    case GCHRON_NAME_SHORT:
      return has_short ? GLOC_WIDTH_SHORT : GLOC_WIDTH_ABBREVIATED;
    case GCHRON_NAME_ABBREVIATED:
    default: return GLOC_WIDTH_ABBREVIATED;
  }
}

static bool root_name(const GCHRON_Names * self,
    const GCHRON_NameQuery * query, uint16_t * scratch,
    GCHRON_NameText * out) {
  const GLOC_DateData * data = &gloc_data_dates;
  const size_t context = query->context == GCHRON_NAME_STANDALONE
      ? GLOC_CONTEXT_STANDALONE : GLOC_CONTEXT_FORMAT;
  const size_t width = width_index(query->width, false);
  const bool gregorian = strcmp(gchron_calendar_id(query->calendar),
      gchron_calendar_id(gchron_calendar_gregorian())) == 0;
  const int32_t index = query->index;
  const GLOC_String * name = NULL;

  (void)self;
  (void)scratch;
  switch (query->field) {
    case GCHRON_NAME_FIELD_ERA:
      if (gregorian && index >= 0 && index <= 1) {
        name = &data->eras[width][index];
      }
      break;
    case GCHRON_NAME_FIELD_QUARTER:
      if (gregorian && index >= 1 && index <= 4) {
        name = &data->quarters[context][width][index - 1];
      }
      break;
    case GCHRON_NAME_FIELD_MONTH:
      if (gregorian && index >= 1 && index <= 12) {
        name = &data->months[context][width][index - 1];
      }
      break;
    case GCHRON_NAME_FIELD_WEEKDAY:
      /* 7 is Sunday there, and 0 is Sunday here. */
      if (index >= 1 && index <= 7) {
        name = &data->days[context][width_index(query->width, true)]
            [index % 7];
      }
      break;
    case GCHRON_NAME_FIELD_DAY_PERIOD:
      if (index >= 0 && index <= 1) {
        name = &data->day_periods[context][width][index];
      }
      break;
    case GCHRON_NAME_FIELD_GMT_FORMAT:
      name = &data->gmt_format;
      break;
    case GCHRON_NAME_FIELD_GMT_HOURS:
      name = &data->hour_format;
      break;
    default:
      break;
  }
  if (name == NULL) {
    return false;
  }
  out->units = name->units;
  out->length = name->length;
  return true;
}

const GCHRON_Names * gloc_root_date_names(void) {
  static const GCHRON_Names names = { "und", root_name, 7, 1, NULL };
  return &names;
}
