#pragma once

// Clock tree configuration for the STM32F4.

namespace fw::platform {

// How the board drives the high speed external (HSE) oscillator pins.

// STM32F4 High Speed External (HSE) clock modes.
enum class HseMode {
  // A physical crystal exists on OSC_IN and OSC_OUT that must be actively
  // driven.
  kCrystal,
  // An external clock signal driven into OSC_IN. OSC_OUT is unused.
  kBypass,
};

// Stats the HSE oscillator and switches the system clock to it. Returns true if
// succesfull, false if otherwise. An unsucsfull start leaves the system clock
// in HSI mode.
[[nodiscard]] bool UseHseAsSystemClock(HseMode mode);

}  // namespace fw::platform
