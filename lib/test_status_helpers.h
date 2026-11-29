#pragma once

#include "lib/status.h"
#include "lib/statusor.h"

namespace lib {

namespace internal {
#define CONCAT_IMPL(a, b) a##b
#define CONCAT(a, b) CONCAT_IMPL(a, b)
}  // namespace internal

#define EXPECT_OK(expr) EXPECT_TRUE((expr).IsOk())

#define EXPECT_NOT_OK(expr) EXPECT_FALSE((expr).IsOk())

#define ASSERT_OK(expr) ASSERT_TRUE((expr).IsOk());

#define ASSERT_OK_AND_ASSIGN(variable, expr)   \
  lib::StatusOr CONCAT(_res, __LINE__) = expr; \
  ASSERT_TRUE(CONCAT(_res, __LINE__).IsOk());  \
  variable = std::move(CONCAT(_res, __LINE__).GetValue());

#define ASSERT_OK_AND_HOLDS(expr, result)                          \
  ASSERT_OK_AND_ASSIGN(const auto CONCAT(_value, __LINE__), expr); \
  ASSERT_EQ(CONCAT(_value, __LINE__), result);

}  // namespace lib