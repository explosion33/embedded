#pragma once

#include <cstdint>
namespace lib {

// Stores the status of an operation. Either "OK" or an error value.
class Status {
 public:
  Status() : ok_(true), code_(0x0) {}

  template <typename ErrorEnum>
  Status(ErrorEnum error) : ok_(false), code_(static_cast<uint8_t>(error)) {}

  // Returns true if this status is OK.
  bool IsOk() const { return ok_; }

  // Returns the error code for this status. OK status always returns 0x0.
  uint8_t Code() const { return code_; }

  // Returns the error code for this status. OK status always returns 0x0.
  template <typename ErrorEnum>
  ErrorEnum Code() const {
    return static_cast<ErrorEnum>(code_);
  }

 private:
  // True if the status is ok.
  const bool ok_;

  // Stores the error code.
  const uint8_t code_;
};

// Creates an Ok `Status` return type.
inline Status OkStatus() { return Status(); }

}  // namespace lib