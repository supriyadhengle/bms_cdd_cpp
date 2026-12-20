/**
 * @file    test_Types.cpp
 * @brief   Unit tests for the strong types in bms/Types.hpp.
 */
#include <gtest/gtest.h>

#include <type_traits>

#include "bms/Types.hpp"

using bms::CellVoltage;

TEST(CellVoltage, DefaultIsZero) {
    const CellVoltage v;
    EXPECT_EQ(v.mv(), 0);
}

TEST(CellVoltage, StoresMillivolts) {
    const CellVoltage v{3300};
    EXPECT_EQ(v.mv(), 3300);
}

TEST(CellVoltage, ComparesByValue) {
    EXPECT_TRUE(CellVoltage{3300} == CellVoltage{3300});
    EXPECT_TRUE(CellVoltage{3300} != CellVoltage{3301});
    EXPECT_TRUE(CellVoltage{3000} < CellVoltage{3300});
    EXPECT_TRUE(CellVoltage{4200} > CellVoltage{3300});
}

TEST(CellVoltage, CannotBeCreatedImplicitlyFromInt) {
    // The constructor is explicit, so "CellVoltage v = 3300;" does not compile.
    EXPECT_FALSE((std::is_convertible_v<int, CellVoltage>));
}
