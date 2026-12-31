#include "fw/app/stm32f4/peripheral_test.h"

#include <cstddef>

#include "fw/os/time.h"
#include "fw/platform/stm32f4/common/adc.h"
#include "fw/platform/stm32f4/common/dac.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "fw/testing/test.h"
#include "lib/test_status_helpers.h"

namespace {
using fw::app::stm32f4::PeripheralTest;
using fw::platform::pins::Adc;
using fw::platform::pins::Dac;
using fw::platform::pins::I2c;
using fw::platform::pins::Pin;
using fw::platform::pins::Timer;
using fw::platform::pins::Uart;

// PA_0 -> PA_1.
// PA_4 -> PB_0, otherwise floating. Used as the floating pin, and by the DAC.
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

// Drives `volts` on the DAC, and expects the ADC to read `expected`.
void CheckLoopback(fw::platform::Dac& dac, fw::platform::Adc& adc, float volts,
                   float expected) {
  constexpr float kErrorVolts = 0.05F;

  ASSERT_OK(dac.SetVoltage(volts));
  fw::os::Delay(2);

  ASSERT_OK_AND_ASSIGN(const float actual, adc.Read());
  EXPECT_LE(actual, expected + kErrorVolts)
      << static_cast<size_t>(actual * 1000) << " mV, expected "
      << static_cast<size_t>(expected * 1000);
  EXPECT_GE(actual, expected - kErrorVolts)
      << static_cast<size_t>(actual * 1000) << " mV, expected "
      << static_cast<size_t>(expected * 1000);
}

// Sweeps the DAC from `margin` volts above 0V to `margin` volts below VDDA.
void SweepLoopback(fw::platform::Dac& dac, fw::platform::Adc& adc,
                   float margin) {
  constexpr size_t kSteps = 20;

  ASSERT_OK_AND_ASSIGN(const float vdda, dac.GetVdda());
  const float step = (vdda - (2 * margin)) / kSteps;
  for (size_t i = 0; i <= kSteps; i++) {
    const float volts = margin + (static_cast<float>(i) * step);
    CheckLoopback(dac, adc, volts, volts);
  }
}

TEST(DacLoopbackBuffered) {
  // The output buffer cannot drive to within 0.2V of 0V or VDDA.
  constexpr float kMarginVolts = 0.2F;

  fw::platform::Dac dac(Pin::kPA4, Dac::kDAC1);
  fw::platform::Adc adc(Pin::kPB0, Adc::kADC1);
  SweepLoopback(dac, adc, kMarginVolts);
}

TEST(DacLoopbackUnbuffered) {
  fw::platform::Dac dac(Pin::kPA4, Dac::kDAC1,
                        fw::platform::Dac::OutputBuffer::kDisabled);
  fw::platform::Adc adc(Pin::kPB0, Adc::kADC1);
  SweepLoopback(dac, adc, 0.0F);

  // Voltages outside of the supply should clamp.
  ASSERT_OK_AND_ASSIGN(const float vdda, dac.GetVdda());
  CheckLoopback(dac, adc, -1.0F, 0.0F);
  CheckLoopback(dac, adc, vdda + 1.0F, vdda);
}

}  // namespace