#pragma once

#include <utility>

#include "fw/log/check.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "lib/bit_utilities.h"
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

  const bool is_apb1 = IsTimerApb1(timer);
  const uint32_t prescale =
      is_apb1 ? LL_RCC_GetAPB1Prescaler() : LL_RCC_GetAPB2Prescaler();

  const uint32_t freq =
      is_apb1 ? rcc_clocks.PCLK1_Frequency : rcc_clocks.PCLK2_Frequency;
  const bool prescale_div1 =
      prescale == (is_apb1 ? LL_RCC_APB1_DIV_1 : LL_RCC_APB2_DIV_1);

  if (prescale_div1) {
    return freq;
  }
  return freq * 2U;
}

// Gets the LL mask to enable the clock for the provided timer.
constexpr uint32_t GetLLTimerClockEnableMask(pins::Timer timer) {
  switch (std::to_underlying(timer)) {
    // APB1
    case 2:
      return lib::GenerateBit<uint32_t>(0);
    case 3:
      return lib::GenerateBit<uint32_t>(1);
    case 4:
      return lib::GenerateBit<uint32_t>(2);
    case 5:
      return lib::GenerateBit<uint32_t>(3);
    case 6:
      return lib::GenerateBit<uint32_t>(4);
    case 7:
      return lib::GenerateBit<uint32_t>(5);
    case 12:
      return lib::GenerateBit<uint32_t>(6);
    case 13:
      return lib::GenerateBit<uint32_t>(7);
    case 14:
      return lib::GenerateBit<uint32_t>(8);
    // APB2.
    case 1:
      return lib::GenerateBit<uint32_t>(0);
    case 8:
      return lib::GenerateBit<uint32_t>(1);
    case 9:
      return lib::GenerateBit<uint32_t>(16);
    case 10:
      return lib::GenerateBit<uint32_t>(17);
    case 11:
      return lib::GenerateBit<uint32_t>(18);
  }
  __builtin_unreachable();
}

// Gets the LL Timer type from the provided enum variant.
inline TIM_TypeDef* GetLLTimer(pins::Timer timer) {
  switch (std::to_underlying(timer)) {
#ifdef TIM2
    case 2:
      return TIM2;
#endif
#ifdef TIM3
    case 3:
      return TIM3;
#endif
#ifdef TIM4
    case 4:
      return TIM4;
#endif
#ifdef TIM5
    case 5:
      return TIM5;
#endif
#ifdef TIM6
    case 6:
      return TIM6;
#endif
#ifdef TIM7
    case 7:
      return TIM7;
#endif
#ifdef TIM12
    case 12:
      return TIM12;
#endif
#ifdef TIM13
    case 13:
      return TIM13;
#endif
#ifdef TIM14
    case 14:
      return TIM14;
#endif
#ifdef TIM1
    case 1:
      return TIM1;
#endif
#ifdef TIM8
    case 8:
      return TIM8;
#endif
#ifdef TIM9
    case 9:
      return TIM9;
#endif
#ifdef TIM10
    case 10:
      return TIM10;
#endif
#ifdef TIM11
    case 11:
      return TIM11;
#endif
  }
  CHECK(false);
}

// Gets the LL ADC type definition from the provided adc.
inline ADC_TypeDef* GetLLAdc(pins::Adc adc) {
  switch (std::to_underlying(adc)) {
#ifdef ADC1
    case 1:
      return ADC1;
#endif
#ifdef ADC2
    case 2:
      return ADC2;
#endif
#ifdef ADC3
    case 3:
      return ADC3;
#endif
  }
  CHECK(false);
}

// Gets the LL ADC clock mask for the provided adc.
inline uint32_t GetLLAdcClock(pins::Adc adc) {
  switch (std::to_underlying(adc)) {
#ifdef ADC1
    case 1:
      return LL_APB2_GRP1_PERIPH_ADC1;
#endif
#ifdef ADC2
    case 2:
      return LL_APB2_GRP1_PERIPH_ADC2;
#endif
#ifdef ADC3
    case 3:
      return LL_APB2_GRP1_PERIPH_ADC3;
#endif
  }
  CHECK(false);
}

// Gets the LL DAC type definition from the provided dac. Returns auto since
// DAC_TypeDef is not defined for chips without a DAC.
inline auto GetLLDac(pins::Dac dac) {
  switch (std::to_underlying(dac)) {
#ifdef DAC1
    case 1:
      return DAC1;
#endif
  }
  CHECK(false);
}

// Gets the LL DAC clock mask for the provided dac.
inline uint32_t GetLLDacClock(pins::Dac dac) {
  switch (std::to_underlying(dac)) {
#ifdef DAC1
    case 1:
      return LL_APB1_GRP1_PERIPH_DAC1;
#endif
  }
  CHECK(false);
}

// Gets the counter resolution (bitwidth) for the provided timer.
constexpr size_t GetTimerResolution(pins::Timer timer) {
  switch (std::to_underlying(timer)) {
    case 2:
    case 5:
      return 32;
    default:
      return 16;
  }
  __builtin_unreachable();
}

}  // namespace fw::platform::internal