#pragma once

#include <chrono>
#include <optional>

#include "fw/log/check.h"
#include "fw/platform/common/watchdog_interface.h"
namespace fw::platform {

// Driver for the STM32F4 independant watchdog.
class Watchdog : public WatchdogInterface {
 public:
  template <typename Rep, typename Period>

  // Starts the watchdog with the provided timeout. Must only call once.
  static void Start(std::chrono::duration<Rep, Period> timeout) {
    CHECK(!constructed_);
    Create(timeout);
  }

  // Get a reference to the watchdog (must be started).
  static Watchdog& Get() {
    CHECK(constructed_);
    return Create(std::chrono::nanoseconds(0));
  }

  void Kick() override;

 private:
  Watchdog(std::chrono::nanoseconds timeout);
  ~Watchdog() = default;

  // Constructs a single static watchdog and notes the constructed status.
  static Watchdog& Create(std::chrono::nanoseconds timeout) {
    constructed_ = true;
    static Watchdog wd(timeout);
    return wd;
  }

  inline static bool constructed_ = false;
};

}  // namespace fw::platform