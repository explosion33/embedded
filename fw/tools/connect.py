"""Connects to the device registered as a board."""

import pathlib

import serial

from fw.tools import devices, flash


def flash_and_connect(
    binary_path: pathlib.Path, board: str, target: str, flash_address: int, baud: int
) -> serial.Serial:
    """Flashes a binary to a connected device registered as `board` and opens its console.

    The console is opened before the device is flashed, so that none of the binary's
    output is missed.

    Returns:
        The device's open console. The caller is responsible for closing it.
    """
    device, tty = devices.find_device(board)
    print(f"Using board '{board}': {device.serial} ({tty})")

    console = serial.Serial(tty, baud, timeout=1, exclusive=True)
    try:
        # The binary previously on the target may still be running (and printing) until
        # the flasher halts it. Drop anything it sent once the target is halted, so only
        # the new binary's output is read.
        # The device's debug probe reports the same serial number as its uid.
        flash.flash_from(
            binary_path,
            target,
            device.serial,
            flash_address,
            before_reset=console.reset_input_buffer,
        )
    except BaseException:
        console.close()
        raise
    return console
