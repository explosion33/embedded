"""Persistent registry of known `Device`s, stored as text next to this file."""

import dataclasses
import json
import pathlib


@dataclasses.dataclass
class Device:
    """Struct containing the data for a USB device."""

    vid: int
    pid: int
    tty: str
    name: str | None
    target: str | None


# Resolved so that the registry lands in the source tree rather than in a bazel runfiles
# directory, which is discarded between builds.
_STORAGE_PATH = pathlib.Path(__file__).resolve().parent / "device_registry.txt"


def _write_devices(devices: list[Device]) -> None:
    """Overwrites the registry with `devices`, one JSON object per line."""
    lines = [json.dumps(dataclasses.asdict(dev)) for dev in devices]
    _STORAGE_PATH.write_text("".join(f"{line}\n" for line in lines))


def get_devices() -> list[Device]:
    """Gets all `Device`s in the registry."""
    if not _STORAGE_PATH.exists():
        return []
    return [Device(**json.loads(line)) for line in _STORAGE_PATH.read_text().splitlines() if line]


def store_device(device: Device) -> None:
    """Adds `device` to the registry."""
    if device.target is None:
        raise ValueError(f"Cannot store a device without a target: {device}")
    devices = get_devices()
    if device in devices:
        raise ValueError(f"Device is already stored: {device}")
    devices.append(device)
    _write_devices(devices)


def remove_device(device: Device) -> None:
    """Removes `device` from the registry."""
    if device.target is None:
        raise ValueError(f"Cannot remove a device without a target: {device}")
    devices = get_devices()
    if device not in devices:
        raise ValueError(f"Device is not stored: {device}")
    devices.remove(device)
    _write_devices(devices)
