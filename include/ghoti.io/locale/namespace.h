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
 * @file namespace.h
 *
 * Maps every public name of this library into its version namespace.
 *
 * Kept in one file rather than beside each declaration: a type rename has to
 * be in effect before any struct tag that uses the name, and an internal
 * header may define such a tag without including the public header that
 * declares the typedef.
 *
 * `make check-symbols` fails if an exported symbol is missing from this list.
 */

#ifndef GHOTI_IO_GLOC_NAMESPACE_H
#define GHOTI_IO_GLOC_NAMESPACE_H

#include <ghoti.io/locale/libver.h>

/// @cond HIDDEN_SYMBOLS

/* Public types. GCU_* names are cutil's, and cutil has already renamed them. */
#define GLOC_Allocator GHOTIIO_LOCALE(GLOC_Allocator)
#define GLOC_Result GHOTIIO_LOCALE(GLOC_Result)
#define GLOC_String GHOTIIO_LOCALE(GLOC_String)
#define GLOC_DataVersions GHOTIIO_LOCALE(GLOC_DataVersions)
#define GLOC_NumberingSystem GHOTIIO_LOCALE(GLOC_NumberingSystem)
#define GLOC_NumberData GHOTIIO_LOCALE(GLOC_NumberData)
#define GLOC_ListType GHOTIIO_LOCALE(GLOC_ListType)
#define GLOC_ListStyle GHOTIIO_LOCALE(GLOC_ListStyle)
#define GLOC_ListPatterns GHOTIIO_LOCALE(GLOC_ListPatterns)
#define GLOC_NameContext GHOTIIO_LOCALE(GLOC_NameContext)
#define GLOC_NameWidth GHOTIIO_LOCALE(GLOC_NameWidth)
#define GLOC_FormatLength GHOTIIO_LOCALE(GLOC_FormatLength)
#define GLOC_AppendItem GHOTIIO_LOCALE(GLOC_AppendItem)
#define GLOC_SkeletonPattern GHOTIIO_LOCALE(GLOC_SkeletonPattern)
#define GLOC_IntervalPattern GHOTIIO_LOCALE(GLOC_IntervalPattern)
#define GLOC_DateData GHOTIIO_LOCALE(GLOC_DateData)
#define GLOC_CollationData GHOTIIO_LOCALE(GLOC_CollationData)
#define GLOC_Table GHOTIIO_LOCALE(GLOC_Table)

/* Public functions. */
#define gloc_allocator_default GHOTIIO_LOCALE(gloc_allocator_default)
#define gloc_result_string GHOTIIO_LOCALE(gloc_result_string)
#define gloc_version_number GHOTIIO_LOCALE(gloc_version_number)
#define gloc_version_string GHOTIIO_LOCALE(gloc_version_string)
#define gloc_data_versions GHOTIIO_LOCALE(gloc_data_versions)
#define gloc_root_number_data GHOTIIO_LOCALE(gloc_root_number_data)
#define gloc_numbering_system_count GHOTIIO_LOCALE(gloc_numbering_system_count)
#define gloc_numbering_system_at GHOTIIO_LOCALE(gloc_numbering_system_at)
#define gloc_numbering_system_find GHOTIIO_LOCALE(gloc_numbering_system_find)
#define gloc_root_list_patterns GHOTIIO_LOCALE(gloc_root_list_patterns)
#define gloc_root_list_separator GHOTIIO_LOCALE(gloc_root_list_separator)
#define gloc_root_collation GHOTIIO_LOCALE(gloc_root_collation)
#define gloc_root_date_data GHOTIIO_LOCALE(gloc_root_date_data)
#define gloc_root_date_names GHOTIIO_LOCALE(gloc_root_date_names)
#define gloc_english_zone_name GHOTIIO_LOCALE(gloc_english_zone_name)
#define GLOC_DefaultDatePatterns GHOTIIO_LOCALE(GLOC_DefaultDatePatterns)
#define gloc_english_default_date_patterns GHOTIIO_LOCALE(gloc_english_default_date_patterns)
#define gloc_table_name GHOTIIO_LOCALE(gloc_table_name)
#define gloc_table_count GHOTIIO_LOCALE(gloc_table_count)
#define gloc_table_at GHOTIIO_LOCALE(gloc_table_at)
#define gloc_table_find GHOTIIO_LOCALE(gloc_table_find)

/* Internal names, hidden, renamed so that one rule covers every name. */
#define gloc_data_numbers GHOTIIO_LOCALE(gloc_data_numbers)
#define gloc_data_numbers_count GHOTIIO_LOCALE(gloc_data_numbers_count)
#define gloc_data_default_numbering_system GHOTIIO_LOCALE(gloc_data_default_numbering_system)
#define gloc_data_numbering_systems GHOTIIO_LOCALE(gloc_data_numbering_systems)
#define gloc_data_numbering_systems_count GHOTIIO_LOCALE(gloc_data_numbering_systems_count)
#define gloc_data_lists GHOTIIO_LOCALE(gloc_data_lists)
#define gloc_data_list_separator GHOTIIO_LOCALE(gloc_data_list_separator)
#define gloc_data_dates GHOTIIO_LOCALE(gloc_data_dates)
#define gloc_data_table_pool GHOTIIO_LOCALE(gloc_data_table_pool)
#define gloc_data_tables GHOTIIO_LOCALE(gloc_data_tables)
#define gloc_data_english_date_patterns GHOTIIO_LOCALE(gloc_data_english_date_patterns)
#define gloc_data_zone_name_pool GHOTIIO_LOCALE(gloc_data_zone_name_pool)
#define gloc_data_zone_names GHOTIIO_LOCALE(gloc_data_zone_names)
#define gloc_data_zone_names_count GHOTIIO_LOCALE(gloc_data_zone_names_count)
#define GlocEntry GHOTIIO_LOCALE(GlocEntry)
#define GlocTableInfo GHOTIIO_LOCALE(GlocTableInfo)
#define GlocZoneName GHOTIIO_LOCALE(GlocZoneName)

/// @endcond

#endif // GHOTI_IO_GLOC_NAMESPACE_H
