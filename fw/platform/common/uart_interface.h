#pragma once

#include <span>
#include <string_view>

#include "lib/status.h"
namespace fw::platform {

// defines the interface for interacting with a uart peripheral.
class UartInterface {
 public:
  // Write the provided data to the Uart interface. Blocking.
  virtual lib::Status Write(std::span<const uint8_t> data) = 0;

  // Write the provided data to the Uart interface. Blocking.
  virtual lib::Status Write(std::string_view data) = 0;

  // Reads into the provided span. Blocking.
  virtual lib::Status Read(std::span<uint8_t> data) = 0;
};
}  // namespace fw::platform