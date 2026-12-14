#include "fw/platform/stm32f4/common/pwm.h"

#include <optional>

#include "fw/platform/stm32f4/common/ll_helpers.h"
#include "stm32f4xx_ll_tim.h"

namespace fw::platform {

Pwm::Pwm(pins::Pin pin, pins::Timer timer)
    : pin_(pin), timer_(timer), lock_(pin) {
  const auto maybe_af = pins::GetTimerAf(timer, pin);
  CHECK(maybe_af.has_value());

  const pins::Port port = pins::GetPort(pin);

  LL_AHB1_GRP1_EnableClock(internal::GetLLPortClock(port));
  if (internal::IsTimerApb1(timer)) {
    LL_APB1_GRP1_EnableClock(internal::GetLLTimerClockEnableMask(timer));
  } else {
    LL_APB2_GRP1_EnableClock(internal::GetLLTimerClockEnableMask(timer));
  }

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = internal::GetLLPin(pins::GetPinIndex(pin)),
      .Mode = LL_GPIO_MODE_ALTERNATE,
      .Speed = LL_GPIO_SPEED_FREQ_HIGH,
      .Pull = LL_GPIO_PULL_NO,
      .Alternate = maybe_af.value(),
  };
  LL_GPIO_Init(internal::GetLLPort(port), &gpio_init);

  TIM_TypeDef* ll_tim = internal::GetLLTimer(timer);

  // Setup PWM CH1 to count up, in compare mode.
  LL_TIM_SetCounterMode(ll_tim, LL_TIM_COUNTERMODE_UP);
  LL_TIM_EnableARRPreload(ll_tim);
  LL_TIM_OC_SetMode(ll_tim, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_PWM1);
  LL_TIM_OC_EnablePreload(ll_tim, LL_TIM_CHANNEL_CH1);
  LL_TIM_OC_SetPolarity(ll_tim, LL_TIM_CHANNEL_CH1, LL_TIM_OCPOLARITY_HIGH);

  LL_TIM_SetAutoReload(ll_tim, 0);
  LL_TIM_OC_SetCompareCH1(ll_tim, 0);

  // Enable the timer and push an update event.
  LL_TIM_CC_EnableChannel(ll_tim, LL_TIM_CHANNEL_CH1);
  LL_TIM_EnableCounter(ll_tim);
  LL_TIM_GenerateEvent_UPDATE(ll_tim);
  LL_TIM_EnableAllOutputs(ll_tim);
}

Pwm::~Pwm() {
  internal::ResetPin(pin_);

  TIM_TypeDef* ll_tim = internal::GetLLTimer(timer_);

  LL_TIM_CC_DisableChannel(ll_tim, LL_TIM_CHANNEL_CH1);
  LL_TIM_DisableCounter(ll_tim);
}

void Pwm::SetFrequency(uint32_t hz) {
  const uint64_t tim_freq = internal::GetTimerFrequency(timer_);

  CHECK(hz > 0);
  CHECK(hz < tim_freq);

  // Calculate the prescale and auto reload. Such that the prescale provides the
  // largest resolution for the requested frequency. Back-calculated from the
  // formula:
  // total_ticks = f_tim / f_pwm = (prescale + 1)(reload + 1);

  const uint64_t total_ticks = tim_freq / hz;
  // TODO: Replace with lib GenerateBitMask
  const uint64_t max_reload_count =
      (uint64_t{1} << internal::GetTimerResolution(timer_)) - 1;
  const uint32_t prescale = total_ticks / (max_reload_count + 1);

  // The reload value becomes the closest tick based on the frequency set by the
  // current prescale.
  const uint32_t reload = (tim_freq / ((prescale + 1) * hz)) - 1;

  TIM_TypeDef* ll_tim = internal::GetLLTimer(timer_);

  LL_TIM_DisableUpdateEvent(ll_tim);
  LL_TIM_SetPrescaler(ll_tim, prescale);
  LL_TIM_SetAutoReload(ll_tim, reload);

  const uint32_t last_reload = reload_;
  reload_ = reload;

  // The duty cycle is based on the reload value so we have to update it before
  // we push the update.
  SetDutyCycle(duty_cycle_);

  LL_TIM_EnableUpdateEvent(ll_tim);

  // A reload of 0 stops events from generating, so we have to force one.
  if (last_reload == 0) {
    LL_TIM_GenerateEvent_UPDATE(ll_tim);
  }
}

void Pwm::SetDutyCycle(float duty_cycle) {
  if (duty_cycle < 0.0F) {
    duty_cycle = 0.0F;
  }
  if (duty_cycle > 100.0F) {
    duty_cycle = 100.0F;
  }

  duty_cycle_ = duty_cycle;

  const uint32_t compare_ticks = static_cast<uint32_t>(
      static_cast<float>(reload_ + 1) * duty_cycle / 100.0F);

  TIM_TypeDef* ll_tim = internal::GetLLTimer(timer_);
  LL_TIM_OC_SetCompareCH1(ll_tim, compare_ticks);

  // A reload of 0 stops events from generating, so we have to force one.
  if (reload_ == 0) {
    LL_TIM_GenerateEvent_UPDATE(ll_tim);
  }
}

}  // namespace fw::platform