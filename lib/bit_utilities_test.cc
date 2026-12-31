
#include "lib/bit_utilities.h"

#include <climits>
#include <cstdint>
#include <sys/types.h>

#include "gtest/gtest.h"

namespace lib {
namespace {

TEST(BitUtilitiesTest, GenerateBit8) {
  EXPECT_EQ(GenerateBit<uint8_t>(0), 0b00000001);
  EXPECT_EQ(GenerateBit<uint8_t>(1), 0b00000010);
  EXPECT_EQ(GenerateBit<uint8_t>(2), 0b00000100);
  EXPECT_EQ(GenerateBit<uint8_t>(3), 0b00001000);
  EXPECT_EQ(GenerateBit<uint8_t>(4), 0b00010000);
  EXPECT_EQ(GenerateBit<uint8_t>(5), 0b00100000);
  EXPECT_EQ(GenerateBit<uint8_t>(6), 0b01000000);
  EXPECT_EQ(GenerateBit<uint8_t>(7), 0b10000000);

  EXPECT_EQ(GenerateBit<uint8_t>(8), 0);
  EXPECT_EQ(GenerateBit<uint8_t>(9), 0);
  EXPECT_EQ(GenerateBit<uint8_t>(100), 0);
}

TEST(BitUtilitiesTest, GenerateBitLimits) {
#define TEST_CASE(type)                                       \
  EXPECT_EQ(GenerateBit<type>(0), 1);                         \
  EXPECT_EQ(GenerateBit<type>(sizeof(type) * CHAR_BIT - 1),   \
            __uint128_t{1} << (sizeof(type) * CHAR_BIT - 1)); \
  EXPECT_EQ(GenerateBit<type>(sizeof(type) * CHAR_BIT), 0);

  TEST_CASE(uint8_t)
  TEST_CASE(uint16_t)
  TEST_CASE(uint32_t)
  TEST_CASE(uint64_t)
  TEST_CASE(__uint128_t)
#undef TEST_CASE
}

TEST(BitUtilitiesTest, GenerateBitMask8) {
  EXPECT_EQ(GenerateBitMask<uint8_t>(0), 0b00000000);
  EXPECT_EQ(GenerateBitMask<uint8_t>(1), 0b00000001);
  EXPECT_EQ(GenerateBitMask<uint8_t>(2), 0b00000011);
  EXPECT_EQ(GenerateBitMask<uint8_t>(3), 0b00000111);
  EXPECT_EQ(GenerateBitMask<uint8_t>(4), 0b00001111);
  EXPECT_EQ(GenerateBitMask<uint8_t>(5), 0b00011111);
  EXPECT_EQ(GenerateBitMask<uint8_t>(6), 0b00111111);
  EXPECT_EQ(GenerateBitMask<uint8_t>(7), 0b01111111);
  EXPECT_EQ(GenerateBitMask<uint8_t>(8), 0b11111111);
  EXPECT_EQ(GenerateBitMask<uint8_t>(9), 0b11111111);
}

}  // namespace
}  // namespace lib
