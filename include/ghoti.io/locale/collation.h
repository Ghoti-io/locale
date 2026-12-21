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
 * @file collation.h
 *
 * The root locale's collation table: CLDR's root collation, for the collator
 * of the Ghoti.io Unicode library.
 *
 * The bytes are in that library's collation table format, version 1. Its
 * guni_collation_table_open() reads them in place, and checks all of them,
 * which costs a good part of a millisecond: open the table once and keep the
 * result, which any number of threads may use.
 *
 * @code
 * const GLOC_CollationData * data = gloc_root_collation();
 * GUNI_CollationTable table;
 * GUNI_Collator collator;
 * guni_collation_table_open(&table, data->bytes, data->size, NULL);
 * guni_collator_init(&collator, &table, NULL);
 * @endcode
 */

#ifndef GHOTI_IO_GLOC_COLLATION_H
#define GHOTI_IO_GLOC_COLLATION_H

#include <ghoti.io/locale/macros.h>

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A collation table, as bytes. */
typedef struct GLOC_CollationData {
  const uint8_t * bytes; ///< The table; never NULL.
  size_t size;           ///< Its size in bytes.
} GLOC_CollationData;

/**
 * @brief The root locale's collation table.
 *
 * Its settings are UTS #35's defaults: tertiary strength, no variable
 * characters ignored, digits compared one by one, and no reordering. Han
 * characters are in radical-stroke order. It has room between its weights for
 * a tailoring to be made over it.
 *
 * @return A pointer to static storage, never NULL.
 */
GLOC_API const GLOC_CollationData * gloc_root_collation(void);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_COLLATION_H
