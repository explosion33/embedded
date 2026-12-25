#include "fw/platform/stm32f4/common/reset_flags.h"

#include "stm32f4xx_ll_rcc.h"

namespace fw::platform {

bool ResetFlags::watchdog_active_ = false;

void ResetFlags::UpdateFlags() {
  static bool reset = false;
  if (reset) {
    return;
  }

  watchdog_active_ = LL_RCC_IsActiveFlag_IWDGRST() == 1;

  LL_RCC_ClearResetFlags();
  reset = true;
}

}  // namespace fw::platform