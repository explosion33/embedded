
#include "lib/status.h"

#include <utility>

#include "gtest/gtest.h"

namespace lib {
namespace {

TEST(StatusTest, ConstructsOk) {
  Status status = OkStatus();
  EXPECT_TRUE(status.IsOk());
}

TEST(SatusTest, ConstructsError) {
  enum class Error : uint8_t {
    kError1,
    kError2,
  };

  Status status(Error::kError2);
  EXPECT_FALSE(status.IsOk());
  EXPECT_EQ(status.Code(), std::to_underlying(Error::kError2));
  EXPECT_EQ(status.Code<Error>(), Error::kError2);
}

}  // namespace
}  // namespace lib
