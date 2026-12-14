#pragma once

#include "fw/platform/common/pin_lock.h"
#include "fw/platform/common/pwm_interface.h"
#include "fw/platform/stm32f4/common/pin_map.h"

namespace fw::platform {

// Drives a hardware PWM signal on a GPIO pin using timer compares.
class Pwm : public PwmInterface {
 public:
  explicit Pwm(pins::Pin pin, pins::Timer timer);
  ~Pwm();

  void SetFrequency(uint32_t hz) override;
  void SetDutyCycle(float duty_cycle) override;

 private:
  // The pin this PWM object sits on.
  pins::Pin pin_;

  // The timer peripheral for this pin.
  pins::Timer timer_;

  // The pin lock for this PWM pin.
  PinLock<pins::Pin>::Lock lock_;

  // The current reload counter value.
  uint32_t reload_ = 0;

  // The current duty cycle.
  float duty_cycle_ = 0;
};
}  // namespace fw::platform