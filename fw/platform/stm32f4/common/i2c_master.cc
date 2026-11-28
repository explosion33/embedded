#include "fw/platform/stm32f4/common/i2c_master.h"

#include <cstdint>
#include <optional>

#include "fw/log/check.h"
#include "fw/os/critical.h"
#include "fw/os/time.h"
#include "fw/platform/common/i2c_master_interface.h"
#include "fw/platform/stm32f4/common/ll_helpers.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_i2c.h"
#include "stm32f4xx_ll_rcc.h"

namespace fw::platform {

namespace {

// Arbitrary timeout for I2C operations.
constexpr size_t kTimeoutMillis = 2;

// TODO: Move to firmare status helpers library.
#define RETURN_IF_ERROR(expr)                                \
  do {                                                       \
    if (auto _err = (expr); _err.has_value()) [[unlikely]] { \
      return _err;                                           \
    }                                                        \
  } while (false)

// Unwraps a std::optional value into its underlying type uing CHECK.
// TODO: Move to lib/
template <typename T>
constexpr T Unwrap(std::optional<T> val) {
  CHECK(val.has_value());
  return val.value();
}

// Configure the given pin for I2C output.
// TODO: Pin configuration is repeated here and in USART, probably worth it to
// expose this as a enum based configuration helper.
void ConfigurePinForI2c(pins::Pin pin, uint8_t i2c_af) {
  const pins::Port port = pins::GetPort(pin);

  LL_AHB1_GRP1_EnableClock(internal::GetLLPortClock(port));

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = internal::GetLLPin(pins::GetPinIndex(pin)),
      .Mode = LL_GPIO_MODE_ALTERNATE,
      .Speed = LL_GPIO_SPEED_FREQ_MEDIUM,
      .OutputType = LL_GPIO_OUTPUT_OPENDRAIN,
      .Pull = LL_GPIO_PULL_UP,
      .Alternate = i2c_af,
  };
  LL_GPIO_Init(internal::GetLLPort(port), &gpio_init);
}

// Resets the state of a GPIO pin.
// TODO: Move to LL helper.
void ResetPin(pins::Pin pin) {
  const pins::Port port = pins::GetPort(pin);

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = internal::GetLLPin(pins::GetPinIndex(pin)),
      .Mode = LL_GPIO_MODE_INPUT,
      .Speed = LL_GPIO_SPEED_FREQ_LOW,
      .Pull = LL_GPIO_PULL_NO,
  };
  LL_GPIO_Init(internal::GetLLPort(port), &gpio_init);
}

// Gets the LLI2c clock mask for the given i2c index.
uint32_t GetLLI2cClock(size_t idx) {
  switch (idx) {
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

// Gets the LLI2c pointer for the given i2c index.
I2C_TypeDef* GetLLI2c(size_t idx) {
  switch (idx) {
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

// Busy waits for the provided lambda condition to return true, or for an I2C
// error.
template <typename FlagFunction>
std::optional<I2cMaster::Error> BusyWait(I2C_TypeDef* handle,
                                         FlagFunction is_flag,
                                         bool wait_until_clear = false) {
  const size_t start = fw::os::Millis();
  while (true) {
    const uint32_t res = is_flag(handle);
    if (!wait_until_clear && res > 0) {
      break;
    }
    if (wait_until_clear && res == 0) {
      break;
    }
    if (LL_I2C_IsActiveFlag_AF(handle) > 0) {
      return I2cMaster::Error::kNack;
    }
    if (fw::os::Millis() - start > kTimeoutMillis) {
      return I2cMaster::Error::kTimeout;
    }
  }
  return std::nullopt;
}

}  // namespace

I2cMaster::I2cMaster(const Config& config)
    : config_(config), pin_lock_({config.scl, config.sda}) {
  LL_APB1_GRP1_EnableClock(GetLLI2cClock(static_cast<uint8_t>(config.i2c)));
  ConfigurePinForI2c(config.scl,
                     Unwrap(pins::GetI2cSclAf(config.i2c, config.scl)));
  ConfigurePinForI2c(config.sda,
                     Unwrap(pins::GetI2cSdaAf(config.i2c, config.sda)));

  LL_I2C_InitTypeDef i2c_init{
      .PeripheralMode = LL_I2C_MODE_I2C,
      .ClockSpeed = 100000,
      .DutyCycle = LL_I2C_DUTYCYCLE_2,
      .OwnAddress1 = 0x00,
      .TypeAcknowledge = LL_I2C_ACK,
      .OwnAddrSize = LL_I2C_OWNADDRESS1_7BIT,
  };
  I2C_TypeDef* handle = GetLLI2c(static_cast<uint8_t>(config.i2c));
  LL_I2C_Init(handle, &i2c_init);
  LL_I2C_Enable(handle);
  handle_ = handle;
}

I2cMaster::~I2cMaster() {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);
  LL_I2C_Disable(handle);
  LL_I2C_DeInit(handle);

  ResetPin(config_.scl);
  ResetPin(config_.sda);
}

std::optional<I2cMaster::Error> I2cMaster::CleanupError(
    std::optional<Error> error) {
  if (error.has_value()) {
    I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);
    if (error.value() == Error::kNack) {
      LL_I2C_ClearFlag_AF(handle);
    }
    LL_I2C_GenerateStopCondition(handle);
  }
  return error;
}

std::optional<I2cMaster::Error> I2cMaster::WaitForIdle() {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);
  RETURN_IF_ERROR(
      BusyWait(handle, LL_I2C_IsActiveFlag_BUSY, /*expected_set=*/true));
  return std::nullopt;
}

