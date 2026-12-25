#pragma once

#include <cstddef>
namespace fw::platform {

// Manages access to the STM32F4's reset flags.
class ResetFlags {
 public:
  // Enumeration over all existing reset flags.
  // TODO: Expand the supported flags.
  enum class Flag {
    Watchdog,
  };
  static constexpr size_t kNumFlags = 1;

  // Gets the boot state of the flag.
  static bool Get(Flag flag) {
    UpdateFlags();
    switch (flag) {
      case Flag::Watchdog:
        return watchdog_active_;
    }
    __builtin_unreachable();
  }

 private:
  // Grabs the boot state of all flags, storing in member variables. Resets the
  // flags register.
  static void UpdateFlags();

  static bool watchdog_active_;
};

}  // namespace fw::platform