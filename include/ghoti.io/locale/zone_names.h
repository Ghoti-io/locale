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
 * @file zone_names.h
 *
 * The names of time zones in English, as a date is written with them:
 * `Tue Jun 03 2025 06:20:30 GMT-0400 (Eastern Daylight Time)`.
 */

#ifndef GHOTI_IO_GLOC_ZONE_NAMES_H
#define GHOTI_IO_GLOC_ZONE_NAMES_H

#include <ghoti.io/locale/macros.h>

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A time zone's long name in English, such as "Eastern Daylight Time".
 *
 * It is CLDR's name for the zone itself ("Coordinated Universal Time"), or for
 * the group of zones it keeps time with now. There is one pair of names for a
 * zone, whatever the date: Lisbon kept Central European Time in 1993, and its
 * names are those of Western Europe then too. That is how browsers write a
 * date.
 *
 * **@p is_daylight is not the time zone database's flag.** It asks for the name
 * used while clocks are ahead of the zone's other time of year. The database
 * sets its flag for Ireland in winter, when clocks are behind, and does the same
 * for Morocco in Ramadan; the Irish name for the summer is "Irish Standard Time",
 * which is the answer here for true. A caller holding the database's flag compares the
 * offset with that of the season beside it.
 *
 * A name exists for a season whether or not the zone has one now: Tokyo answers
 * "Japan Daylight Time" for true.
 *
 * @param zone_id An identifier of the IANA time zone database, spelled as it
 *   spells it. A link such as "US/Eastern" answers for the zone it stands for.
 * @param is_daylight Whether the name is for the season with clocks ahead.
 * @return The name: UTF-8, at most 128 bytes, its parentheses balanced, static.
 *   NULL when @p zone_id is NULL or not known, or CLDR has no such name in
 *   English, as for "Etc/GMT+5"; a date then shows its offset.
 */
GLOC_API const char * gloc_english_zone_name(
    const char * zone_id, bool is_daylight);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_ZONE_NAMES_H
