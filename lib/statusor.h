#pragma once

#include <optional>

#include "lib/status.h"

namespace lib {

// Stores eitther a Status or a returned Type.
template <typename T>
class [[nodiscard]] StatusOr {
 public:
  template <typename U = T>
  StatusOr(U&& value) : status_(OkStatus()), value_(std::move(value)) {}
  StatusOr(const Status& status) : status_(std::move(status)) {}
  StatusOr(Status&& status) : status_(std::move(status)) {}

  // Returns true if the status is ok, and a value exists.
  bool IsOk() const { return status_.IsOk(); }

  // Gets the stored value. `IsOk` must be true.
  T GetValue() const { return value_.value(); }

  // Gets the stored status.
  Status GetStatus() const { return status_; }

 private:
  // The stored status.
  Status status_;

  // The stored value if any.
  std::optional<T> value_;
};

}  // namespace lib