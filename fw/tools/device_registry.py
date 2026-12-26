"""Persistent registry of known `Device`s, stored as text next to this file."""

import dataclasses
import json
import pathlib


@dataclasses.dataclass
class Device:
    """Struct containing the data for a USB device."""

    serial: str
    name: str | None
    board: str | None


# Resolved so that the registry lands in the source tree rather than in a bazel runfiles
# directory, which is discarded between builds.
_STORAGE_PATH = pathlib.Path(__file__).resolve().parent / "device_registry.txt"


def _write_devices(devices: list[Device]) -> None:
    """Overwrites the registry with `devices`, one JSON object per line."""
    lines = [json.dumps(dataclasses.asdict(dev)) for dev in devices]
    _STORAGE_PATH.write_text("".join(f"{line}\n" for line in lines))


def get_devices(board: str | None = None) -> list[Device]:
    """Gets the `Device`s in the registry.

    Args:
      board: If provided, only the devices registered to this board are returned.
    """
    if not _STORAGE_PATH.exists():
        return []
    devices = [
        Device(**json.loads(line)) for line in _STORAGE_PATH.read_text().splitlines() if line
    ]
    if board is None:
        return devices
    return [dev for dev in devices if dev.board == board]


def store_device(device: Device) -> None:
    """Adds `device` to the registry."""
    if device.board is None:
        raise ValueError(f"Cannot store a device without a board: {device}")
    devices = get_devices()
    if any(dev.serial == device.serial for dev in devices):
        raise ValueError(f"Device is already stored: {device}")
    devices.append(device)
    _write_devices(devices)


def remove_device(device: Device) -> None:
    """Removes the device with the same serial number as `device` from the registry."""
    if device.board is None:
        raise ValueError(f"Cannot remove a device without a board: {device}")
    devices = get_devices()
    remaining = [dev for dev in devices if dev.serial != device.serial]
    if len(remaining) == len(devices):
        raise ValueError(f"Device is not stored: {device}")
    _write_devices(remaining)
