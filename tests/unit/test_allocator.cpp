/**
 * @file
 *
 * The default allocator.
 *
 * Copyright 2026 by Corey Pennycuff
 */

#include <gtest/gtest.h>

#include <ghoti.io/locale/locale.h>

#include <ghoti.io/cutil/allocator.h>

TEST(Allocator, DefaultIsCutilsDefault) {
  ASSERT_NE(gloc_allocator_default(), nullptr);
  EXPECT_EQ(gloc_allocator_default(), gcu_allocator_default());
}

int main(int argc, char ** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
