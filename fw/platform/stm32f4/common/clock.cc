#include "fw/platform/stm32f4/common/clock.h"

#include <cstdint>

#include "stm32f4xx.h"
#include "stm32f4xx_ll_rcc.h"

namespace fw::platform {

namespace {
// Flash can be read with zero wait states up to 30MHz (2.7V - 3.6V supply) on
// both the F411 and F446. Running SYSCLK faster than this requires raising the
// flash latency first.
constexpr uint32_t kMaxZeroWaitStateHz = 30'000'000;
static_assert(HSE_VALUE <= kMaxZeroWaitStateHz,
              "HSE_VALUE is too fast to use directly as SYSCLK");

// How many times to poll the ready flag before timing out.
constexpr uint32_t kReadyPolls = 1'000'000;

// Busy waits for the provided predicated to become true. Returns false if not.
// This uses a busy wait since this code sets up the timebase.
template <typename Predicate>
bool WaitFor(Predicate ready) {
  for (uint32_t i = 0; i < kReadyPolls; ++i) {
    if (ready()) {
      return true;
    }
  }
  return false;
}
}  // namespace

bool UseHseAsSystemClock(HseMode mode) {
  if (LL_RCC_GetSysClkSource() == LL_RCC_SYS_CLKSOURCE_STATUS_HSE) {
    return true;
  }

  // The bypass bit may only be changed while the HSE is off.
  LL_RCC_HSE_Disable();
  if (mode == HseMode::kBypass) {
    LL_RCC_HSE_EnableBypass();
  } else {
    LL_RCC_HSE_DisableBypass();
  }

  LL_RCC_HSE_Enable();
  if (!WaitFor([] { return LL_RCC_HSE_IsReady() != 0; })) {
    LL_RCC_HSE_Disable();
    return false;
  }

  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSE);
  if (!WaitFor([] {
        return LL_RCC_GetSysClkSource() == LL_RCC_SYS_CLKSOURCE_STATUS_HSE;
      })) {
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
    LL_RCC_HSE_Disable();
    return false;
  }

  // Recomputes SystemCoreClock from the RCC registers and HSE_VALUE. FreeRTOS
  // reads this for its tick when the scheduler starts.
  SystemCoreClockUpdate();
  return true;
}

}  // namespace fw::platform
