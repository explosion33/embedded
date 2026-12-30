#pragma once

#include <cstdint>
#include <string_view>

namespace lib {

// Stores the status of an operation. Either "OK" or an error value.
class [[nodiscard]] Status {
 public:
  // Enumerates the code or "type" of the status return.
  enum class StatusCode : uint8_t {
    kOk,
    kInvalidArgument,
    kUnimplemented,
    kInternal,
    kTimeout,
    kUnavailable,
  };

  constexpr Status(StatusCode code) : code_(code), error_(0x0) {}

  template <typename ErrorEnum>
  constexpr Status(StatusCode code, ErrorEnum error)
      : code_(code), error_(static_cast<uint8_t>(error)) {}

  // Returns true if this status is OK.
  constexpr bool IsOk() const { return code_ == StatusCode::kOk; }

  // Returns the error code for this status. OK status always returns 0x0.
  constexpr uint8_t Error() const { return error_; }

  // Returns the error code for this status. OK status always returns 0x0.
  template <typename ErrorEnum>
  constexpr ErrorEnum Error() const {
    return static_cast<ErrorEnum>(error_);
  }

  // Returns the status code for this status.
  constexpr StatusCode GetCode() const { return code_; }

  // Returns the string representation of the error code, e.g. "OK", "Invalid
  // Argument".
  constexpr std::string_view CodeString() const {
    switch (code_) {
      case StatusCode::kOk:
        return "OK";
      case StatusCode::kInvalidArgument:
        return "Invalid Argument";
      case StatusCode::kUnimplemented:
        return "Unimplemented";
      case StatusCode::kInternal:
        return "Internal Error";
      case StatusCode::kTimeout:
        return "Timeout";
      case StatusCode::kUnavailable:
        return "Unavailable";
    }
    __builtin_unreachable();
  }

 private:
  // The code for this status.
  const StatusCode code_;

  // Stores the error code.
  const uint8_t error_;
};

constexpr Status OkStatus() { return Status(Status::StatusCode::kOk); }

#define ErrorFunction(name)                             \
  template <typename ErrorEnum>                         \
  constexpr Status name##Error(ErrorEnum error = 0x0) { \
    return Status(Status::StatusCode::k##name, error);  \
  }                                                     \
  constexpr Status name##Error() { return Status(Status::StatusCode::k##name); }

ErrorFunction(InvalidArgument);
ErrorFunction(Unimplemented);
ErrorFunction(Internal);
ErrorFunction(Timeout);
ErrorFunction(Unavailable);

#undef ErrorFunction

}  // namespace lib