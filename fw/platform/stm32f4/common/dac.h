#pragma once

#include <cstdint>

#include "fw/os/mutex.h"
#include "fw/platform/common/dac_interface.h"
#include "fw/platform/common/pin_lock.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "lib/status.h"
#include "lib/statusor.h"

namespace fw::platform {

// Drives a voltage on a GPIO pin using one of the STM32F4 DAC channels. Blocks
// on a mutex, so must be used from a thread and not an ISR.
class Dac : public DacInterface {
 public:
  // Whether the output is driven through the DAC's buffer.
  enum class OutputBuffer : uint8_t {
    // Can drive loads down to 5kOhm, but not to within 0.2V of 0V or VDDA.
    kEnabled,
    // Can drive the full range, but only into high impedance loads. The output
    // impedance is up to 15kOhm.
    kDisabled,
  };

  Dac(pins::Pin pin, pins::Dac dac,
      OutputBuffer buffer = OutputBuffer::kEnabled);
  ~Dac();

  lib::Status SetVoltage(float volts) override;
  lib::StatusOr<float> GetVdda() override;
  lib::Status RefreshVdda() override;

 private:
  // Guards the control register, which is shared by both channels of a DAC.
  inline static os::Mutex mutex_;

  // The pin this DAC object drives.
  const pins::Pin pin_;

  // The DAC peripheral for this pin.
  const pins::Dac dac_;

  // The output channel of the DAC this pin is wired to.
  uint8_t channel_;

  // The pin lock for this DAC pin.
  PinLock<pins::Pin>::Lock lock_;
};

}  // namespace fw::platform
