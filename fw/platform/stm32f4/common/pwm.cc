#include "fw/platform/stm32f4/common/pwm.h"

#include <optional>

#include "fw/log/log.h"
#include "fw/platform/stm32f4/common/ll_helpers.h"

namespace fw::platform {

Pwm::Pwm(pins::Pin pin, pins::Timer timer)
    : pin_(pin), timer_(timer), lock_(pin) {
  const auto maybe_af = pins::GetTimerAf(timer, pin);
  CHECK(maybe_af.has_value());

  LOG_INFO_BLOCKING("%d Hz.", internal::GetTimerFrequency(timer));
}

Pwm::~Pwm() { internal::ResetPin(pin_); }

void Pwm::SetFrequency(uint32_t hz) { CHECK(false) << "TODO: Implement."; }
void Pwm::SetDutyCycle(float duty_cycle) { CHECK(false) << "TODO: Implement."; }

}  // namespace fw::platform