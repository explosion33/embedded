import dataclasses
import pathlib

import usb.core


@dataclasses.dataclass
class Device:
    """Struct containing the data for a USB device."""

    vid: int
    pid: int
    tty: str
    name: str | None


def _get_ttys() -> list[Device]:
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

            devices.append(Device(vid, pid, f"/dev/{tty.name}", None))
            break

    return devices


def _apply_names(devices: list[Device]) -> None:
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


def get_devices() -> list[Device]:
    """Gets the connected `Device`s."""
    ttys = _get_ttys()
    _apply_names(ttys)
    return ttys


if __name__ == "__main__":
    print(get_devices())
