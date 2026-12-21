/**
 * @file
 *
 * Every lookup, driven with an arbitrary key.
 *
 * Copyright 2026 by Corey Pennycuff
 */
//
// The first byte picks a table; the rest, up to its first zero byte, is the
// key, which is also offered to the numbering system and calendar lookups.
// Each lookup is held to a linear scan of the same data, so a binary search
// that misses or misfinds is a failure and not merely a survival. A failed
// check aborts, which libFuzzer reports as a crash with the input.

#include <ghoti.io/locale/locale.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size) {
  const unsigned selector = size > 0 ? data[0] : 0u;
  const std::string key(reinterpret_cast<const char *>(data) + (size > 0),
      size > 0 ? size - 1 : 0);
  const auto table =
      static_cast<GLOC_Table>(selector % (GLOC_TABLE_COUNT + 1));

  const char * expected = nullptr;
  const char * k = nullptr;
  const char * v = nullptr;
  for (size_t i = 0; gloc_table_at(table, i, &k, &v); i++) {
    if (std::strcmp(k, key.c_str()) == 0) {
      expected = v;
    }
  }
  if (gloc_table_find(table, key.c_str()) != expected) {
    std::abort();
  }

  const GLOC_NumberingSystem * system = nullptr;
  for (size_t i = 0; i < gloc_numbering_system_count(); i++) {
    if (std::strcmp(gloc_numbering_system_at(i)->id, key.c_str()) == 0) {
      system = gloc_numbering_system_at(i);
    }
  }
  if (gloc_numbering_system_find(key.c_str()) != system) {
    std::abort();
  }
  const GLOC_NumberData * numbers = gloc_root_number_data(key.c_str());
  if ((numbers != nullptr) != (system != nullptr && system->rules == nullptr)) {
    std::abort();
  }
  if ((gloc_root_date_data(key.c_str()) != nullptr) !=
      (std::strcmp(key.c_str(), "gregorian") == 0)) {
    std::abort();
  }
  gloc_root_list_patterns(static_cast<GLOC_ListType>(selector & 7),
      static_cast<GLOC_ListStyle>(selector >> 5));
  return 0;
}
