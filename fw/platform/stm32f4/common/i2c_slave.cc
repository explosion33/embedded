#include "fw/platform/stm32f4/common/i2c_slave.h"

#include <cstddef>
#include <cstdint>
#include <optional>

#include "fw/log/check.h"
#include "fw/os/time.h"
#include "fw/platform/common/i2c_slave_interface.h"
#include "fw/platform/stm32f4/common/ll_helpers.h"
#include "lib/status.h"
#include "lib/status_helpers.h"
#include "lib/statusor.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_i2c.h"

namespace fw::platform {

namespace {

// Arbitrary timeout for the master to clock a single byte once a transfer is
// in progress.
constexpr size_t kByteTimeoutMillis = 2;

// Unwraps a std::optional value into its underlying type uing CHECK.
// TODO: Move to lib/
template <typename T>
constexpr T Unwrap(std::optional<T> val) {
  CHECK(val.has_value());
  return val.value();
}

// Checks for, and clears, a bus error on the I2C peripheral.
lib::Status CheckBusError(I2C_TypeDef* handle) {
  if (LL_I2C_IsActiveFlag_BERR(handle) > 0) {
    LL_I2C_ClearFlag_BERR(handle);
    return lib::InternalError(I2cSlave::Error::kBusError);
  }
  return lib::OkStatus();
}

// Checks if more than `timeout_millis` have elapsed since `start_millis`.
lib::Status CheckTimeout(size_t start_millis, size_t timeout_millis) {
  if (fw::os::Millis() - start_millis > timeout_millis) {
    return lib::InternalError(I2cSlave::Error::kTimeout);
  }
  return lib::OkStatus();
}

}  // namespace

I2cSlave::I2cSlave(const Config& config)
    : config_(config), pin_lock_({config.scl, config.sda}) {
  // TODO: Use GenerateBitMask
  CHECK(config.address <= 0x7F);

  LL_APB1_GRP1_EnableClock(internal::GetLLI2cClock(config.i2c));
  internal::ConfigurePinForI2c(
      config.scl, Unwrap(pins::GetI2cSclAf(config.i2c, config.scl)));
  internal::ConfigurePinForI2c(
      config.sda, Unwrap(pins::GetI2cSdaAf(config.i2c, config.sda)));

  LL_I2C_InitTypeDef i2c_init{
      .PeripheralMode = LL_I2C_MODE_I2C,
      // The master drives the clock, but the peripheral still requires a valid
      // timing configuration.
      .ClockSpeed = 100000,
      .DutyCycle = LL_I2C_DUTYCYCLE_2,
      .OwnAddress1 = static_cast<uint32_t>(config.address) << 1,
      .TypeAcknowledge = LL_I2C_ACK,
      .OwnAddrSize = LL_I2C_OWNADDRESS1_7BIT,
  };
  I2C_TypeDef* handle = internal::GetLLI2c(config.i2c);
  LL_I2C_Init(handle, &i2c_init);
  LL_I2C_Enable(handle);
  // The ACK bit can only be set while the peripheral is enabled. It is left set
  // so that the address and all received data are ACKed.
  LL_I2C_AcknowledgeNextData(handle, LL_I2C_ACK);
  handle_ = handle;
}

I2cSlave::~I2cSlave() {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);
  LL_I2C_Disable(handle);
  LL_I2C_DeInit(handle);

  internal::ResetPin(config_.scl);
  internal::ResetPin(config_.sda);
}

lib::StatusOr<I2cSlave::Direction> I2cSlave::Listen(size_t timeout_millis) {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);

  const size_t start = fw::os::Millis();
  while (true) {
    if (LL_I2C_IsActiveFlag_ADDR(handle) > 0) {
      // SR2 is only read here, once ADDR is known to be set, as reading SR2
      // after SR1 clears ADDR even if it was set between the two reads.
      // Reading the direction clears ADDR. The peripheral then stretches the
      // clock on the first data byte until it is serviced.
      const bool transmit =
          LL_I2C_GetTransferDirection(handle) == LL_I2C_DIRECTION_WRITE;
      return transmit ? Direction::kTransmit : Direction::kReceive;
    }

    // Clean up anything left over from a previous transfer.
    if (LL_I2C_IsActiveFlag_RXNE(handle) > 0) {
      // Discard data the master sent that was never received.
      (void)LL_I2C_ReceiveData8(handle);
    }
    if (LL_I2C_IsActiveFlag_STOP(handle) > 0) {
      LL_I2C_ClearFlag_STOP(handle);
    }
    if (LL_I2C_IsActiveFlag_AF(handle) > 0) {
      LL_I2C_ClearFlag_AF(handle);
    }
    RETURN_IF_ERROR(CheckBusError(handle));
    RETURN_IF_ERROR(CheckTimeout(start, timeout_millis));
  }
}

lib::StatusOr<size_t> I2cSlave::Receive(std::span<uint8_t> data) {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);

  size_t received = 0;
  size_t start = fw::os::Millis();
  while (received < data.size()) {
    // RXNE is checked first so that data is drained before the end of the
    // transfer is handled.
    if (LL_I2C_IsActiveFlag_RXNE(handle) > 0) {
      data[received++] = LL_I2C_ReceiveData8(handle);
      start = fw::os::Millis();
      continue;
    }
    if (LL_I2C_IsActiveFlag_STOP(handle) > 0) {
      LL_I2C_ClearFlag_STOP(handle);
      break;
    }
    // A repeated start ends this transfer, ADDR is left set for `Listen`.
    if (LL_I2C_IsActiveFlag_ADDR(handle) > 0) {
      break;
    }
    RETURN_IF_ERROR(CheckBusError(handle));
    RETURN_IF_ERROR(CheckTimeout(start, kByteTimeoutMillis));
  }
  return received;
}

lib::StatusOr<size_t> I2cSlave::Transmit(std::span<const uint8_t> data) {
  I2C_TypeDef* handle = static_cast<I2C_TypeDef*>(handle_);

  // The number of bytes written to the data register. The peripheral accepts a
  // byte while the previous one is still being shifted out, so this can run
  // one ahead of what the master has actually clocked.
  size_t loaded = 0;
  size_t start = fw::os::Millis();
  while (true) {
    // The master NACKs the last byte it wants, ending the transfer.
    if (LL_I2C_IsActiveFlag_AF(handle) > 0) {
      // If TXE is clear the last loaded byte never left the data register.
      const bool unsent = loaded > 0 && LL_I2C_IsActiveFlag_TXE(handle) == 0;
      LL_I2C_ClearFlag_AF(handle);
      return unsent ? loaded - 1 : loaded;
    }
    RETURN_IF_ERROR(CheckBusError(handle));

    if (loaded < data.size()) {
      if (LL_I2C_IsActiveFlag_TXE(handle) > 0) {
        LL_I2C_TransmitData8(handle, data[loaded++]);
        start = fw::os::Millis();
        continue;
      }
    } else if (LL_I2C_IsActiveFlag_BTF(handle) > 0) {
      // All data was sent and ACKed, and the master is clocking for more. The
      // peripheral stretches the clock until more data is provided.
      return loaded;
    }

    RETURN_IF_ERROR(CheckTimeout(start, kByteTimeoutMillis));
  }
}

}  // namespace fw::platform
