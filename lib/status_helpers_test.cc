
#include "lib/status_helpers.h"

#include <cstdint>
#include <utility>
#include <sys/types.h>

#include "gtest/gtest.h"
#include "lib/status.h"
#include "lib/statusor.h"

namespace lib {
namespace {

TEST(StatusHelpersTest, ReturnIfError) {
  const StatusOr<uint8_t> ok_result = []() -> StatusOr<uint8_t> {
    RETURN_IF_ERROR(OkStatus());
    RETURN_IF_ERROR(OkStatus());
    return 0x1;
  }();

  const StatusOr<uint8_t> error_result = []() -> StatusOr<uint8_t> {
    RETURN_IF_ERROR(InternalError(0x1));
    RETURN_IF_ERROR(InternalError(0x2));
    return 0x1;
  }();

  EXPECT_TRUE(ok_result.IsOk());
  EXPECT_EQ(ok_result.GetValue(), 0x1);
  EXPECT_FALSE(error_result.IsOk());
  EXPECT_EQ(error_result.GetStatus().Error(), 0x1);
}

TEST(StatusHelpersTest, AssignOrReturn) {
  const auto func = [](bool error) -> StatusOr<bool> {
    if (error) {
      return UnimplementedError();
    }
    return true;
  };

  EXPECT_TRUE([func]() -> StatusOr<bool> {
    ASSIGN_OR_RETURN(const bool res, func(false));
    EXPECT_TRUE(res);
    return true;
  }()
                              .IsOk());

  EXPECT_FALSE([func]() -> StatusOr<bool> {
    ASSIGN_OR_RETURN(const bool res, func(true));
    ASSIGN_OR_RETURN(const bool res2, func(true));
    (void)res;
    (void)res2;
    return true;
  }()
                               .IsOk());
}

}  // namespace
}  // namespace lib
