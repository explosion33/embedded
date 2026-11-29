#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "lib/statusor.h"

namespace fw::platform {

// Interface for I2C Slave functionality.
class I2cSlaveInterface {
 public:
  enum class Error {
    kTimeout,
    kBusError,
  };

  // The direction of a transfer, from the perspective of this device.
  enum class Direction {
    // This device should receive data from master.
    kReceive,
    // This device should transmit data to master.
    kTransmit,
  };

  // Waits up to `timeout_millis` for the master to address this device.
  // Returning the direction of transfer the master requested.
  virtual lib::StatusOr<Direction> Listen(size_t timeout_millis) = 0;

  // Receives data from master into `data`, until `data` is full or the master
  // ends the transfer. Returns the number of bytes received.
  virtual lib::StatusOr<size_t> Receive(std::span<uint8_t> data) = 0;

  // Transmits `data` to master until all of `data` is sent, or the master ends
  // the transfer. Returns the number of bytes sent.
  virtual lib::StatusOr<size_t> Transmit(std::span<const uint8_t> data) = 0;
};

}  // namespace fw::platform
