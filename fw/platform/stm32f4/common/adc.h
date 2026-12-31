#pragma once

#include <cstdint>
#include <optional>

#include "fw/os/mutex.h"
#include "fw/platform/common/adc_interface.h"
#include "fw/platform/common/pin_lock.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "lib/status.h"
#include "lib/statusor.h"

namespace fw::platform {

// Reads the voltage on a GPIO pin using one of the STM32F4 ADCs. Multiple pins
// can share an ADC, reads are serialized across all of them. Reads block on a
// mutex, so must come from a thread and not an ISR.
class Adc : public AdcInterface {
 public:
  enum class Error : uint8_t {
    kTimeout,
  };

  Adc(pins::Pin pin, pins::Adc adc);
  ~Adc();

  lib::StatusOr<float> Read() override;
  lib::StatusOr<float> GetVdda() override;
  lib::Status RefreshVdda() override;

 private:
  // Gets the cached VDDA, measuring it if there is none. `mutex_` must be held.
  static lib::StatusOr<float> GetVddaLocked();

  // Guards `vdda_` and the registers of every ADC, since they share a common
  // block.
  inline static os::Mutex mutex_;

  // The last measured VDDA in volts, if any.
  inline static std::optional<float> vdda_;

  // The pin this ADC object reads.
  const pins::Pin pin_;

  // The ADC peripheral for this pin.
  const pins::Adc adc_;

  // The input channel of the ADC this pin is wired to.
  const uint8_t channel_;

  // The pin lock for this ADC pin.
  PinLock<pins::Pin>::Lock lock_;
};

}  // namespace fw::platform
