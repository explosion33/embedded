import pathlib

import simple_term_menu
import usb.core

from fw.tools import device_registry


def _get_ttys() -> list[device_registry.Device]:
    """Gets TTY USB devices by walking the sys file path."""
    devices = []

    for tty in pathlib.Path("/sys/class/tty").iterdir():
        device_path = tty / "device"

        if not device_path.exists():
            continue

        current = device_path.resolve()
        for parent in [current, *current.parents]:
            vid_path = parent / "idVendor"
            pid_path = parent / "idProduct"
            bus_path = parent / "busnum"
            dev_path = parent / "devnum"

            if not all(p.exists() for p in (vid_path, pid_path, bus_path, dev_path)):
                continue

            vid = int(vid_path.read_text().strip(), 16)
            pid = int(pid_path.read_text().strip(), 16)

            devices.append(device_registry.Device(vid, pid, f"/dev/{tty.name}", None, None))
            break

    return devices


def _apply_names(devices: list[device_registry.Device]) -> None:
    """Applies manufacturer / product names to devices if available."""
    mapping: dict[tuple[int, int], str] = {}
    for dev in usb.core.find(find_all=True) or []:
        if not isinstance(dev, usb.core.Device):
            continue
        try:
            man = dev.manufacturer
        except ValueError:
            continue

        try:
            product = dev.product
        except ValueError:
            continue

        mapping[(dev.idVendor, dev.idProduct)] = f"{man} {product}"  # pyright: ignore[reportAttributeAccessIssue]

    for dev in devices:
        if (dev.vid, dev.pid) in mapping:
            dev.name = mapping[(dev.vid, dev.pid)]


def get_devices() -> list[device_registry.Device]:
    """Gets the connected `Device`s."""
    ttys = _get_ttys()
    _apply_names(ttys)
    return ttys


def get_device_target() -> str | None:
    """Prompts the user via terminal for a device target name."""
    try:
        raw = input("Enter Device Name: ").strip()
    except KeyboardInterrupt, EOFError:
        return None
    if not raw:
        return None
    return raw


def main():
    while True:
        all_devices = get_devices()
        configured = device_registry.get_devices()
        unconfigured = []

        for dev in all_devices:
            if not configured:
                unconfigured.append(dev)
                continue
            for other in configured:
                if dev.pid == other.pid and dev.vid == other.vid:
                    continue
                unconfigured.append(dev)

        actions = [f'{dev.vid:04X}:{dev.pid:04X} "{dev.name}" ({dev.tty})' for dev in unconfigured]
        actions.append("── Existing Devices ──")
        existing_index = len(unconfigured)
        actions.extend(
            [
                f'{dev.target}: {dev.vid:04X}:{dev.pid:04X} "{dev.name}" ({dev.tty})'
                for dev in configured
            ]
        )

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
        else:
            device = unconfigured[index]
            device.target = get_device_target()
            device_registry.store_device(device)


if __name__ == "__main__":
    main()
