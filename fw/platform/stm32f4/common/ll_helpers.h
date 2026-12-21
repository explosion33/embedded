#pragma once

#include <utility>

#include "fw/log/check.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_rcc.h"

namespace fw::platform::internal {

// Get the LL Port def pointer for this port.
inline GPIO_TypeDef* GetLLPort(pins::Port port) {
  constexpr uintptr_t kStride = GPIOB_BASE - GPIOA_BASE;
  return reinterpret_cast<GPIO_TypeDef*>(
      GPIOA_BASE + static_cast<uintptr_t>(port) * kStride);
}

// Gets the LL port clock mask for the provided port.
constexpr uint32_t GetLLPortClock(pins::Port port) {
  return LL_AHB1_GRP1_PERIPH_GPIOA << static_cast<size_t>(port);
}

// Gets the LL pin mask for the provided pin.
constexpr uint32_t GetLLPin(uint8_t pin_idx) {
  return LL_GPIO_PIN_0 << pin_idx;
}

// Gets the LL USART type definition from the provided uart.
constexpr USART_TypeDef* GetLLUsart(pins::Uart uart) {
  switch (static_cast<uint8_t>(uart)) {
    case 1:
      return USART1;
    case 2:
      return USART2;
#if defined(USART3)
    case 3:
      return USART3;
#endif
#if defined(UART4)
    case 4:
      return UART4;
#endif
#if defined(UART5)
    case 5:
      return UART5;
#endif
    case 6:
      return USART6;
    default:
      CHECK(false);
  }
}

// Gets the LL port clock mask for the provided port.
constexpr uint32_t GetLLUsartClock(pins::Uart uart) {
  switch (static_cast<uint8_t>(uart)) {
    case 1:
      return LL_APB2_GRP1_PERIPH_USART1;
    case 2:
      return LL_APB1_GRP1_PERIPH_USART2;
#if defined(USART3)
    case 3:
      return LL_APB1_GRP1_PERIPH_USART3;
#endif
#if defined(UART4)
    case 4:
      return LL_APB1_GRP1_PERIPH_UART4;
#endif
#if defined(UART5)
    case 5:
      return LL_APB1_GRP1_PERIPH_UART5;
#endif
    case 6:
      return LL_APB2_GRP1_PERIPH_USART6;
    default:
      CHECK(false);
  }
}

// Gets the LL I2C type definition from the provided i2c.
inline I2C_TypeDef* GetLLI2c(pins::I2c i2c) {
  switch (static_cast<uint8_t>(i2c)) {
#if defined(I2C1)
    case 1:
      return I2C1;
#endif
#if defined(I2C2)
    case 2:
      return I2C2;
#endif
#if defined(I2C3)
    case 3:
      return I2C3;
#endif
  }
  CHECK(false);
}

// Gets the LL I2C clock mask for the provided i2c.
inline uint32_t GetLLI2cClock(pins::I2c i2c) {
  switch (static_cast<uint8_t>(i2c)) {
#if defined(LL_APB1_GRP1_PERIPH_I2C1)
    case 1:
      return LL_APB1_GRP1_PERIPH_I2C1;
#endif
#if defined(LL_APB1_GRP1_PERIPH_I2C2)
    case 2:
      return LL_APB1_GRP1_PERIPH_I2C2;
#endif
#if defined(LL_APB1_GRP1_PERIPH_I2C3)
    case 3:
      return LL_APB1_GRP1_PERIPH_I2C3;
#endif
  }
  CHECK(false);
}

// Configure the given pin for I2C output.
// TODO: Pin configuration is repeated here and in USART, probably worth it to
// expose this as a enum based configuration helper.
inline void ConfigurePinForI2c(pins::Pin pin, uint8_t i2c_af) {
  const pins::Port port = pins::GetPort(pin);

  LL_AHB1_GRP1_EnableClock(GetLLPortClock(port));

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = GetLLPin(pins::GetPinIndex(pin)),
      .Mode = LL_GPIO_MODE_ALTERNATE,
      .Speed = LL_GPIO_SPEED_FREQ_MEDIUM,
      .OutputType = LL_GPIO_OUTPUT_OPENDRAIN,
      .Pull = LL_GPIO_PULL_UP,
      .Alternate = i2c_af,
  };
  LL_GPIO_Init(GetLLPort(port), &gpio_init);
}

// Resets the state of a GPIO pin to a floating input.
inline void ResetPin(pins::Pin pin) {
  const pins::Port port = pins::GetPort(pin);

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = GetLLPin(pins::GetPinIndex(pin)),
      .Mode = LL_GPIO_MODE_INPUT,
      .Speed = LL_GPIO_SPEED_FREQ_LOW,
      .Pull = LL_GPIO_PULL_NO,
  };
  LL_GPIO_Init(GetLLPort(port), &gpio_init);
}

// Returns true if the provided timer is on the APB1 bus.
constexpr bool IsTimerApb1(pins::Timer timer) {
  switch (std::to_underlying(timer)) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 12:
    case 13:
    case 14:
      return true;
    case 1:
    case 8:
    case 9:
    case 10:
    case 11:
      return false;
  }
  __builtin_unreachable();
}

// Gets the clock frequency in Hz for the provided timer.
inline uint32_t GetTimerFrequency(pins::Timer timer) {
  LL_RCC_ClocksTypeDef rcc_clocks;
  LL_RCC_GetSystemClocksFreq(&rcc_clocks);

  const uint32_t presacle = IsTimerApb1(timer) ? LL_RCC_GetAPB1Prescaler()
                                               : LL_RCC_GetAPB2Prescaler();

  if (presacle == LL_RCC_APB1_DIV_1) {
    return rcc_clocks.PCLK1_Frequency;
  }
  return rcc_clocks.PCLK1_Frequency * 2U;
}
}  // namespace fw::platform::internal