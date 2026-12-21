/**
 * @file
 *
 * Replays the fuzz corpus in an ordinary build, so that an input kept there is checked by every test run.
 *
 * Copyright 2026 by Corey Pennycuff
 */

#include <gtest/gtest.h>

#include <ghoti.io/locale/locale.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

#include "../fuzz/fuzz_lookup.cpp"

TEST(FuzzCorpus, Replays) {
  size_t inputs = 0;
  for (const auto & entry :
      std::filesystem::directory_iterator("tests/fuzz/corpus/lookup")) {
    std::ifstream in(entry.path(), std::ios::binary);
    const std::vector<uint8_t> bytes(
        (std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    LLVMFuzzerTestOneInput(bytes.data(), bytes.size());
    inputs++;
  }
  EXPECT_GT(inputs, 5u) << "the corpus was not found";
}

// Every table selector, with an empty key, a zero byte and bytes past ASCII.
TEST(FuzzCorpus, EverySelector) {
  for (unsigned s = 0; s < 256; s++) {
    const uint8_t bytes[] = {(uint8_t)s, 'e', 'n', 0, 0xff};
    LLVMFuzzerTestOneInput(bytes, 1);
    LLVMFuzzerTestOneInput(bytes, sizeof bytes);
  }
  LLVMFuzzerTestOneInput(nullptr, 0);
}

int main(int argc, char ** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
