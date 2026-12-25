#include "fw/platform/stm32f4/common/watchdog.h"

#include <chrono>

#include "fw/log/log.h"
#include "fw/os/time.h"
#include "stm32f4xx_ll_iwdg.h"
#include "stm32f4xx_ll_rcc.h"

namespace fw::platform {

namespace {
constexpr size_t kWdgClockHz = 32'000;
constexpr size_t kWdgMaxCount = IWDG_RLR_RL_Msk >> IWDG_RLR_RL_Pos;
constexpr size_t kNsPerSecond = 1e+9;

constexpr size_t kTimeoutMillis = 100;

// Waits for the predicate to return true, or times out. Returns true if
// succesfull.
template <typename Predicate>
bool WaitFor(Predicate ready) {
  const size_t start = fw::os::Millis();
  while (fw::os::Millis() - start < kTimeoutMillis) {
    if (ready()) {
      return true;
    }
  }
  return false;
}
}  // namespace

Watchdog::Watchdog(std::chrono::nanoseconds timeout) {
  const uint64_t ticks = (static_cast<uint64_t>(timeout.count()) * kWdgClockHz +
                          kNsPerSecond - 1) /
                         kNsPerSecond;
  CHECK(ticks >= 1);
  CHECK(ticks <= kWdgMaxCount * 256);

  const size_t min_prescale = (ticks + kWdgMaxCount - 1) / kWdgMaxCount;

  uint32_t prescale;
  uint32_t prescale_ll;
  if (min_prescale > 128) {
    prescale = 256;
    prescale_ll = LL_IWDG_PRESCALER_256;
  } else if (min_prescale > 64) {
    prescale = 128;
    prescale_ll = LL_IWDG_PRESCALER_128;
  } else if (min_prescale > 32) {
    prescale = 64;
    prescale_ll = LL_IWDG_PRESCALER_64;
  } else if (min_prescale > 16) {
    prescale = 32;
    prescale_ll = LL_IWDG_PRESCALER_32;
  } else if (min_prescale > 8) {
    prescale = 16;
    prescale_ll = LL_IWDG_PRESCALER_16;
  } else if (min_prescale > 4) {
    prescale = 8;
    prescale_ll = LL_IWDG_PRESCALER_8;
  } else {
    prescale = 4;
    prescale_ll = LL_IWDG_PRESCALER_4;
  }

  const size_t reload = (ticks + prescale - 1) / prescale - 1;

  LL_RCC_LSI_Enable();
  CHECK(WaitFor(LL_RCC_LSI_IsReady));

  LL_IWDG_Enable(IWDG);
  LL_IWDG_EnableWriteAccess(IWDG);
  LL_IWDG_SetPrescaler(IWDG, prescale_ll);
  LL_IWDG_SetReloadCounter(IWDG, reload);
  LL_IWDG_DisableWriteAccess(IWDG);

  CHECK(WaitFor([]() { return LL_IWDG_IsReady(IWDG); }));
  Kick();
}

void Watchdog::Kick() { LL_IWDG_ReloadCounter(IWDG); }

}  // namespace fw::platform