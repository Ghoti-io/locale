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
 * @file lists.h
 *
 * The root locale's list patterns.
 *
 * Each pattern holds the fields {0} and {1}. To join a list of three or more,
 * start joins the first element to the rest, middle joins the elements between
 * and end joins the last; two elements use the pattern for two.
 */

#ifndef GHOTI_IO_GLOC_LISTS_H
#define GHOTI_IO_GLOC_LISTS_H

#include <ghoti.io/locale/macros.h>

#include <ghoti.io/locale/data.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a list means, as CLDR and ECMA-402 name them. */
typedef enum {
  GLOC_LIST_AND = 0, ///< CLDR "standard"; ECMA-402 "conjunction".
  GLOC_LIST_OR,      ///< "disjunction".
  GLOC_LIST_UNIT,    ///< A list of measures.
  GLOC_LIST_TYPE_COUNT
} GLOC_ListType;

/** @brief How long the wording is. */
typedef enum {
  GLOC_LIST_LONG = 0,
  GLOC_LIST_SHORT,
  GLOC_LIST_NARROW,
  GLOC_LIST_STYLE_COUNT
} GLOC_ListStyle;

/** @brief The four patterns of one type and style. */
typedef struct GLOC_ListPatterns {
  GLOC_String two;    ///< A list of exactly two.
  GLOC_String start;  ///< The first element and the rest.
  GLOC_String middle; ///< An element inside and the rest.
  GLOC_String end;    ///< The next to last element and the last.
} GLOC_ListPatterns;

/**
 * @brief The root locale's patterns for a type and a style.
 *
 * @return The patterns, or NULL when either argument is out of range.
 */
GLOC_API const GLOC_ListPatterns * gloc_root_list_patterns(
    GLOC_ListType type, GLOC_ListStyle style);

/**
 * @brief The text the root locale puts between the elements of a list: what
 * the long "and" middle pattern holds between its two fields.
 *
 * @return ", " in the pinned release; a pointer to static storage, never NULL.
 */
GLOC_API const GLOC_String * gloc_root_list_separator(void);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_LISTS_H
