#pragma once

namespace fw::platform {

// Interface for a Watchdog peripheral.
class WatchdogInterface {
 public:
  // Kicks the watchdoog, restarting its count.
  virtual void Kick() = 0;
};
}  // namespace fw::platform