std::optional<I2cMaster::Error> I2cMaster::Start() {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);
  LL_I2C_GenerateStartCondition(handle);
  RETURN_IF_ERROR(CleanupError(BusyWait(handle, LL_I2C_IsActiveFlag_SB)));
  return std::nullopt;
}

std::optional<I2cMaster::Error> I2cMaster::SetAddress(uint8_t address,
                                                      bool write) {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);

  LL_I2C_TransmitData8(handle, (address << 1) | (write ? 0b0 : 0b1));

  RETURN_IF_ERROR(CleanupError(BusyWait(handle, LL_I2C_IsActiveFlag_ADDR)));
  if (write) {
    LL_I2C_ClearFlag_ADDR(handle);
  }
  return std::nullopt;
}

std::optional<I2cMaster::Error> I2cMaster::WriteData(
    std::span<const uint8_t> data, bool stop) {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);

  if (data.size() == 0) {
    if (stop) {
      LL_I2C_GenerateStopCondition(handle);
    }
    return std::nullopt;
  }

  for (const uint8_t byte : data) {
    RETURN_IF_ERROR(CleanupError(BusyWait(handle, LL_I2C_IsActiveFlag_TXE)));
    LL_I2C_TransmitData8(handle, byte);
  }

  RETURN_IF_ERROR(CleanupError(BusyWait(handle, LL_I2C_IsActiveFlag_BTF)));

  if (stop) {
    LL_I2C_GenerateStopCondition(handle);
  }
  return std::nullopt;
}

std::optional<I2cMaster::Error> I2cMaster::ReadData(std::span<uint8_t> data) {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);

  // The STM32F4 I2C peripheral has a double buffered read register. As such for
  // a 1B read we need to pre-emptively NACK the packet.

  // ACK tells the slave to send another beat, NACK tells it to stop.
  LL_I2C_AcknowledgeNextData(handle,
                             data.size() == 1 ? LL_I2C_NACK : LL_I2C_ACK);
  // Clearing the ADDR flag drops masters control of SCK and allows the slave to
  // write.
  LL_I2C_ClearFlag_ADDR(handle);

  for (size_t i = 0; i < data.size(); i++) {
    // On the last packet, NACK the data and stop the tranfer.
    if (i == data.size() - 1) {
      fw::os::CriticalSection _;
      LL_I2C_AcknowledgeNextData(handle, LL_I2C_NACK);
      LL_I2C_GenerateStopCondition(handle);
    }

    // Wait for data and read.
    RETURN_IF_ERROR(CleanupError(BusyWait(handle, LL_I2C_IsActiveFlag_RXNE)));
    data[i] = LL_I2C_ReceiveData8(handle);
  }

  return std::nullopt;
}

std::optional<I2cMaster::Error> I2cMaster::Write(
    uint8_t address, std::span<const uint8_t> data) {
  // TODO: Use GenerateBitMask
  CHECK(address <= 0x7F);
  RETURN_IF_ERROR(WaitForIdle());
  RETURN_IF_ERROR(Start());
  RETURN_IF_ERROR(SetAddress(address, /*write=*/true));
  RETURN_IF_ERROR(WriteData(data, /*stop=*/true));
  return std::nullopt;
}

std::optional<I2cMaster::Error> I2cMaster::Read(uint8_t address,
                                                std::span<uint8_t> data) {
  // TODO: Use GenerateBitMask
  CHECK(address <= 0x7F);
  CHECK(data.size() > 0);
  RETURN_IF_ERROR(WaitForIdle());
  RETURN_IF_ERROR(Start());
  RETURN_IF_ERROR(SetAddress(address, /*write=*/false));
  RETURN_IF_ERROR(ReadData(data));
  return std::nullopt;
}

std::optional<I2cMaster::Error> I2cMaster::WriteRead(
    uint8_t address, std::span<const uint8_t> write_data,
    std::span<uint8_t> read_data) {
  // TODO: Use GenerateBitMask
  CHECK(address <= 0x7F);
  CHECK(read_data.size() > 0);
  RETURN_IF_ERROR(WaitForIdle());
  RETURN_IF_ERROR(Start());
  RETURN_IF_ERROR(SetAddress(address, /*write=*/true));
  RETURN_IF_ERROR(WriteData(write_data, /*stop=*/false));
  RETURN_IF_ERROR(Start());
  RETURN_IF_ERROR(SetAddress(address, /*write=*/false));
  RETURN_IF_ERROR(ReadData(read_data));
  return std::nullopt;
}

}  // namespace fw::platform