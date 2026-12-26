"""Facts about the nucleo_f446re board, shared by its build rules and host tools."""

BOARD = struct(
    # The part name the flasher programs.
    target = "stm32f446re",
    # The address the flasher writes an app's .bin to. Must match the start of FLASH
    # in the board's linker script.
    flash_address = 0x08000000,
    # The frequency of the external high speed oscillator, in Hz.
    hse_hz = 8000000,
    # The baud rate of the console UART.
    console_baud = 115200,
)
