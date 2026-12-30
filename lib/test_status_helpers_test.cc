
#include "lib/test_status_helpers.h"

#include <cstdint>
#include <utility>
#include <sys/types.h>

#include "gtest/gtest.h"
#include "lib/status.h"
#include "lib/statusor.h"

namespace lib {
namespace {

TEST(TestStatusHelpersTest, Expect) {
  EXPECT_OK(OkStatus()) << "Error Message";
  EXPECT_NOT_OK(TimeoutError()) << "Error Message";
}

TEST(TestStatusHelpersTest, Assert) {
  ASSERT_OK_AND_ASSIGN(const uint8_t val, StatusOr<uint8_t>(0x1));
  EXPECT_EQ(val, 0x1);

  ASSERT_OK_AND_HOLDS(StatusOr<uint8_t>(0x2), 0x2);
  ASSERT_OK_AND_HOLDS(StatusOr<uint8_t>(0x2), 0x2);
}

}  // namespace
}  // namespace lib
