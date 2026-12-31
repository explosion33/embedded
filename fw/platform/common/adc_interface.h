#pragma once

#include "lib/status.h"
#include "lib/statusor.h"

namespace fw::platform {

// The interface for reading an analog voltage on a MCU.
class AdcInterface {
 public:
  // Reads the voltage at the input, in volts. Blocking.
  virtual lib::StatusOr<float> Read() = 0;

  // Gets the analog supply voltage in volts, which is the largest voltage
  // `Read` can return. This is a cached value, see `RefreshVdda`. Chips that
  // cannot measure their supply should return its nominal voltage.
  virtual lib::StatusOr<float> GetVdda() = 0;

  // Measures the analog supply voltage, updating the value used by `Read` and
  // `GetVdda`. Call this when the supply may have changed. Blocking.
  virtual lib::Status RefreshVdda() = 0;
};
}  // namespace fw::platform
