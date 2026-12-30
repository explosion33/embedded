#include <array>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "fw/os/mutex.h"
#include "fw/os/task_wrapper.h"
#include "fw/os/thread.h"
#include "fw/os/time.h"
#include "fw/platform/stm32f4/common/gpio_input.h"
#include "fw/platform/stm32f4/common/gpio_output.h"
#include "fw/platform/stm32f4/common/i2c_master.h"
#include "fw/platform/stm32f4/common/i2c_slave.h"
#include "fw/platform/stm32f4/common/interrupts.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "fw/platform/stm32f4/common/pwm.h"
#include "fw/platform/stm32f4/common/uart.h"
#include "fw/testing/test.h"
#include "lib/test_status_helpers.h"

// Peripheral tests for STM32F4 based boards. Requires the following pin
// connections to function:
// PA_0 -> PA_1.
// PA_4 is floating.
// PB4 -> PB9
// PA8 -> PB8
// PA9 -> PA10
namespace {

using fw::platform::GpioInput;
using fw::platform::GpioOutput;
using fw::platform::Interrupts;
using fw::platform::Uart;
using fw::platform::pins::Pin;

TEST(DigitalGpioLoopBack) {
  constexpr Pin kOut = Pin::kPA0;
  constexpr Pin kIn = Pin::kPA1;

  GpioOutput output(kOut);
  GpioInput input(kIn);

  output.Set(true);
  EXPECT_TRUE(input.Read());

  output.Set(false);
  EXPECT_FALSE(input.Read());
}

TEST(OutputPullDrain) {
  constexpr Pin kOut = Pin::kPA0;
  constexpr Pin kIn = Pin::kPA1;

  GpioInput input(kIn);

  // With an open drain and no-pull nothing should pull the pin back to high.
  {
    GpioOutput output(GpioOutput::Config{
        .pin = kOut,
        .pull = GpioOutput::Config::Pull::kNone,
        .type = GpioOutput::Config::Type::kOpenDrain,
    });

    output.Set(true);
    EXPECT_FALSE(input.Read());

    output.Set(false);
    EXPECT_FALSE(input.Read());
  }

  // An internal pull up, pulls the pin high in open drain mode.
  {
    GpioOutput output(GpioOutput::Config{
        .pin = kOut,
        .pull = GpioOutput::Config::Pull::kUp,
        .type = GpioOutput::Config::Type::kOpenDrain,
    });

    output.Set(true);
    EXPECT_TRUE(input.Read());

    output.Set(false);
    EXPECT_FALSE(input.Read());
  }
}

TEST(InputPinPull) {
  constexpr Pin kOut = Pin::kPA0;
  constexpr Pin kInFloating = Pin::kPA4;
  constexpr Pin kIn = Pin::kPA1;

  // With no output driving it, the input should follow its pull.
  {
    GpioInput input(kInFloating);

    input.SetPull(GpioInput::Pull::kDown);
    EXPECT_FALSE(input.Read());

    input.SetPull(GpioInput::Pull::kUp);
    EXPECT_TRUE(input.Read());
  }

  // A driven input should read the input regardless of the pull state.
  {
    GpioInput input(kIn);
    GpioOutput output(kOut);

    output.Set(true);
    input.SetPull(GpioInput::Pull::kUp);
    EXPECT_TRUE(input.Read());
    input.SetPull(GpioInput::Pull::kDown);
    EXPECT_TRUE(input.Read());

    output.Set(false);
    input.SetPull(GpioInput::Pull::kUp);
    EXPECT_FALSE(input.Read());
    input.SetPull(GpioInput::Pull::kDown);
    EXPECT_FALSE(input.Read());
  }
}

TEST(RisingInterrupt) {
  constexpr Pin kPin = Pin::kPA0;

  GpioOutput output(kPin);
  output.Set(true);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls = 0;
  interrupts.AddGpioIrq(kPin, Interrupts::Edge::kRising,
                        [&calls]() { calls = calls + 1; });

  // Interrupt should not fire until the edge occurs.
  fw::os::Delay(1);
  EXPECT_EQ(calls, 0);

  // A rising edge interrupt should not fire on a falling edge.
  output.Set(false);
  fw::os::Delay(1);
  EXPECT_EQ(calls, 0);

  output.Set(true);
  fw::os::Delay(1);
  EXPECT_EQ(calls, 1);

  // Removing the interrupt should no longer invoke the callback.
  interrupts.RemoveGpioIrq(kPin);
  output.Toggle();
  output.Toggle();
  output.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls, 1);
}

