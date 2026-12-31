#pragma once

#include "lib/status.h"
#include "lib/statusor.h"

namespace fw::platform {

// The interface for driving an analog voltage on a MCU.
class DacInterface {
 public:
  // Sets the output voltage, in volts. Clamps to [0, `GetVdda`].
  virtual lib::Status SetVoltage(float volts) = 0;

  // Gets the analog supply voltage in volts, which is the largest voltage
  // `SetVoltage` can drive. This is a cached value, see `RefreshVdda`. Chips
  // that cannot measure their supply should return its nominal voltage.
  virtual lib::StatusOr<float> GetVdda() = 0;

  // Measures the analog supply voltage, updating the value used by `SetVoltage`
  // and `GetVdda`. Does not adjust the current output, call `SetVoltage` again
  // to correct it. Blocking.
  virtual lib::Status RefreshVdda() = 0;
};
}  // namespace fw::platform
