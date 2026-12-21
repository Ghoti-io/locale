/**
 * @file
 *
 * The version the library reports.
 *
 * Copyright 2026 by Corey Pennycuff
 */

#include <gtest/gtest.h>

#include <ghoti.io/locale/locale.h>

#include <string>

TEST(Version, LinkedLibraryMatchesTheHeaders) {
  EXPECT_STREQ(gloc_version_string(), GLOC_VERSION_STRING);
  EXPECT_EQ(gloc_version_number(), GLOC_VERSION_NUMBER);
}

TEST(Version, NumberPacksOneBytePerComponent) {
  EXPECT_EQ(GLOC_MAKE_VERSION(1, 2, 3), 0x010203u);
  EXPECT_EQ(gloc_version_number(),
      GLOC_MAKE_VERSION(GLOC_VERSION_MAJOR, GLOC_VERSION_MINOR,
          GLOC_VERSION_PATCH));
}

TEST(Version, StringBeginsWithTheNumericComponents) {
  const std::string numbers = std::to_string(GLOC_VERSION_MAJOR) + "." +
      std::to_string(GLOC_VERSION_MINOR) + "." +
      std::to_string(GLOC_VERSION_PATCH);
  EXPECT_EQ(std::string(gloc_version_string()).rfind(numbers, 0), 0u);
}

int main(int argc, char ** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
