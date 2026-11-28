#pragma once

#include "lib/status.h"
#include "lib/statusor.h"

namespace lib {

#define RETURN_IF_ERROR(expr)                            \
  do {                                                   \
    if (auto _err = (expr); !_err.IsOk()) [[unlikely]] { \
      return _err;                                       \
    }                                                    \
  } while (false)

#define ASSIGN_OR_RETURN(variable, expr)    \
  const StatusOr _expr__LINE__ = expr;      \
  if (!_expr__LINE__.IsOk()) [[unlikely]] { \
    return _expr__LINE__.GetStatus();       \
  }                                         \
  variable = std::move(_expr__LINE__.GetValue());

}  // namespace lib