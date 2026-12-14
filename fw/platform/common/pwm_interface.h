#pragma once

#include <cstdint>
namespace fw::platform {

// The interface for driving a PWM signal on a MCU.
class PwmInterface {
 public:
  // Sets the PWM frequency in hz,
  virtual void SetFrequency(uint32_t hz) = 0;

  // Sets the PWM duty cycle as a percentage. Clamps to [0,100].
  virtual void SetDutyCycle(float duty_cycle) = 0;
};
}  // namespace fw::platform