TEST(FallingInterrupt) {
  constexpr Pin kPin = Pin::kPB7;

  GpioOutput output(kPin);
  output.Set(false);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls = 0;
  interrupts.AddGpioIrq(kPin, Interrupts::Edge::kFalling,
                        [&calls]() { calls = calls + 1; });

  // Interrupt should not fire until the edge occurs.
  fw::os::Delay(1);
  EXPECT_EQ(calls, 0);

  // A falling edge interrupt should not fire on a rising edge.
  output.Set(true);
  fw::os::Delay(1);
  EXPECT_EQ(calls, 0);

  output.Set(false);
  fw::os::Delay(1);
  EXPECT_EQ(calls, 1);

  // Removing the interrupt should no longer invoke the callback.
  interrupts.RemoveGpioIrq(kPin);
  output.Toggle();
  output.Toggle();
  output.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls, 1);
}

TEST(BothInterrupt) {
  constexpr Pin kPin = Pin::kPC14;

  GpioOutput output(kPin);
  output.Set(false);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls = 0;
  interrupts.AddGpioIrq(kPin, Interrupts::Edge::kBoth,
                        [&calls]() { calls = calls + 1; });

  // Interrupt should not fire until the edge occurs.
  fw::os::Delay(1);
  EXPECT_EQ(calls, 0);

  for (size_t i = 1; i < 10; i++) {
    output.Toggle();
    fw::os::Delay(1);
    EXPECT_EQ(calls, i);
  }

  calls = 0;

  // Removing the interrupt should no longer invoke the callback.
  interrupts.RemoveGpioIrq(kPin);
  output.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls, 0);
}

TEST(MultiInterruptMultiLine) {
  constexpr Pin kPin0 = Pin::kPC14;
  constexpr Pin kPin1 = Pin::kPB15;

  GpioOutput output_0(kPin0);
  GpioOutput output_1(kPin1);
  output_0.Set(false);
  output_1.Set(false);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls_0 = 0;
  volatile size_t calls_1 = 0;
  interrupts.AddGpioIrq(kPin0, Interrupts::Edge::kBoth,
                        [&calls_0]() { calls_0 = calls_0 + 1; });
  interrupts.AddGpioIrq(kPin1, Interrupts::Edge::kBoth,
                        [&calls_1]() { calls_1 = calls_1 + 1; });

  output_0.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls_0, 1);
  EXPECT_EQ(calls_1, 0);

  output_1.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls_0, 1);
  EXPECT_EQ(calls_1, 1);

  interrupts.RemoveGpioIrq(kPin0);

  output_0.Toggle();
  output_1.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls_0, 1);
  EXPECT_EQ(calls_1, 2);

  interrupts.RemoveGpioIrq(kPin1);
}

TEST(FreeRTOSInterrupt) {
  constexpr Pin kPin = Pin::kPH1;

  GpioOutput output(kPin);
  output.Set(false);

  Interrupts& interrupts = Interrupts::Get();

  fw::os::Thread t;
  size_t calls = 0;
  t.Start([&calls]() {
    fw::os::Thread::WaitForNotification();

    // Locking a mutex is not possible in an ISR context.
    fw::os::Mutex mtx;
    mtx.Lock();
    calls++;
  });

  interrupts.AddGpioIrq(kPin, Interrupts::Edge::kBoth,
                        [&t]() { t.Notify(/*from_isr=*/true); });
  output.Toggle();
  t.Join();
  EXPECT_EQ(calls, 1);
  interrupts.RemoveGpioIrq(kPin);
}

TEST(I2cInitializes) {
  fw::platform::I2cMaster i2c(fw::platform::I2cMaster::Config{
      .i2c = fw::platform::pins::I2c::kI2C1,
      .sda = Pin::kPB7,
      .scl = Pin::kPB6,
  });

  const auto res = i2c.Write(0x3, {});
  EXPECT_NOT_OK(res);
  EXPECT_EQ(res.Error<fw::platform::I2cMaster::Error>(),
            fw::platform::I2cMaster::Error::kNack);
}

