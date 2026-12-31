#pragma once

#include <array>
#include <cstddef>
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
  lib::StatusOr<float> GetVdda() override { return GetSharedVdda(); }
  lib::Status RefreshVdda() override { return RefreshSharedVdda(); }

  // The same as `GetVdda` and `RefreshVdda`, for use without an Adc object. The
  // whole chip shares one VDDA, so these share the same cached value.
  static lib::StatusOr<float> GetSharedVdda();
  static lib::Status RefreshSharedVdda();

 private:
  // Gets the cached VDDA, measuring it if there is none. `mutex_` must be held.
  static lib::StatusOr<float> GetVddaLocked();

  // Measures and caches VDDA. `mutex_` must be held.
  static lib::Status RefreshVddaLocked();

  // Gets the number of Adc objects using `adc`. `mutex_` must be held.
  static size_t& GetUsage(pins::Adc adc) {
    return adc_usage_[magic_enum::enum_index(adc).value()];
  }

  // Guards `vdda_`, `adc_usage_` and the registers of every ADC, since they
  // share a common block.
  inline static os::Mutex mutex_;

  // The last measured VDDA in volts, if any.
  inline static std::optional<float> vdda_;

  // The pin this ADC object reads.
  const pins::Pin pin_;

  // The ADC peripheral for this pin.
  const pins::Adc adc_;

  // The input channel of the ADC this pin is wired to.
  uint8_t channel_;

  // The pin lock for this ADC pin.
  PinLock<pins::Pin>::Lock lock_;

  // Tracks the usage of each ADC across pins. Used to shutdown unused ADCs.
  inline static std::array<size_t, magic_enum::enum_count<pins::Adc>()>
      adc_usage_{};
};

}  // namespace fw::platform
