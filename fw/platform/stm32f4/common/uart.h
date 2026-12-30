#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "fw/platform/common/pin_lock.h"
#include "fw/platform/common/uart_interface.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "lib/status.h"

namespace fw::platform {

// Creates a uart for an stm32f4 MCU.
// TODO: Expose more uart construction and runtime configuration as needed.
class Uart : public UartInterface {
 public:
  enum class Error : uint8_t {
    kOverrun,
    kTimeout,
  };

  // Configuration for one uart peripheral.
  struct Config {
    pins::Uart uart;
    pins::Pin tx;
    pins::Pin rx;
    uint32_t baud_rate;
  };

  // Configures Uart with the provided config.
  explicit Uart(const Config& config);

  ~Uart();

  lib::Status Write(std::span<const uint8_t> data) override;
  lib::Status Write(std::string_view data) override {
    return Write(std::span<const uint8_t>(
        reinterpret_cast<const uint8_t*>(data.data()), data.size()));
  }

  lib::Status Read(std::span<uint8_t> data) override;

 private:
  // Type erased usart handle.
  void* handle_;

  // The configuration for this Uart instance.
  Config config_;

  // The pin lock for this UARTs pins.
  PinLock<pins::Pin>::Lock lock_;
};

}  // namespace fw::platform
