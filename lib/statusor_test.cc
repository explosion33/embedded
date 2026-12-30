
#include "lib/statusor.h"

#include <cstdint>

#include "gtest/gtest.h"
#include "lib/status.h"

namespace lib {
namespace {

TEST(StatusorTest, ConstructsWithValue) {
  StatusOr<uint8_t> result = []() { return 0x1; }();

  EXPECT_TRUE(result.IsOk());
  EXPECT_TRUE(result.GetStatus().IsOk());
  EXPECT_EQ(result.GetValue(), 0x1);
}

TEST(StatusorTest, ConstructsWithError) {
  StatusOr<uint8_t> result = []() { return InternalError(0x1); }();

  EXPECT_FALSE(result.IsOk());
  EXPECT_FALSE(result.GetStatus().IsOk());
  EXPECT_EQ(result.GetStatus().Error(), 0x1);
}

}  // namespace
}  // namespace lib
