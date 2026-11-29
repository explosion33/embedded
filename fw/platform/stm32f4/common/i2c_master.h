#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "fw/platform/common/i2c_master_interface.h"
#include "fw/platform/common/pin_lock.h"
#include "fw/platform/stm32f4/common/pin_map.h"

namespace fw::platform {

// I2C driver for the master device.
class I2cMaster : public I2cMasterInterface {
 public:
  // Configuration for this I2C Peripheral.
  struct Config {
    pins::I2c i2c;
    pins::Pin sda;
    pins::Pin scl;
  };

  I2cMaster(const Config& config);
  ~I2cMaster();

  std::optional<Error> Write(uint8_t address,
                             std::span<const uint8_t> data) override;
  std::optional<Error> Read(uint8_t address, std::span<uint8_t> data) override;
  std::optional<Error> WriteRead(uint8_t address,
                                 std::span<const uint8_t> write_data,
                                 std::span<uint8_t> read_data) override;

 private:
  // Waits for the I2C peripheral to become Idle.
  std::optional<Error> WaitForIdle();

  // Issues a START condition on the I2C bus.
  std::optional<Error> Start();

  // Transmits the address with the provided operation flag onto the bus.
  std::optional<Error> SetAddress(uint8_t address, bool write);

  // Performs a write operation with no start / stop.
  std::optional<Error> WriteData(std::span<const uint8_t> data, bool stop);

  // Performs a read operation with no start / stop.
  std::optional<Error> ReadData(std::span<uint8_t> data);

  // Cleans up and forwards an error if any.
  std::optional<Error> CleanupError(std::optional<Error> error);

  // The configuration for this I2C peripheral.
  const Config config_;

  // Holds locks on the pins used by this I2C Interface to ensure there are
  // no pin conflicts.
  PinLock<pins::Pin>::Lock pin_lock_;

  // Type erased I2C handle.
  void* handle_;
};

}  // namespace fw::platform