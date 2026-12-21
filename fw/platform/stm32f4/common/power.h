#pragma once

// Low power mode support for the STM32F4.

namespace fw::platform {

// Detects a debug probe, and enables debug sleep allowing the debugger to stay
// attatched.
void KeepDebugInSleep();

}  // namespace fw::platform
