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
 * @file numbers.h
 *
 * Numbering systems, and the root locale's number symbols and patterns.
 *
 * The patterns are LDML number patterns, unchanged: applying one is not this
 * library's. Grouping sizes are read from the decimal pattern so that an applier
 * need not.
 */

#ifndef GHOTI_IO_GLOC_NUMBERS_H
#define GHOTI_IO_GLOC_NUMBERS_H

#include <ghoti.io/locale/macros.h>

#include <ghoti.io/locale/data.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief One CLDR numbering system.
 *
 * A numeric system has ten digits. An algorithmic one (Roman numerals,
 * Armenian and the like) names the rule set that writes it instead, and its
 * digits are all zero.
 */
typedef struct GLOC_NumberingSystem {
  const char * id;     ///< The identifier, such as "latn".
  uint32_t digits[10]; ///< Code points for 0 to 9, which need not be BMP.
  const char * rules;  ///< NULL for a numeric system, else the rule set name.
} GLOC_NumberingSystem;

/**
 * @brief The root locale's number data for one numbering system.
 */
typedef struct GLOC_NumberData {
  const char * locale;           ///< "und".
  const char * numbering_system; ///< The system these symbols are for.
  uint32_t digits[10];           ///< Its code points for 0 to 9.
  GLOC_String decimal;           ///< Decimal separator.
  GLOC_String group;             ///< Grouping separator.
  GLOC_String list;              ///< Separator of a list of numbers.
  GLOC_String percent_sign; ///< Percent sign.
  GLOC_String plus_sign; ///< Plus sign.
  GLOC_String minus_sign; ///< Minus sign.
  GLOC_String approximately_sign; ///< Marks an approximate value.
  GLOC_String exponential; ///< Exponent separator.
  GLOC_String superscripting_exponent; ///< Precedes a superscript exponent.
  GLOC_String per_mille; ///< Per mille sign.
  GLOC_String infinity; ///< Infinity.
  GLOC_String nan; ///< Not a number.
  GLOC_String time_separator; ///< Separator in a time.
  GLOC_String decimal_pattern; ///< CLDR pattern for a decimal number.
  GLOC_String percent_pattern; ///< CLDR pattern for a percentage.
  GLOC_String scientific_pattern; ///< CLDR pattern for scientific notation.
  GLOC_String currency_pattern; ///< CLDR pattern for a currency amount.
  GLOC_String accounting_pattern; ///< CLDR pattern for accounting.
  uint8_t primary_grouping;       ///< Digits in the group next to the point.
  uint8_t secondary_grouping;     ///< Digits in each group further left.
  uint8_t minimum_grouping_digits; ///< CLDR's minimumGroupingDigits.
} GLOC_NumberData;

/**
 * @brief The root locale's number data.
 *
 * @param numbering_system A numeric numbering system such as "latn" or
 *        "arab", or NULL for the root locale's default.
 * @return The data, or NULL when the identifier is not a numeric numbering
 *         system. gloc_numbering_system_find() tells an algorithmic system
 *         from an unknown identifier.
 */
GLOC_API const GLOC_NumberData * gloc_root_number_data(
    const char * numbering_system);

/** @brief How many numbering systems CLDR defines. */
GLOC_API size_t gloc_numbering_system_count(void);

/**
 * @brief The numbering system at an index, in identifier order.
 *
 * @param index Below gloc_numbering_system_count().
 * @return The system, or NULL past the end.
 */
GLOC_API const GLOC_NumberingSystem * gloc_numbering_system_at(size_t index);

/**
 * @brief The numbering system with an identifier.
 *
 * @param id The identifier, compared exactly (CLDR's are lower case).
 * @return The system, or NULL when there is none or @p id is NULL.
 */
GLOC_API const GLOC_NumberingSystem * gloc_numbering_system_find(
    const char * id);

#ifdef __cplusplus
}
#endif

#endif // GHOTI_IO_GLOC_NUMBERS_H
