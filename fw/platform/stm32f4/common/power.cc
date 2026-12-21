#include "fw/platform/stm32f4/common/power.h"

#include "stm32f4xx.h"
#include "stm32f4xx_ll_system.h"

namespace fw::platform {

void KeepDebugInSleep() {
  if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0) {
    LL_DBGMCU_EnableDBGSleepMode();
  }
}

}  // namespace fw::platform
