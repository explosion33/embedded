import pathlib
import tempfile
import unittest
from unittest import mock

from fw.tools import device_registry

_DEV_A = device_registry.Device(0x0483, 0x374B, "/dev/ttyACM0", "STMicro STLink", "stm32f4")
_DEV_B = device_registry.Device(0x1234, 0xABCD, "/dev/ttyUSB1", None, "stm32h7")
_DEV_NO_TARGET = device_registry.Device(0x1234, 0xABCD, "/dev/ttyUSB2", "No Target", None)


class TestDeviceRegistry(unittest.TestCase):
    def setUp(self):
        temp_dir = tempfile.TemporaryDirectory()
        self.addCleanup(temp_dir.cleanup)
        self.storage_path = pathlib.Path(temp_dir.name) / "device_registry.txt"

        patcher = mock.patch.object(device_registry, "_STORAGE_PATH", self.storage_path)
        patcher.start()
        self.addCleanup(patcher.stop)

    def test_get_devices_without_storage_file(self):
        self.assertEqual(device_registry.get_devices(), [])
        self.assertFalse(self.storage_path.exists())

    def test_store_device(self):
        device_registry.store_device(_DEV_A)
        self.assertEqual(device_registry.get_devices(), [_DEV_A])

        device_registry.store_device(_DEV_B)
        self.assertEqual(device_registry.get_devices(), [_DEV_A, _DEV_B])

    def test_store_device_duplicate(self):
        device_registry.store_device(_DEV_A)
        with self.assertRaises(ValueError):
            device_registry.store_device(_DEV_A)
        self.assertEqual(device_registry.get_devices(), [_DEV_A])

    def test_store_device_without_target(self):
        with self.assertRaises(ValueError):
            device_registry.store_device(_DEV_NO_TARGET)
        self.assertFalse(self.storage_path.exists())

    def test_store_device_writes_text(self):
        device_registry.store_device(_DEV_A)
        device_registry.store_device(_DEV_B)

        lines = self.storage_path.read_text().splitlines()
        self.assertEqual(len(lines), 2)
        self.assertIn('"tty": "/dev/ttyACM0"', lines[0])
        self.assertIn('"target": "stm32h7"', lines[1])

    def test_remove_device(self):
        device_registry.store_device(_DEV_A)
        device_registry.store_device(_DEV_B)

        device_registry.remove_device(_DEV_A)
        self.assertEqual(device_registry.get_devices(), [_DEV_B])

        device_registry.remove_device(_DEV_B)
        self.assertEqual(device_registry.get_devices(), [])

    def test_remove_device_not_stored(self):
        device_registry.store_device(_DEV_A)
        with self.assertRaises(ValueError):
            device_registry.remove_device(_DEV_B)
        self.assertEqual(device_registry.get_devices(), [_DEV_A])

    def test_remove_device_without_storage_file(self):
        with self.assertRaises(ValueError):
            device_registry.remove_device(_DEV_A)
        self.assertFalse(self.storage_path.exists())

    def test_remove_device_without_target(self):
        with self.assertRaises(ValueError):
            device_registry.remove_device(_DEV_NO_TARGET)


if __name__ == "__main__":
    unittest.main()
