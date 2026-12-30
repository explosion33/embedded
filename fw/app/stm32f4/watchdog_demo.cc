#include <chrono>
#include <cstdio>

#include "fw/boards/nucleo_f446re/board.h"
#include "fw/log/check.h"
#include "fw/log/log.h"
#include "fw/os/main.h"
#include "fw/os/time.h"
#include "fw/platform/stm32f4/common/reset_flags.h"
#include "fw/platform/stm32f4/common/watchdog.h"
#include "lib/status.h"

namespace {
using fw::platform::ResetFlags;
using fw::platform::Watchdog;

constexpr size_t kTimeoutMs = 1000;
}  // namespace

void fw::os::AppMain() {
  if (ResetFlags::Get(platform::ResetFlags::Flag::Watchdog)) {
    LOG_BLOCKING("Reset From Watchdog.\r\n");
  }

  Watchdog::Start(std::chrono::milliseconds(kTimeoutMs));

  fw::os::Delay(kTimeoutMs / 2);
  LOG_INFO_BLOCKING("Kick 1 @%dms", fw::os::Millis());
  Watchdog::Get().Kick();
  fw::os::Delay(kTimeoutMs / 2);
  LOG_INFO_BLOCKING("Kick 2 @%dms", fw::os::Millis());
  Watchdog::Get().Kick();

  // A failed check halts CPU execution. Watchdog should wake it back up.
  CHECK_OK(lib::InternalError()) << "Test Message";
}
