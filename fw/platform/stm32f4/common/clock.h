#pragma once

// Clock tree configuration for the STM32F4.

#include <cstdint>
#include <optional>
#include <utility>

namespace fw::platform {

// The oscillator the clock tree is driven from.
enum class Oscillator {
  // The internal 16MHz RC oscillator.
  kHsi,
  // A physical crystal exists on OSC_IN and OSC_OUT that must be actively
  // driven.
  kHseCrystal,
  // An external clock signal driven into OSC_IN. OSC_OUT is unused.
  kHseBypass,
};

// The P divider for the PLL.
enum class PllP : uint8_t {
  k2 = 2,
  k4 = 4,
  k6 = 6,
  k8 = 8,
};

// The AHB Divider from SYSCLK to HCLK.
enum class AhbDiv : uint16_t {
  k1 = 1,
  k2 = 2,
  k4 = 4,
  k8 = 8,
  k16 = 16,
  k64 = 64,
  k128 = 128,
  k256 = 256,
  k512 = 512,
};

// Division from HCLK down to an APB peripheral clock.
enum class ApbDiv : uint8_t {
  k1 = 1,
  k2 = 2,
  k4 = 4,
  k8 = 8,
  k16 = 16,
};

// The possible voltage scales for the voltage regulator.
enum class VoltageScale : uint8_t {
  k1,
  k2,
  k3,
};

// The configuration for the STM32F4 PLL.
struct PllConfig {
  // Input division. f_oscillator / m must be 1MHz - 2MHz, 2MHz limits jitter.
  uint8_t m;
  // VCO multiplication. The VCO must run at 100MHz - 432MHz.
  uint16_t n;
  // SYSCLK = f_vco / p.
  PllP p;
  // USB / SDIO / RNG clock = f_vco / q. Those peripherals need this to be
  // 48MHz, which is not enforced here.
  uint8_t q;
};

// The STM32F4 Clock Tree Config. Default construction matches chip defaults.
struct ClockConfig {
  Oscillator oscillator = Oscillator::kHsi;
  std::optional<PllConfig> pll = std::nullopt;
  AhbDiv ahb = AhbDiv::k1;
  ApbDiv apb1 = ApbDiv::k1;
  ApbDiv apb2 = ApbDiv::k1;
  VoltageScale scale = VoltageScale::k1;
};

// Defines the STM32F4 clock frequencies at each stage in the clock tree, in Hz.
struct ClockFrequencies {
  size_t oscillator;
  size_t vco_in;
  size_t vco_out;
  size_t pll_out;
  size_t pll_48;
  size_t hclk;
  size_t apb1;
  size_t apb2;
};

// Gets the frequency at each step of the clock tree for the provided config.
constexpr ClockFrequencies GetClockFrequencies(const ClockConfig& config) {
  ClockFrequencies out;
  out.oscillator =
      config.oscillator == Oscillator::kHsi ? 16'000'000 : HSE_VALUE;

  // With the PLL disabled, all frequencies default to the oscilator frequency.
  // Except for the 48Mhz domain which is 0Mhz.
  out.vco_in = out.oscillator;
  out.vco_out = out.oscillator;
  out.pll_out = out.oscillator;
  out.pll_48 = 0;

  if (config.pll.has_value()) {
    const PllConfig& pll = config.pll.value();
    out.vco_in = out.oscillator / pll.m;
    out.vco_out = out.oscillator * pll.n / pll.m;
    out.pll_out = out.vco_out / std::to_underlying(pll.p);
    out.pll_48 = out.vco_out / pll.q;
  }

  out.hclk = out.pll_out / std::to_underlying(config.ahb);
  out.apb1 = out.hclk / std::to_underlying(config.apb1);
  out.apb2 = out.hclk / std::to_underlying(config.apb2);

  return out;
}

// Configures the clocks for the STM32F4. Returns false if the oscillator or the
// PLL does not start in time, in which case the clock configuration defaults to
// its POR state. See STM32F446RE 6.2 Reference guide for full clock tree:
// https://www.st.com/resource/en/reference_manual/rm0390-stm32f446xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
// Simplified clock tree diagram for configurable components:
// [HSI / HSE] -> /M -> *N (VCO)
//                        -> /P (SYSCLK) -> /AHB (HCLK) -> (CPU, DMA, Mem)
//                        -> /Q (48MHZ)          -> /APB1 (APB1 Peripherals)
//                                               -> /APB2 (APB2 Peripherals)
// Function does not validate resulting clock frequencies. These must be checked
// against the data sheet.
// TODO: Add per-target validation for all frequencies, and voltage scales.
[[nodiscard]] bool ConfigureClocks(const ClockConfig& valid_config);

}  // namespace fw::platform
