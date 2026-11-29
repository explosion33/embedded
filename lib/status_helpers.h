#pragma once

#include "lib/status.h"
#include "lib/statusor.h"

namespace lib {

namespace internal {
#define CONCAT_IMPL(a, b) a##b
#define CONCAT(a, b) CONCAT_IMPL(a, b)
}  // namespace internal

#define RETURN_IF_ERROR(expr)                            \
  do {                                                   \
    if (auto _err = (expr); !_err.IsOk()) [[unlikely]] { \
      return _err;                                       \
    }                                                    \
  } while (false)

#define ASSIGN_OR_RETURN(variable, expr)              \
  const StatusOr CONCAT(_expr, __LINE__) = expr;      \
  if (!CONCAT(_expr, __LINE__).IsOk()) [[unlikely]] { \
    return CONCAT(_expr, __LINE__).GetStatus();       \
  }                                                   \
  variable = std::move(CONCAT(_expr, __LINE__).GetValue());

}  // namespace lib