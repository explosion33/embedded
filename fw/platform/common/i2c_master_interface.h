#pragma once

#include <cstdint>
#include <optional>
#include <span>
namespace fw::platform {

// Interface for I2C Master functionality.
class I2cMasterInterface {
 public:
  // TODO: Replace error format with a common firmwrae error / status class.
  enum class Error {
    kTimeout,
    kNack,
  };

  // Writes `data` to the 7b I2C `address`.
  virtual std::optional<Error> Write(uint8_t address,
                                     std::span<const uint8_t> data) = 0;

  // Reads data into `data` from the 7b I2C `address`.
  virtual std::optional<Error> Read(uint8_t address,
                                    std::span<uint8_t> data) = 0;

  // Writes `write_data` and then reads data into `read_data` to the 7b address
  // I2C `address`, issuing a repeated start.
  virtual std::optional<Error> WriteRead(uint8_t address,
                                         std::span<const uint8_t> write_data,
                                         std::span<uint8_t> read_data) = 0;
};

}  // namespace fw::platform