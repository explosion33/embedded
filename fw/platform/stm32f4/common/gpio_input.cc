#include "fw/platform/stm32f4/common/gpio_input.h"

#include <cstdint>

#include "fw/platform/stm32f4/common/ll_helpers.h"
#include "fw/platform/stm32f4/common/pin_number_map.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"

namespace fw::platform {

GpioInput::GpioInput(pins::Pin pin)
    : pin_(pin),
      port_(GetPort(pin)),
      pin_number_(GetPinIndex(pin)),
      lock_(pin) {
  const auto ll_port = internal::GetLLPort(port_);
  const auto ll_pin = internal::GetLLPin(pin_number_);

  LL_AHB1_GRP1_EnableClock(internal::GetLLPortClock(port_));

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = ll_pin,
      .Mode = LL_GPIO_MODE_INPUT,
      .Speed = LL_GPIO_SPEED_FREQ_LOW,
      .Pull = LL_GPIO_PULL_NO,
  };
  LL_GPIO_Init(ll_port, &gpio_init);
}

GpioInput::~GpioInput() { internal::ResetPin(pin_); }

bool GpioInput::Read() const {
  return LL_GPIO_IsInputPinSet(internal::GetLLPort(port_),
                               internal::GetLLPin(pin_number_)) == 1;
}

void GpioInput::SetPull(Pull pull) {
  static_assert(static_cast<uint32_t>(Pull::kNone) == LL_GPIO_PULL_NO);
  static_assert(static_cast<uint32_t>(Pull::kUp) == LL_GPIO_PULL_UP);
  static_assert(static_cast<uint32_t>(Pull::kDown) == LL_GPIO_PULL_DOWN);

  LL_GPIO_SetPinPull(internal::GetLLPort(port_),
                     internal::GetLLPin(pin_number_),
                     static_cast<uint32_t>(pull));
}
}  // namespace fw::platform
