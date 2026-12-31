#pragma once

#include <array>
#include <cstddef>
#include <tuple>

#include "fw/platform/stm32f4/common/pin_map.h"
#include "fw/testing/test.h"

namespace fw::app::stm32f4 {

class PeripheralTest : public fw::testing::Fixture {
 public:
  // Configures the peripheral test suite with all needed peripheral / pin
  // definitions.
  struct Config {
    struct I2c {
      fw::platform::pins::Pin sda;
      fw::platform::pins::Pin scl;
      fw::platform::pins::I2c i2c;
    };

    struct Uart {
      fw::platform::pins::Pin tx;
      fw::platform::pins::Pin rx;
      fw::platform::pins::Uart uart;
    };

    struct Pwm {
      fw::platform::pins::Pin pin;
      fw::platform::pins::Timer tim;
    };

    struct Adc {
      fw::platform::pins::Pin pin;
      fw::platform::pins::Adc adc;
    };

    // Generic GPIO pins used for IO, PWM, ADC, and Interrupts. Must be tied
    // together.
    fw::platform::pins::Pin gpio0;
    fw::platform::pins::Pin gpio1;

    // A GPIO pin thats left floating.
    fw::platform::pins::Pin floating;

    // Two different sets of i2c pins and peripherals. Data and clock lines must
    // be tied togehter.
    I2c i2c0;
    I2c i2c1;

    // Uart peripheral for testing, must not be the console uart. RX and TX pins
    // should be tied together.
    Uart uart;

    // A sequence of interrupt pins to use throughout the tests. These should be
    // picked to cover multiple busses, and NVIC grouping types.
    std::array<fw::platform::pins::Pin, 6> interrupts;

    // A PWM pin and peripheral.
    Pwm pwm;

    // An ADC pin and peripheral. The pin must be `gpio1`, which gets driven
    // through `gpio0`.
    Adc adc;
  };

  using Args = std::tuple<Config>;
  PeripheralTest(Config config) : config_(config) {}

 protected:
  const Config config_;

  // Gets the next interrupt pin, wrapping once every pin has been used.
  fw::platform::pins::Pin GetNextIrqPin() {
    const size_t idx = next_irq_pin_ % config_.interrupts.size();
    next_irq_pin_++;
    return config_.interrupts[idx];
  }

 private:
  static inline size_t next_irq_pin_ = 0;
};

}  // namespace fw::app::stm32f4