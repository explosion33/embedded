#include "fw/app/stm32f4/peripheral_test.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "fw/os/mutex.h"
#include "fw/os/thread.h"
#include "fw/os/time.h"
#include "fw/platform/stm32f4/common/adc.h"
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

namespace fw::app::stm32f4 {
namespace {

using fw::platform::Adc;
using fw::platform::GpioInput;
using fw::platform::GpioOutput;
using fw::platform::Interrupts;
using fw::platform::Uart;
using fw::platform::pins::Pin;

TEST_P(PeripheralTest, DigitalGpioLoopBack) {
  GpioOutput output(config_.gpio0);
  GpioInput input(config_.gpio1);

  output.Set(true);
  EXPECT_TRUE(input.Read());

  output.Set(false);
  EXPECT_FALSE(input.Read());
}

TEST_P(PeripheralTest, OutputPullDrain) {
  GpioInput input(config_.gpio0);

  // With an open drain and no-pull nothing should pull the pin back to high.
  {
    GpioOutput output(GpioOutput::Config{
        .pin = config_.gpio1,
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
        .pin = config_.gpio1,
        .pull = GpioOutput::Config::Pull::kUp,
        .type = GpioOutput::Config::Type::kOpenDrain,
    });

    output.Set(true);
    EXPECT_TRUE(input.Read());

    output.Set(false);
    EXPECT_FALSE(input.Read());
  }
}

TEST_P(PeripheralTest, InputPinPull) {
  // With no output driving it, the input should follow its pull.
  {
    GpioInput input(config_.floating);

    input.SetPull(GpioInput::Pull::kDown);
    EXPECT_FALSE(input.Read());

    input.SetPull(GpioInput::Pull::kUp);
    EXPECT_TRUE(input.Read());
  }

  // A driven input should read the input regardless of the pull state.
  {
    GpioInput input(config_.gpio0);
    GpioOutput output(config_.gpio1);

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

TEST_P(PeripheralTest, RisingInterrupt) {
  const Pin pin = GetNextIrqPin();

  GpioOutput output(pin);
  output.Set(true);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls = 0;
  interrupts.AddGpioIrq(pin, Interrupts::Edge::kRising,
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
  interrupts.RemoveGpioIrq(pin);
  output.Toggle();
  output.Toggle();
  output.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls, 1);
}

TEST_P(PeripheralTest, FallingInterrupt) {
  const Pin pin = GetNextIrqPin();

  GpioOutput output(pin);
  output.Set(false);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls = 0;
  interrupts.AddGpioIrq(pin, Interrupts::Edge::kFalling,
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
  interrupts.RemoveGpioIrq(pin);
  output.Toggle();
  output.Toggle();
  output.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls, 1);
}

TEST_P(PeripheralTest, BothInterrupt) {
  const Pin pin = GetNextIrqPin();

  GpioOutput output(pin);
  output.Set(false);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls = 0;
  interrupts.AddGpioIrq(pin, Interrupts::Edge::kBoth,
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
  interrupts.RemoveGpioIrq(pin);
  output.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls, 0);
}

TEST_P(PeripheralTest, MultiInterruptMultiLine) {
  const Pin pin0 = GetNextIrqPin();
  const Pin pin1 = GetNextIrqPin();

  GpioOutput output_0(pin0);
  GpioOutput output_1(pin1);
  output_0.Set(false);
  output_1.Set(false);

  Interrupts& interrupts = Interrupts::Get();

  volatile size_t calls_0 = 0;
  volatile size_t calls_1 = 0;
  interrupts.AddGpioIrq(pin0, Interrupts::Edge::kBoth,
                        [&calls_0]() { calls_0 = calls_0 + 1; });
  interrupts.AddGpioIrq(pin1, Interrupts::Edge::kBoth,
                        [&calls_1]() { calls_1 = calls_1 + 1; });

  output_0.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls_0, 1);
  EXPECT_EQ(calls_1, 0);

  output_1.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls_0, 1);
  EXPECT_EQ(calls_1, 1);

  interrupts.RemoveGpioIrq(pin0);

  output_0.Toggle();
  output_1.Toggle();
  fw::os::Delay(1);
  EXPECT_EQ(calls_0, 1);
  EXPECT_EQ(calls_1, 2);

  interrupts.RemoveGpioIrq(pin1);
}

TEST_P(PeripheralTest, FreeRTOSInterrupt) {
  const Pin pin = GetNextIrqPin();

  GpioOutput output(pin);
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

  interrupts.AddGpioIrq(pin, Interrupts::Edge::kBoth,
                        [&t]() { t.Notify(/*from_isr=*/true); });
  output.Toggle();
  t.Join();
  EXPECT_EQ(calls, 1);
  interrupts.RemoveGpioIrq(pin);
}

TEST_P(PeripheralTest, I2cInitializes) {
  fw::platform::I2cMaster i2c(fw::platform::I2cMaster::Config{
      .i2c = config_.i2c0.i2c,
      .sda = config_.i2c0.sda,
      .scl = config_.i2c0.scl,
  });

  const auto res = i2c.Write(0x3, {});
  EXPECT_NOT_OK(res);
  EXPECT_EQ(res.Error<fw::platform::I2cMaster::Error>(),
            fw::platform::I2cMaster::Error::kNack);
}

TEST_P(PeripheralTest, I2CLoopback) {
  constexpr size_t kSlaveTimeoutMs = 5;
  constexpr uint8_t kAddress = 0x12;
  constexpr size_t kDataSize = 2;
  constexpr std::array<uint8_t, kDataSize> kWriteData = {0x1, 0x2};
  constexpr std::array<uint8_t, kDataSize> kReadData = {0x2, 0x3};

  fw::os::Thread slave_thread;
  slave_thread.SetStackDepth(1024);
  slave_thread.Start([this, &kWriteData, &kReadData]() {
    fw::platform::I2cSlave slave(fw::platform::I2cSlave::Config{
        .i2c = config_.i2c0.i2c,
        .sda = config_.i2c0.sda,
        .scl = config_.i2c0.scl,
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
      .i2c = config_.i2c1.i2c,
      .sda = config_.i2c1.sda,
      .scl = config_.i2c1.scl,
  });

  std::array<uint8_t, 2> data;
  const lib::Status result = master.WriteRead(0x12, kWriteData, data);

  slave_thread.Join();

  EXPECT_EQ(data, kReadData);
  EXPECT_OK(result);
}

TEST_P(PeripheralTest, PwmDutyCycle) {
  constexpr size_t kNumSamples = 100000;
  constexpr size_t kErrorPercent = 10;

  fw::platform::Pwm pwm(config_.pwm.pin, config_.pwm.tim);
  fw::platform::GpioInput input(config_.gpio1);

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

TEST_P(PeripheralTest, PwmFrequency) {
  constexpr size_t kRunMs = 100;
  constexpr size_t kErrorPercent = 5;

  fw::platform::Pwm pwm(config_.pwm.pin, config_.pwm.tim);
  fw::platform::GpioInput input(config_.gpio1);
  Interrupts& interrupts = Interrupts::Get();

  pwm.SetDutyCycle(50);

  for (uint32_t frequency : {5000, 10000, 50000}) {
    LOG() << frequency << " Hz.";

    pwm.SetFrequency(frequency);
    fw::os::Delay(5);

    volatile size_t transitions = 0;
    interrupts.AddGpioIrq(config_.gpio1, Interrupts::Edge::kRising,
                          [&transitions]() { transitions++; });

    fw::os::Delay(kRunMs);
    interrupts.RemoveGpioIrq(config_.gpio1);

    const size_t freq_hz = transitions * 1000 / kRunMs;
    const size_t expected_error = frequency * kErrorPercent / 100;
    EXPECT_LE(freq_hz, frequency + expected_error)
        << freq_hz << " " << frequency;
    EXPECT_GE(freq_hz, frequency - expected_error)
        << freq_hz << " " << frequency;
  }
}

TEST_P(PeripheralTest, AdcVdda) {
  Adc adc(config_.adc.pin, config_.adc.adc);
  ASSERT_OK(adc.RefreshVdda());
  ASSERT_OK_AND_ASSIGN(const float vdda, adc.GetVdda());
  LOG() << "VDDA: " << static_cast<size_t>(vdda * 1000) << " mV.";

  // STM32s run from a 3.3V supply by default.
  EXPECT_GE(vdda, 3.1F);
  EXPECT_LE(vdda, 3.5F);

  // Without a refresh the value should not change.
  for (size_t i = 0; i < 10; i++) {
    ASSERT_OK_AND_HOLDS(adc.GetVdda(), vdda);
  }
}

TEST_P(PeripheralTest, AdcReadsPin) {
  constexpr float kErrorVolts = 0.05F;

  GpioOutput output(config_.gpio0);
  Adc adc(config_.adc.pin, config_.adc.adc);
  ASSERT_OK_AND_ASSIGN(const float vdda, adc.GetVdda());

  for (size_t i = 0; i < 10; i++) {
    output.Set(true);
    fw::os::Delay(1);
    ASSERT_OK_AND_ASSIGN(const float high, adc.Read());
    EXPECT_GE(high, vdda - kErrorVolts) << static_cast<size_t>(high * 1000);

    output.Set(false);
    fw::os::Delay(1);
    ASSERT_OK_AND_ASSIGN(const float low, adc.Read());
    EXPECT_LE(low, kErrorVolts) << static_cast<size_t>(low * 1000);
  }
}

// VDDA is measured on ADC1, so measuring it must not disturb pin reads on
// another thread.
TEST_P(PeripheralTest, AdcSharedAcrossThreads) {
  constexpr size_t kReads = 200;
  constexpr float kErrorVolts = 0.05F;

  GpioOutput output(config_.gpio0);
  output.Set(false);
  Adc adc(config_.adc.pin, config_.adc.adc);

  fw::os::Thread t;
  t.SetStackDepth(2048);
  t.Start([&adc]() {
    for (size_t i = 0; i < kReads; i++) {
      ASSERT_OK(adc.RefreshVdda());
      ASSERT_OK_AND_ASSIGN(const float vdda, adc.GetVdda());
      EXPECT_GE(vdda, 3.1F);
      EXPECT_LE(vdda, 3.5F);
    }
  });

  for (size_t i = 0; i < kReads; i++) {
    const auto low = adc.Read();
    EXPECT_OK(low);
    if (low.IsOk()) {
      EXPECT_LE(low.GetValue(), kErrorVolts);
    }
  }
  t.Join();
}

TEST_P(PeripheralTest, UartLoopback) {
  constexpr std::array<uint8_t, 5> kMsg = {'h', 'e', 'l', 'l', 'o'};

  Uart uart(Uart::Config{
      .uart = config_.uart.uart,
      .tx = config_.uart.tx,
      .rx = config_.uart.rx,
      .baud_rate = 4800,
  });

  fw::os::Thread t;
  t.SetStackDepth(2048);

  t.Start([&]() {
    std::array<uint8_t, kMsg.size()> recv;
    ASSERT_OK(uart.Read(recv));
    EXPECT_EQ(recv, kMsg);
  });

  ASSERT_OK(uart.Write(kMsg));
  t.Join();
}

}  // namespace
}  // namespace fw::app::stm32f4