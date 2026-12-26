import pathlib

import click
import simple_term_menu
import usb.core

from fw.tools import device_registry


def _get_ttys() -> dict[str, str]:
    """Gets the TTY of each connected USB device, keyed by the device's USB serial number.

    Walks the sys file path. Devices which do not report a serial number are skipped,
    since they cannot be told apart from another unit of the same model.
    """
    ttys: dict[str, str] = {}

    for tty in sorted(pathlib.Path("/sys/class/tty").iterdir()):
        device_path = tty / "device"

        if not device_path.exists():
            continue

        current = device_path.resolve()
        for parent in [current, *current.parents]:
            # Only the USB device's own directory has these, not its interfaces.
            if not all((parent / p).exists() for p in ("busnum", "devnum")):
                continue

            serial_path = parent / "serial"
            if serial_path.exists():
                # A device can expose several TTYs, keep the first.
                ttys.setdefault(serial_path.read_text().strip(), f"/dev/{tty.name}")
            break

    return ttys


def _get_names() -> dict[str, str]:
    """Gets the manufacturer / product name of each connected USB device, keyed by serial."""
    names: dict[str, str] = {}
    for dev in usb.core.find(find_all=True) or []:
        if not isinstance(dev, usb.core.Device):
            continue
        try:
            serial = dev.serial_number
            man = dev.manufacturer
            product = dev.product
        except ValueError:
            continue
        if serial is None:
            continue

        names[serial] = f"{man} {product}"

    return names


def get_tty(serial: str) -> str | None:
    """Gets the TTY currently assigned to the connected device with the provided serial number."""
    return _get_ttys().get(serial)


def get_devices() -> list[device_registry.Device]:
    """Gets the connected `Device`s."""
    names = _get_names()
    return [device_registry.Device(serial, names.get(serial), None) for serial in _get_ttys()]


def find_device(board: str) -> tuple[device_registry.Device, str]:
    """Finds a connected device registered to `board`.

    Returns:
        The first connected device registered to `board`, and its current TTY.

    Raises:
        ValueError: If no device is registered to `board`, or none of them are connected.
    """
    registered = device_registry.get_devices(board)
    if not registered:
        raise ValueError(
            f"No device is registered as board '{board}'. "
            "Register one with: bazel run //fw/tools:devices"
        )

    ttys = _get_ttys()
    for device in registered:
        if device.serial in ttys:
            return device, ttys[device.serial]

    serials = ", ".join(device.serial for device in registered)
    raise ValueError(
        f"No device registered as board '{board}' is connected. Registered serials: {serials}"
    )


def get_device_board(device: device_registry.Device, boards: list[str]) -> str | None:
    """Prompts the user via terminal for which of `boards` the device is."""
    menu = simple_term_menu.TerminalMenu(
        boards,
        title=f'Select the board for {device.serial} "{device.name}"',
        status_bar="[Enter] Select Board    [Esc] cancel",
        clear_screen=True,
    )
    index = menu.show()
    if not isinstance(index, int):
        return None
    return boards[index]


def _describe(device: device_registry.Device, ttys: dict[str, str]) -> str:
    """Gets the menu text for a device, including its TTY if it is connected."""
    tty = ttys.get(device.serial, "not connected")
    return f'{device.serial} "{device.name}" ({tty})'


@click.command()
@click.option(
    "--board",
    "boards",
    multiple=True,
    required=True,
    help="A board that a device can be registered as. Can be provided multiple times.",
)
def main(boards: tuple[str, ...]):
    while True:
        ttys = _get_ttys()
        configured = device_registry.get_devices()
        configured_serials = {dev.serial for dev in configured}
        unconfigured = [dev for dev in get_devices() if dev.serial not in configured_serials]

        actions = [_describe(dev, ttys) for dev in unconfigured]
        actions.append("── Existing Devices ──")
        existing_index = len(unconfigured)
        actions.extend([f"{dev.board}: {_describe(dev, ttys)}" for dev in configured])

        def get_status(
            selected: str,
            actions: list[str] = actions,
            existing_index: int = existing_index,
        ) -> str:
            for i, entry in enumerate(actions):
                if selected != entry:
                    continue
                if i > existing_index:
                    return "[Enter] Remove Device   [Esc] quit"
                return "[Enter] Add Device      [Esc] quit"
            raise ValueError(f"Could not find selected item: '{selected}'")

        menu = simple_term_menu.TerminalMenu(
            actions,
            title="Embedded Device Manager",
            status_bar=get_status,
            clear_screen=True,
        )
        menu._view._skip_indices.append(existing_index)

        # `show` returns a tuple for multi-select menus, which this is not.
        index = menu.show()
        if not isinstance(index, int):
            break

        if index > existing_index:
            device_registry.remove_device(configured[index - existing_index - 1])
            continue

        device = unconfigured[index]
        device.board = get_device_board(device, list(boards))
        if device.board is None:
            continue
        device_registry.store_device(device)


if __name__ == "__main__":
    main()
