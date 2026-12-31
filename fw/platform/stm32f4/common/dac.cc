#include "fw/platform/stm32f4/common/dac.h"

#include <algorithm>
#include <cstdint>
#include <mutex>

#include "fw/log/check.h"
#include "fw/platform/stm32f4/common/adc.h"
#include "fw/platform/stm32f4/common/ll_helpers.h"
#include "lib/status.h"
#include "lib/status_helpers.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_dac.h"
#include "stm32f4xx_ll_gpio.h"

namespace fw::platform {

namespace {

// The largest 12 bit output code, which drives VDDA.
constexpr float kMaxCount = 4095.0F;

}  // namespace

Dac::Dac(pins::Pin pin, pins::Dac dac, OutputBuffer buffer)
    : pin_(pin), dac_(dac), lock_(pin) {
  const auto maybe_channel = pins::GetDacChannel(dac, pin);
  CHECK(maybe_channel.has_value());
  channel_ = maybe_channel.value();

  const pins::Port port = pins::GetPort(pin);
  LL_AHB1_GRP1_EnableClock(internal::GetLLPortClock(port));
  LL_APB1_GRP1_EnableClock(internal::GetLLDacClock(dac));

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = internal::GetLLPin(pins::GetPinIndex(pin)),
      .Mode = LL_GPIO_MODE_ANALOG,
      .Speed = LL_GPIO_SPEED_FREQ_LOW,
      .Pull = LL_GPIO_PULL_NO,
  };
  LL_GPIO_Init(internal::GetLLPort(port), &gpio_init);

  DAC_TypeDef* ll_dac = internal::GetLLDac(dac);
  const uint32_t ll_channel = __LL_DAC_DECIMAL_NB_TO_CHANNEL(channel_);

  const std::lock_guard lock(mutex_);
  // Without a trigger, writing the data register updates the output.
  LL_DAC_DisableTrigger(ll_dac, ll_channel);
  LL_DAC_SetOutputBuffer(ll_dac, ll_channel,
                         buffer == OutputBuffer::kEnabled
                             ? LL_DAC_OUTPUT_BUFFER_ENABLE
                             : LL_DAC_OUTPUT_BUFFER_DISABLE);
  // The data register keeps its value from any previous use of the channel.
  LL_DAC_ConvertData12RightAligned(ll_dac, ll_channel, 0);
  LL_DAC_Enable(ll_dac, ll_channel);
}

Dac::~Dac() {
  {
    const std::lock_guard lock(mutex_);
    LL_DAC_Disable(internal::GetLLDac(dac_),
                   __LL_DAC_DECIMAL_NB_TO_CHANNEL(channel_));
  }
  internal::ResetPin(pin_);
}

lib::Status Dac::SetVoltage(float volts) {
  ASSIGN_OR_RETURN(const float vdda, GetVdda());

  const float ratio = std::clamp(volts / vdda, 0.0F, 1.0F);
  const uint32_t count = static_cast<uint32_t>((ratio * kMaxCount) + 0.5F);

  // Each channel has its own data register, so this does not need the mutex.
  LL_DAC_ConvertData12RightAligned(internal::GetLLDac(dac_),
                                   __LL_DAC_DECIMAL_NB_TO_CHANNEL(channel_),
                                   count);
  return lib::OkStatus();
}

lib::StatusOr<float> Dac::GetVdda() { return Adc::GetSharedVdda(); }

lib::Status Dac::RefreshVdda() { return Adc::RefreshSharedVdda(); }

}  // namespace fw::platform
