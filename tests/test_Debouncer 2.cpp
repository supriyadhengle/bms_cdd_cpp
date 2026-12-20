/**
 * @file    test_Debouncer.cpp
 * @brief   Unit tests for the Debouncer template.
 */
#include <gtest/gtest.h>

#include "bms/Debouncer.hpp"

TEST(Debouncer, StartsInactive) {
    const bms::Debouncer<3> d;
    EXPECT_FALSE(d.isActive());
}

TEST(Debouncer, SetsAfterNConsecutiveSamples) {
    bms::Debouncer<3> d;
    EXPECT_FALSE(d.update(true));
    EXPECT_FALSE(d.update(true));
    EXPECT_TRUE(d.update(true));
}

TEST(Debouncer, InterruptedSequenceDoesNotSet) {
    bms::Debouncer<3> d;
    d.update(true);
    d.update(true);
    d.update(false);  // glitch resets the count
    EXPECT_FALSE(d.update(true));
}

TEST(Debouncer, ClearsAfterNGoodSamples) {
    bms::Debouncer<2> d;
    d.update(true);
    ASSERT_TRUE(d.update(true));
    EXPECT_TRUE(d.update(false));
    EXPECT_FALSE(d.update(false));
}

TEST(Debouncer, ResetClearsState) {
    bms::Debouncer<1> d;
    ASSERT_TRUE(d.update(true));
    d.reset();
    EXPECT_FALSE(d.isActive());
}
