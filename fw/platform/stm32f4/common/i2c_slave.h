#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "fw/platform/common/i2c_slave_interface.h"
#include "fw/platform/common/pin_lock.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "lib/statusor.h"

namespace fw::platform {

// I2C driver for a slave device.
class I2cSlave : public I2cSlaveInterface {
 public:
  // Configuration for this I2C Peripheral.
  struct Config {
    pins::I2c i2c;
    pins::Pin sda;
    pins::Pin scl;
    // The 7b address this device responds to.
    uint8_t address;
  };

  I2cSlave(const Config& config);
  ~I2cSlave();

  lib::StatusOr<Direction> Listen(size_t timeout_millis) override;
  lib::StatusOr<size_t> Receive(std::span<uint8_t> data) override;
  lib::StatusOr<size_t> Transmit(std::span<const uint8_t> data) override;

 private:
  // The configuration for this I2C peripheral.
  const Config config_;

  // Holds locks on the pins used by this I2C Interface to ensure there are
  // no pin conflicts.
  PinLock<pins::Pin>::Lock pin_lock_;

  // Type erased I2C handle.
  void* handle_;
};

}  // namespace fw::platform
