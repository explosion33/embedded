#include "fw/platform/stm32f4/common/uart.h"

#include <cstddef>
#include <cstdint>

#include "fw/log/check.h"
#include "fw/os/time.h"
#include "fw/platform/stm32f4/common/ll_helpers.h"
#include "lib/status.h"
#include "lib/status_helpers.h"
#include "lib/statusor.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_usart.h"

namespace fw::platform {

namespace {

constexpr size_t kTimeoutMillis = 100;

// Waits for the predicate to return true, or times out. Returns true if
// succesfull.
template <typename Predicate>
lib::Status WaitFor(Predicate ready) {
  const size_t start = fw::os::Millis();
  while (fw::os::Millis() - start < kTimeoutMillis) {
    ASSIGN_OR_RETURN(bool res, ready());
    if (res) {
      return lib::OkStatus();
    }
  }
  return lib::InternalError(Uart::Error::kTimeout);
  ;
}
}  // namespace

Uart::Uart(const Config& config)
    : config_(config), lock_({config.tx, config.rx}) {
  USART_TypeDef* usart = internal::GetLLUsart(config.uart);
  handle_ = usart;

  const pins::Port port = pins::GetPort(config.tx);
  CHECK(pins::GetPort(config.rx) == port);

  const auto maybe_af_rx = pins::GetUartRxAf(config.uart, config.rx);
  const auto maybe_af_tx = pins::GetUartTxAf(config.uart, config.tx);
  CHECK(maybe_af_rx.has_value());
  CHECK(maybe_af_tx.has_value());
  CHECK(maybe_af_rx.value() == maybe_af_tx.value());

  LL_AHB1_GRP1_EnableClock(internal::GetLLPortClock(port));
  // USART1 and USART6 are clocked from APB2, every other uart from APB1.
  const uint8_t uart_index = static_cast<uint8_t>(config.uart);
  if (uart_index == 1 || uart_index == 6) {
    LL_APB2_GRP1_EnableClock(internal::GetLLUsartClock(config.uart));
  } else {
    LL_APB1_GRP1_EnableClock(internal::GetLLUsartClock(config.uart));
  }

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = internal::GetLLPin(pins::GetPinIndex(config.rx)) |
             internal::GetLLPin(pins::GetPinIndex(config.tx)),
      .Mode = LL_GPIO_MODE_ALTERNATE,
      .Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH,
      .OutputType = LL_GPIO_OUTPUT_PUSHPULL,
      .Pull = LL_GPIO_PULL_NO,
      .Alternate = maybe_af_rx.value(),
  };
  LL_GPIO_Init(internal::GetLLPort(port), &gpio_init);

  LL_USART_InitTypeDef usart_init = {
      .BaudRate = config.baud_rate,
      .DataWidth = LL_USART_DATAWIDTH_8B,
      .StopBits = LL_USART_STOPBITS_1,
      .Parity = LL_USART_PARITY_NONE,
      .TransferDirection = LL_USART_DIRECTION_TX_RX,
      .HardwareFlowControl = LL_USART_HWCONTROL_NONE,
      .OverSampling = LL_USART_OVERSAMPLING_16,
  };
  LL_USART_Init(usart, &usart_init);
  LL_USART_ConfigAsyncMode(usart);
  LL_USART_Enable(usart);
}

Uart::~Uart() {
  internal::ResetPin(config_.rx);
  internal::ResetPin(config_.tx);
}

lib::Status Uart::Write(std::span<const uint8_t> data) {
  USART_TypeDef* handle = static_cast<USART_TypeDef*>(handle_);

  for (size_t i = 0; i < data.size(); ++i) {
    // TXE goes high once the data register has been copied into the shift
    // register, so this is the point at which the next byte may be written.
    RETURN_IF_ERROR(WaitFor([&handle]() -> lib::StatusOr<bool> {
      return LL_USART_IsActiveFlag_TXE(handle);
    }));

    LL_USART_TransmitData8(handle, data[i]);
  }

  // Wait for the final byte to leave the shift register. Without this a caller
  // that resets or sleeps immediately after Write would truncate the output.
  RETURN_IF_ERROR(WaitFor([&handle]() -> lib::StatusOr<bool> {
    return LL_USART_IsActiveFlag_TC(handle);
  }));

  return lib::OkStatus();
}

lib::Status Uart::Read(std::span<uint8_t> data) {
  USART_TypeDef* usart = static_cast<USART_TypeDef*>(handle_);
  for (size_t i = 0; i < data.size(); i++) {
    RETURN_IF_ERROR(WaitFor([&usart]() -> lib::StatusOr<bool> {
      if (LL_USART_IsActiveFlag_ORE(usart)) {
        LL_USART_ClearFlag_ORE(usart);
        return lib::InternalError(Error::kOverrun);
      }
      return LL_USART_IsActiveFlag_RXNE(usart);
    }));

    data[i] = LL_USART_ReceiveData8(usart);
  }

  return lib::OkStatus();
}

}  // namespace fw::platform