TEST(I2CLoopback) {
  constexpr size_t kSlaveTimeoutMs = 5;
  constexpr uint8_t kAddress = 0x12;
  constexpr size_t kDataSize = 2;
  constexpr std::array<uint8_t, kDataSize> kWriteData = {0x1, 0x2};
  constexpr std::array<uint8_t, kDataSize> kReadData = {0x2, 0x3};

  fw::os::Thread slave_thread;
  slave_thread.SetStackDepth(1024);
  slave_thread.Start([&]() {
    fw::platform::I2cSlave slave(fw::platform::I2cSlave::Config{
        .i2c = fw::platform::pins::I2c::kI2C3,
        .sda = Pin::kPB4,
        .scl = Pin::kPA8,
        .address = kAddress,
    });

    ASSERT_OK_AND_HOLDS(slave.Listen(kSlaveTimeoutMs),
                        fw::platform::I2cSlave::Direction::kReceive);

    std::array<uint8_t, kDataSize> data;
    ASSERT_OK(slave.Receive(data));
    EXPECT_EQ(data, kWriteData);

    ASSERT_OK_AND_HOLDS(slave.Listen(kSlaveTimeoutMs),
                        fw::platform::I2cSlave::Direction::kTransmit);

    ASSERT_OK(slave.Transmit(kReadData));
  });

  // Short delay to allow the slave thread to initialize and reach its first
  // timeout delay.
  fw::os::Delay(1);
  fw::platform::I2cMaster master(fw::platform::I2cMaster::Config{
      .i2c = fw::platform::pins::I2c::kI2C1,
      .sda = Pin::kPB9,
      .scl = Pin::kPB8,
  });

  std::array<uint8_t, 2> data;
  const lib::Status result = master.WriteRead(0x12, kWriteData, data);

  slave_thread.Join();

  EXPECT_EQ(data, kReadData);
  EXPECT_OK(result);
}

TEST(PwmDutyCycle) {
  constexpr Pin kPwmPin = Pin::kPA0;
  constexpr fw::platform::pins::Timer kPwmTimer =
      fw::platform::pins::Timer::kTIM2;
  constexpr Pin kInputPin = Pin::kPA1;

  constexpr size_t kNumSamples = 100000;
  constexpr size_t kErrorPercent = 10;

  fw::platform::Pwm pwm(kPwmPin, kPwmTimer);
  fw::platform::GpioInput input(kInputPin);

  // No duty cycle should default to always low.
  for (size_t i = 0; i < 1000; i++) {
    ASSERT_FALSE(input.Read());
  }

  for (uint32_t frequency : {50, 250, 1000}) {
    pwm.SetFrequency(frequency);

    for (float duty_cycle : {25, 40, 50, 75}) {
      LOG() << frequency << " Hz. " << static_cast<size_t>(duty_cycle) << "%";

      pwm.SetDutyCycle(duty_cycle);
      fw::os::Delay(5);

      size_t high_samples = 0;
      for (size_t i = 0; i < kNumSamples; i++) {
        if (input.Read()) {
          high_samples++;
        }
      }

      const size_t expected_samples = kNumSamples * duty_cycle / 100;
      const size_t expected_error = expected_samples * kErrorPercent / 100;
      EXPECT_LE(high_samples, expected_samples + expected_error)
          << expected_samples << " " << high_samples;
      EXPECT_GE(high_samples, expected_samples - expected_error)
          << expected_samples << " " << high_samples;
    }
  }
}

TEST(PwmFrequency) {
  constexpr Pin kPwmPin = Pin::kPA0;
  constexpr fw::platform::pins::Timer kPwmTimer =
      fw::platform::pins::Timer::kTIM2;
  constexpr Pin kInputPin = Pin::kPA1;

  constexpr size_t kRunMs = 100;
  constexpr size_t kErrorPercent = 5;

  fw::platform::Pwm pwm(kPwmPin, kPwmTimer);
  fw::platform::GpioInput input(kInputPin);
  Interrupts& interrupts = Interrupts::Get();

  pwm.SetDutyCycle(50);

  for (uint32_t frequency : {5000, 10000, 50000}) {
    LOG() << frequency << " Hz.";

    pwm.SetFrequency(frequency);
    fw::os::Delay(5);

    volatile size_t transitions = 0;
    interrupts.AddGpioIrq(kInputPin, Interrupts::Edge::kRising,
                          [&transitions]() { transitions++; });

    fw::os::Delay(kRunMs);
    interrupts.RemoveGpioIrq(kInputPin);

    const size_t freq_hz = transitions * 1000 / kRunMs;
    const size_t expected_error = frequency * kErrorPercent / 100;
    EXPECT_LE(freq_hz, frequency + expected_error)
        << freq_hz << " " << frequency;
    EXPECT_GE(freq_hz, frequency - expected_error)
        << freq_hz << " " << frequency;
  }
}

TEST(UartLoopback) {
  constexpr std::array<uint8_t, 5> kMsg = {'h', 'e', 'l', 'l', 'o'};

  Uart uart(Uart::Config{
      .uart = fw::platform::pins::Uart::kUSART1,
      .tx = Pin::kPA9,
      .rx = Pin::kPA10,
      .baud_rate = 9600,
  });

  fw::os::Thread t;

  t.Start([&]() {
    std::array<uint8_t, kMsg.size()> recv;
    ASSERT_OK(uart.Read(recv));
    EXPECT_EQ(recv, kMsg);
  });

  ASSERT_OK(uart.Write(kMsg));
  t.Join();
}

}  // namespace
