#include "fw/app/stm32f4/peripheral_test.h"

namespace {
using fw::app::stm32f4::PeripheralTest;
using fw::platform::pins::Adc;
using fw::platform::pins::I2c;
using fw::platform::pins::Pin;
using fw::platform::pins::Timer;
using fw::platform::pins::Uart;

// PA_0 -> PA_1.
// PA_4 is floating.
// PB4 -> PB9
// PA8 -> PB8
// PA9 -> PA10
constexpr PeripheralTest::Config kTestConfig{
    .gpio0 = Pin::kPA0,
    .gpio1 = Pin::kPA1,
    .floating = Pin::kPA4,
    .i2c0 =
        PeripheralTest::Config::I2c{
            .sda = Pin::kPB4,
            .scl = Pin::kPA8,
            .i2c = I2c::kI2C3,
        },
    .i2c1 =
        PeripheralTest::Config::I2c{
            .sda = Pin::kPB9,
            .scl = Pin::kPB8,
            .i2c = I2c::kI2C1,
        },
    .uart =
        PeripheralTest::Config::Uart{
            .tx = Pin::kPA9,
            .rx = Pin::kPA10,
            .uart = Uart::kUSART1,
        },
    .interrupts = {Pin::kPA0, Pin::kPB7, Pin::kPC13, Pin::kPC14, Pin::kPB15,
                   Pin::kPH1},
    .pwm =
        PeripheralTest::Config::Pwm{
            .pin = Pin::kPA0,
            .tim = Timer::kTIM2,
        },
    .adc =
        PeripheralTest::Config::Adc{
            .pin = Pin::kPA1,
            .adc = Adc::kADC1,
        },
};

REGISTER_TEST_SUITE_P(PeripheralTest, kTestConfig);

}  // namespace