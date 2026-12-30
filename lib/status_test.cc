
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

  Status status(Status::StatusCode::kInternal, Error::kError2);
  EXPECT_FALSE(status.IsOk());
  EXPECT_EQ(status.Error(), std::to_underlying(Error::kError2));
  EXPECT_EQ(status.Error<Error>(), Error::kError2);
}

TEST(StatusTest, CodeCreationFunctions) {
  {
    constexpr Status kError = InvalidArgumentError(0x1);
    EXPECT_FALSE(kError.IsOk());
    EXPECT_EQ(kError.Error(), 0x1);
    EXPECT_EQ(kError.GetCode(), Status::StatusCode::kInvalidArgument);
    EXPECT_EQ(kError.CodeString(), "Invalid Argument");
  }

  {
    constexpr Status kError = UnavailableError();
    EXPECT_FALSE(kError.IsOk());
    EXPECT_EQ(kError.Error(), 0x0);
    EXPECT_EQ(kError.GetCode(), Status::StatusCode::kUnavailable);
    EXPECT_EQ(kError.CodeString(), "Unavailable");
  }
}

}  // namespace
}  // namespace lib
