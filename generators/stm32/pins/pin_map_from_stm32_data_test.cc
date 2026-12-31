#include <optional>

#include "generators/stm32/pins/sample_stm32_data_pin_map.h"
#include "gtest/gtest.h"
#include "magic_enum/magic_enum.hpp"

namespace generators::pins {
namespace {

TEST(PinMapStm32Data, GetPort) {
  EXPECT_EQ(GetPort(Pin::kPC0), Port::kC);
  EXPECT_EQ(GetPort(Pin::kPC1), Port::kC);
  EXPECT_EQ(GetPort(Pin::kPH1), Port::kH);
}

TEST(PinMapStm32Data, GetPinIndex) {
  EXPECT_EQ(GetPinIndex(Pin::kPC0), 0);
  EXPECT_EQ(GetPinIndex(Pin::kPC1), 1);
  EXPECT_EQ(GetPinIndex(Pin::kPH1), 1);
}

TEST(PinMapStm32Data, StablePortValue) {
  EXPECT_EQ(static_cast<size_t>(GetPort(Pin::kPC0)), 'C' - 'A');
  EXPECT_EQ(static_cast<size_t>(GetPort(Pin::kPH1)), 'H' - 'A');
}

TEST(PinMapStm32Data, StableUartValue) {
  EXPECT_EQ(static_cast<size_t>(Uart::kUART4), 4);
  EXPECT_EQ(static_cast<size_t>(Uart::kUSART3), 3);
}

TEST(PinMapStm32Data, Usart3) {
  EXPECT_EQ(GetUartTxAf(Uart::kUSART3, Pin::kPC10), 7);
  EXPECT_EQ(GetUartTxAf(Uart::kUSART3, Pin::kPC11), std::nullopt);

  EXPECT_EQ(GetUartRxAf(Uart::kUSART3, Pin::kPC11), 7);
  EXPECT_EQ(GetUartRxAf(Uart::kUSART3, Pin::kPC12), std::nullopt);
}

TEST(PinMapStm32Data, Uart4) {
  EXPECT_EQ(GetUartTxAf(Uart::kUART4, Pin::kPC10), 8);
  EXPECT_EQ(GetUartTxAf(Uart::kUART4, Pin::kPC11), std::nullopt);

  EXPECT_EQ(GetUartRxAf(Uart::kUART4, Pin::kPC12), 8);
  EXPECT_EQ(GetUartRxAf(Uart::kUART4, Pin::kPC11), std::nullopt);
}

TEST(PinMapStm32Data, I2c1) {
  EXPECT_EQ(GetI2cSclAf(I2c::kI2C1, Pin::kPC15), 4);
  EXPECT_EQ(GetI2cSclAf(I2c::kI2C1, Pin::kPH0), std::nullopt);

  EXPECT_EQ(GetI2cSdaAf(I2c::kI2C1, Pin::kPH0), 4);
  EXPECT_EQ(GetI2cSdaAf(I2c::kI2C1, Pin::kPH1), 5);
  EXPECT_EQ(GetI2cSdaAf(I2c::kI2C1, Pin::kPC15), std::nullopt);
}

TEST(PinMapStm32Data, Timer) {
  EXPECT_EQ(GetTimerAf(Timer::kTIM3, Pin::kPC0), 1);
  EXPECT_EQ(GetTimerAf(Timer::kTIM3, Pin::kPC1), 2);
  EXPECT_EQ(GetTimerAf(Timer::kTIM3, Pin::kPC10), std::nullopt);
}

TEST(PinMapStm32Data, StableAdcValue) {
  // The shared ADC123_COMMON block is not an ADC.
  EXPECT_EQ(magic_enum::enum_count<Adc>(), 2);
  EXPECT_EQ(static_cast<size_t>(Adc::kADC1), 1);
  EXPECT_EQ(static_cast<size_t>(Adc::kADC2), 2);
}

TEST(PinMapStm32Data, AdcChannel) {
  EXPECT_EQ(GetAdcChannel(Adc::kADC1, Pin::kPC0), 10);
  EXPECT_EQ(GetAdcChannel(Adc::kADC1, Pin::kPC1), 11);
  EXPECT_EQ(GetAdcChannel(Adc::kADC1, Pin::kPC10), std::nullopt);

  EXPECT_EQ(GetAdcChannel(Adc::kADC2, Pin::kPC0), 10);
  EXPECT_EQ(GetAdcChannel(Adc::kADC2, Pin::kPC1), std::nullopt);
}

TEST(PinMapStm32Data, StableDacValue) {
  EXPECT_EQ(magic_enum::enum_count<Dac>(), 1);
  EXPECT_EQ(static_cast<size_t>(Dac::kDAC1), 1);
}

TEST(PinMapStm32Data, DacChannel) {
  EXPECT_EQ(GetDacChannel(Dac::kDAC1, Pin::kPC0), 1);
  EXPECT_EQ(GetDacChannel(Dac::kDAC1, Pin::kPC1), 2);
  EXPECT_EQ(GetDacChannel(Dac::kDAC1, Pin::kPC10), std::nullopt);
}

}  // namespace
}  // namespace generators::pins
