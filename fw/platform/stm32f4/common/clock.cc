#include "fw/platform/stm32f4/common/clock.h"

#include <cstdint>
#include <utility>

#include "fw/log/check.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_pwr.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_system.h"

namespace fw::platform {

namespace {
// How many times to poll the ready flag before timing out.
constexpr uint32_t kReadyPolls = 1'000'000;

template <typename Predicate>
bool WaitFor(Predicate ready) {
  for (uint32_t i = 0; i < kReadyPolls; ++i) {
    if (ready()) {
      return true;
    }
  }
  return false;
}

// Gets the LL value for the provided AhbDiv.
constexpr uint32_t GetLLAhbDiv(AhbDiv div) {
  switch (div) {
    case AhbDiv::k1:
      return LL_RCC_SYSCLK_DIV_1;
    case AhbDiv::k2:
      return LL_RCC_SYSCLK_DIV_2;
    case AhbDiv::k4:
      return LL_RCC_SYSCLK_DIV_4;
    case AhbDiv::k8:
      return LL_RCC_SYSCLK_DIV_8;
    case AhbDiv::k16:
      return LL_RCC_SYSCLK_DIV_16;
    case AhbDiv::k64:
      return LL_RCC_SYSCLK_DIV_64;
    case AhbDiv::k128:
      return LL_RCC_SYSCLK_DIV_128;
    case AhbDiv::k256:
      return LL_RCC_SYSCLK_DIV_256;
    case AhbDiv::k512:
      return LL_RCC_SYSCLK_DIV_512;
  }
  __builtin_unreachable();
}

// Gets the APB1 Div LL value for the provided ApbDiv.
constexpr uint32_t GetLLApb1Div(ApbDiv div) {
  switch (div) {
    case ApbDiv::k1:
      return LL_RCC_APB1_DIV_1;
    case ApbDiv::k2:
      return LL_RCC_APB1_DIV_2;
    case ApbDiv::k4:
      return LL_RCC_APB1_DIV_4;
    case ApbDiv::k8:
      return LL_RCC_APB1_DIV_8;
    case ApbDiv::k16:
      return LL_RCC_APB1_DIV_16;
  }
  __builtin_unreachable();
}

// Gets the APB2 Div LL value for the provided ApbDiv.
constexpr uint32_t GetLLApb2Div(ApbDiv div) {
  switch (div) {
    case ApbDiv::k1:
      return LL_RCC_APB2_DIV_1;
    case ApbDiv::k2:
      return LL_RCC_APB2_DIV_2;
    case ApbDiv::k4:
      return LL_RCC_APB2_DIV_4;
    case ApbDiv::k8:
      return LL_RCC_APB2_DIV_8;
    case ApbDiv::k16:
      return LL_RCC_APB2_DIV_16;
  }
  __builtin_unreachable();
}

// Validates the PLL config.
constexpr void ValidatePllConfig(const PllConfig& config) {
  // M, N, and Q are free-running uints, their ranges are defined in 6.3.2 of
  // the STM32F446xx reference manual. These ranges are consinstent across
  // STM32F4 variants.
  // https://www.st.com/resource/en/reference_manual/rm0390-stm32f446xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
  CHECK(config.m >= 2);
  CHECK(config.m <= 63);
  CHECK(config.n >= 50);
  CHECK(config.n <= 432);
  CHECK(config.q >= 2);
  CHECK(config.q <= 15);
  // P is guaranteed to be in range by its enum definition.
}

constexpr uint32_t GetLLPllSource(Oscillator source) {
  switch (source) {
    case Oscillator::kHsi:
      return LL_RCC_PLLSOURCE_HSI;
    case Oscillator::kHseCrystal:
    case Oscillator::kHseBypass:
      return LL_RCC_PLLSOURCE_HSE;
  }
  __builtin_unreachable();
}

// Gets the LL encoding of the m div value.
constexpr uint32_t GetLLPllMDiv(const PllConfig& config) {
  // each LL_RCC_PLLM_DIV_<N> define is just
  // {uint32_t}N.
  return config.m;
}

// Gets the LL encoding of the p div value.
constexpr uint32_t GetLLPllPDiv(const PllConfig& config) {
  switch (config.p) {
    case PllP::k2:
      return LL_RCC_PLLP_DIV_2;
    case PllP::k4:
      return LL_RCC_PLLP_DIV_4;
    case PllP::k6:
      return LL_RCC_PLLP_DIV_6;
    case PllP::k8:
      return LL_RCC_PLLP_DIV_8;
  }
  __builtin_unreachable();
}

// Gets the LL encoding of the Q div value.
constexpr uint32_t GetLLQDiv(const PllConfig& config) {
  // LL_RCC_PLLQ_DIV_N defines N << 24.
  return config.q << 24;
}

// Gets the LL encoding of the voltage regulator scale.
constexpr uint32_t GetLLVoltageScale(const VoltageScale& scale) {
  switch (scale) {
    case VoltageScale::k1:
      return LL_PWR_REGU_VOLTAGE_SCALE1;
    case VoltageScale::k2:
      return LL_PWR_REGU_VOLTAGE_SCALE2;
    case VoltageScale::k3:
      return LL_PWR_REGU_VOLTAGE_SCALE3;
  }
  __builtin_unreachable();
}

// Static flag to signal if the clock tree has been configured.
static bool clocks_configured = false;

}  // namespace

bool ConfigureClocks(const ClockConfig& config) {
  CHECK(!clocks_configured);

  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
  LL_PWR_SetRegulVoltageScaling(GetLLVoltageScale(config.scale));

  // Start the HSE if it is the source, and wait for it to stabilize. The HSI
  // is already running out of reset.
  if (config.oscillator != Oscillator::kHsi) {
    if (config.oscillator == Oscillator::kHseBypass) {
      LL_RCC_HSE_EnableBypass();
    } else {
      LL_RCC_HSE_DisableBypass();
    }
    LL_RCC_HSE_Enable();
    if (!WaitFor([] { return LL_RCC_HSE_IsReady() != 0; })) {
      LL_RCC_HSE_Disable();
      return false;
    }
  }

  const uint64_t oscillator_hz =
      config.oscillator == Oscillator::kHsi ? 16'000'000 : HSE_VALUE;
  uint64_t sysclk_hz = oscillator_hz;

  if (config.pll.has_value()) {
    const PllConfig& pll = config.pll.value();
    ValidatePllConfig(pll);

    const auto source = GetLLPllSource(config.oscillator);
    const auto m = GetLLPllMDiv(pll);
    const auto n = pll.n;

    const uint64_t vco_hz = oscillator_hz * n / pll.m;
    sysclk_hz = vco_hz / static_cast<uint32_t>(pll.p);

    // Configure the SYSCLOCK and 48MHZ domains.
    // TODO: Configure Auxilillary domain.
    LL_RCC_PLL_ConfigDomain_SYS(source, m, n, GetLLPllPDiv(pll));
    LL_RCC_PLL_ConfigDomain_48M(source, m, n, GetLLQDiv(pll));

    LL_RCC_PLL_Enable();
    if (!WaitFor([] {
          return LL_RCC_PLL_IsReady() != 0 && LL_PWR_IsActiveFlag_VOS() != 0;
        })) {
      LL_RCC_PLL_Disable();
      LL_RCC_HSE_Disable();
      return false;
    }
  }

  // Each 30Mhz step of HCLK requires an additional wait state at 3.3V. See
  // section 3.4.1 of the STM32F446RE reference manual, this is consistent
  // across the STM32F4 family.
  // https://www.st.com/resource/en/reference_manual/rm0390-stm32f446xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
  constexpr size_t kStepHz = 30'000'000;
  const uint32_t hclk_hz = sysclk_hz / static_cast<uint32_t>(config.ahb);
  const uint32_t wait_states = (hclk_hz - 1) / kStepHz;
  LL_FLASH_SetLatency(wait_states);
  LL_FLASH_EnablePrefetch();
  LL_FLASH_EnableInstCache();
  LL_FLASH_EnableDataCache();

  // Configure periphal prescalers.
  LL_RCC_SetAHBPrescaler(GetLLAhbDiv(config.ahb));
  LL_RCC_SetAPB1Prescaler(GetLLApb1Div(config.apb1));
  LL_RCC_SetAPB2Prescaler(GetLLApb2Div(config.apb2));

  uint32_t source = LL_RCC_SYS_CLKSOURCE_HSI;
  uint32_t source_status = LL_RCC_SYS_CLKSOURCE_STATUS_HSI;
  if (config.pll.has_value()) {
    source = LL_RCC_SYS_CLKSOURCE_PLL;
    source_status = LL_RCC_SYS_CLKSOURCE_STATUS_PLL;
  } else if (config.oscillator != Oscillator::kHsi) {
    source = LL_RCC_SYS_CLKSOURCE_HSE;
    source_status = LL_RCC_SYS_CLKSOURCE_STATUS_HSE;
  }

  LL_RCC_SetSysClkSource(source);
  const bool switched = WaitFor(
      [source_status] { return LL_RCC_GetSysClkSource() == source_status; });
  if (!switched) {
    // If clock setup failed, switch to reset tree.
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
    LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
    LL_RCC_PLL_Disable();
    LL_RCC_HSE_Disable();
  }

  // Recomputes SystemCoreClock from the RCC registers and HSE_VALUE. FreeRTOS
  // reads this for its tick when the scheduler starts.
  SystemCoreClockUpdate();
  clocks_configured = switched;
  return switched;
}

}  // namespace fw::platform
