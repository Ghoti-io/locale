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
 * @file data.h
 *
 * The string type every data accessor returns, and the versions of the data
 * this build carries.
 *
 * All text is UTF-16 code units, which is what an ECMAScript engine formats in.
 * Everything returned by this library's accessors is compiled in: it lives as
 * long as the library is loaded, is never written to, and may be read from any
 * number of threads at once. No accessor allocates, reads the environment or
 * the C locale, or touches the file system.
 */

#ifndef GHOTI_IO_GLOC_DATA_H
#define GHOTI_IO_GLOC_DATA_H

#include <ghoti.io/locale/macros.h>

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A string in UTF-16 code units.
 *
 * The length is authoritative. A zero code unit follows the last one, for a
 * consumer that wants a terminated array, and no string holds one inside it.
 * The strings are well-formed UTF-16: there is no lone surrogate.
 */
typedef struct GLOC_String {
  const uint16_t * units; ///< The code units; never NULL.
  size_t length;          ///< Number of code units, the terminator excluded.
} GLOC_String;

/**
 * @brief Which data this build carries.
 *
 * One process should not mix releases: compare these with the versions of
 * whatever else holds Unicode data.
 */
typedef struct GLOC_DataVersions {
  const char * cldr_release;    ///< The CLDR release, such as "48.2".
  const char * unicode_version; ///< The Unicode version its data declares.
  const char * tzdata_release;  ///< The time zone database it was built with.
  uint32_t pack_format;         ///< Locale pack format read; 0, no packs yet.
} GLOC_DataVersions;

/**
 * @brief The versions of the compiled-in data.
 *
 * @return A pointer to static storage, never NULL.
 */
GLOC_API const GLOC_DataVersions * gloc_data_versions(void);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_DATA_H
