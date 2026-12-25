#pragma once

#include "fw/platform/stm32f4/common/clock.h"
namespace fw::platform {

namespace internal {
// Function definition with no body which triggers a compiler error with the
// provided message.
void ClockConfigError(const char* msg);

}  // namespace internal

// Compile time validates the provided clock config against the STM32F446
// limits.
consteval bool ValidateClockConfig(const ClockConfig& config) {
#define CCHECK(expr)                   \
  if (!(expr)) {                       \
    internal::ClockConfigError(#expr); \
  }

#define BETWEEN(expr, low, high)                                             \
  if (auto res = (expr); res < low || res > high) {                          \
    internal::ClockConfigError("expected: " #low " <= " #expr " <= " #high); \
  }

  if (config.pll.has_value()) {
    const PllConfig& pll = config.pll.value();
    // M, N, and Q are free-running uints, their ranges are defined in 6.3.2 of
    // the STM32F446xx reference manual. These ranges are consinstent across
    // STM32F4 variants.
    // https://www.st.com/resource/en/reference_manual/rm0390-stm32f446xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
    // P is guaranteed to be in range by its enum definition.
    CCHECK(pll.m >= 2);
    CCHECK(pll.m <= 63);
    CCHECK(pll.n >= 50);
    CCHECK(pll.n <= 432);
    CCHECK(pll.q >= 2);
    CCHECK(pll.q <= 15);
  }

  // STM322F446 datasheet 6.3.11 defines the minimum and maximum frequencies for
  // each pll stage. https://www.st.com/resource/en/datasheet/stm32f446mc.pdfs
  const ClockFrequencies frequencies = GetClockFrequencies(config);
  BETWEEN(frequencies.vco_in, 950'000, 2'100'000);
  BETWEEN(frequencies.vco_out, 100000000, 432'000'000);
  BETWEEN(frequencies.pll_out, 12'500'000, 180'000'000);
  if (frequencies.pll_48 != 0) {
    CCHECK(frequencies.pll_48 == 48'000'000);
  }

  // STM32F446 datasheet 6.3.1 defines both the maximul hclk based on the power
  // scale. As well as the maximul clock for each peripheral bus.
  // https://www.st.com/resource/en/datasheet/stm32f446mc.pdf
  size_t max_h_clk;
  switch (config.scale) {
    case VoltageScale::k3:
      max_h_clk = 120'000'000;
      break;
    case VoltageScale::k2:
      max_h_clk = 144'000'000;
      break;
    case VoltageScale::k1:
      max_h_clk = 168'000'000;
      break;
  }

  CCHECK(frequencies.hclk <= max_h_clk);
  CCHECK(frequencies.apb1 <= 42'000'000);
  CCHECK(frequencies.apb2 <= 84'000'000);

#undef CCHECK
#undef BETWEEN
  return true;
}

}  // namespace fw::platform