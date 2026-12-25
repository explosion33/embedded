#include "fw/platform/stm32f4/common/watchdog.h"

#include <chrono>
#include <cstdio>

#include "fw/os/time.h"
#include "fw/testing/test.h"
#include "lib/test_status_helpers.h"

namespace {

using fw::platform::Watchdog;

constexpr size_t kTimeoutMs = 100;

TEST(WatchdogKick) {
  Watchdog::Start(std::chrono::milliseconds(kTimeoutMs));
  for (size_t i = 0; i < 10; i++) {
    fw::os::Delay(50);
    Watchdog::Get().Kick();
  }
}

}  // namespace
