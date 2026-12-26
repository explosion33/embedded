"""Connects to the device registered as a board."""

import errno
import pathlib
import time

import serial

from fw.tools import device_registry, devices, flash


def _wait_for_board(board: str, baud: int) -> tuple[device_registry.Device, serial.Serial]:
    ran = False

    def once(ran=ran):
        if ran:
            return
        ran = True
        print(f"Waiting for board f{board} to become available.")

    while True:
        # TODO: replace with a `find_devices` call and check locks on all available boards.
        device, tty = devices.find_device(board)

        try:
            out = (device, serial.Serial(tty, baud, timeout=1, exclusive=True))
            print(f"Using board '{board}': {device.serial} ({tty})")
            return out
        except serial.SerialException as exc:
            if exc.errno in (errno.EAGAIN, errno.EWOULDBLOCK):
                # Port is already held by another exclusive flock() holder
                once()
                time.sleep(0.1)
                continue
            raise


def flash_and_connect(
    binary_path: pathlib.Path, board: str, target: str, flash_address: int, baud: int
) -> serial.Serial:
    """Flashes a binary to a connected device registered as `board` and opens its console.

    The console is opened before the device is flashed, so that none of the binary's
    output is missed.

    Returns:
        The device's open console. The caller is responsible for closing it.
    """

    device, console = _wait_for_board(board, baud)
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
