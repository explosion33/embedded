#include "fw/boards/nucleo_f446re/board.h"

#include "fw/platform/stm32f4/common/clock.h"
#include "fw/platform/stm32f4/common/pin_map.h"
#include "fw/platform/stm32f4/common/power.h"
#include "fw/platform/stm32f4/common/uart.h"
#include "fw/platform/stm32f4/f446/clock.h"

namespace fw::board {

namespace {
namespace pins = fw::platform::pins;

// UART configuration for USART2 (PA2/PA3), which is wired to the STLINK virtual
// COM port.
constexpr platform::Uart::Config kConsoleUart = {
    .uart = pins::Uart::kUSART2,
    .tx = pins::Pin::kPA2,
    .rx = pins::Pin::kPA3,
    .baud_rate = BOARD_CONSOLE_BAUD,
};

// HSE 8MHz (bypass) / 4 * 96 = 192MHz VCO.
//   SYSCLK        = 192 / 6 = 32MHz
//   HCLK          = 32Mhz / 16Mhz
//   PCLK1         = 16MHz
//   PCLK2         = 16MHz
//   USB / SDIO    = 192MHz / 4 = 48MHz
constexpr platform::ClockConfig kClockConfig{
    .oscillator = platform::Oscillator::kHseBypass,
    .pll =
        platform::PllConfig{.m = 4, .n = 96, .p = platform::PllP::k6, .q = 4},
    .ahb = platform::AhbDiv::k2,
    .apb1 = platform::ApbDiv::k1,
    .apb2 = platform::ApbDiv::k1,
    .scale = platform::VoltageScale::k3,
};
static_assert(platform::ValidateClockConfig(kClockConfig));

}  // namespace

void Init() {
  (void)platform::ConfigureClocks(kClockConfig);
  platform::KeepDebugInSleep();
}

platform::Uart& Console() {
  static platform::Uart console(kConsoleUart);
  return console;
}

}  // namespace fw::board
