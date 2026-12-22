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
 * @file date_names.h
 *
 * The root locale's names, in the form chron's date formatter asks for them.
 *
 * A date in the root locale is one of the patterns of gloc_root_date_data(),
 * formatted by gchron_format_pattern_utf16() with these names:
 *
 *     const GLOC_DateData * data = gloc_root_date_data(NULL);
 *     const GLOC_String * pattern = &data->default_date_time_pattern;
 *     GCHRON_FormatContext context = { 0 };
 *     context.names = gloc_root_date_names();
 *     gchron_format_pattern_utf16(pattern->units, pattern->length, &instant,
 *         zone, &context, &out, &error);
 */

#ifndef GHOTI_IO_GLOC_DATE_NAMES_H
#define GHOTI_IO_GLOC_DATE_NAMES_H

#include <ghoti.io/locale/macros.h>

#include <ghoti.io/chron/format.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The root locale's date and time names.
 *
 * Months, quarters and eras are the Gregorian calendar's, and are given for
 * that calendar only. A name this build does not carry is answered with
 * nothing, and chron then does what UTS 35 says or refuses the letter: there
 * are no zone names, so a zone is written as its offset, and no words for noon,
 * midnight or the parts of a day, which root has none of.
 *
 * GLOC_DateData::gmt_zero_format is not given either. ICU has written a zero
 * offset as `GMT+0` and `GMT+00:00` since CLDR 48, whose UTS 35 shows it so.
 *
 * The week starts on Sunday and a year's first week needs one day in it. A
 * locale with no region takes the one that likely subtags give it, which for
 * und is US.
 *
 * Answering reads static data only: it is bounded, allocates nothing and can
 * be done from any thread.
 *
 * @return The provider. Static; never NULL.
 */
GLOC_API const GCHRON_Names * gloc_root_date_names(void);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_DATE_NAMES_H
