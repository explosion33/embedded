import pathlib
import tempfile
import unittest
from unittest import mock

from fw.tools import device_registry

_DEV_A = device_registry.Device("0671FF564971874967093908", "STMicro STLink", "nucleo_f446re")
_DEV_B = device_registry.Device("066AFF3031454D3043225321", None, "blackpill")
_DEV_C = device_registry.Device("0669FF575251717867193019", "STMicro STLink", "nucleo_f446re")
_DEV_NO_BOARD = device_registry.Device("0123456789", "No Board", None)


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
        self.assertEqual(device_registry.get_devices("nucleo_f446re"), [])
        self.assertFalse(self.storage_path.exists())

    def test_get_devices_by_board(self):
        device_registry.store_device(_DEV_A)
        device_registry.store_device(_DEV_B)
        device_registry.store_device(_DEV_C)

        self.assertEqual(device_registry.get_devices("nucleo_f446re"), [_DEV_A, _DEV_C])
        self.assertEqual(device_registry.get_devices("blackpill"), [_DEV_B])
        self.assertEqual(device_registry.get_devices("unknown_board"), [])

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

    def test_store_device_duplicate_serial_on_other_board(self):
        device_registry.store_device(_DEV_A)
        with self.assertRaises(ValueError):
            device_registry.store_device(device_registry.Device(_DEV_A.serial, None, "blackpill"))
        self.assertEqual(device_registry.get_devices(), [_DEV_A])

    def test_store_device_without_board(self):
        with self.assertRaises(ValueError):
            device_registry.store_device(_DEV_NO_BOARD)
        self.assertFalse(self.storage_path.exists())

    def test_store_device_writes_text(self):
        device_registry.store_device(_DEV_A)
        device_registry.store_device(_DEV_B)

        lines = self.storage_path.read_text().splitlines()
        self.assertEqual(len(lines), 2)
        self.assertIn('"serial": "0671FF564971874967093908"', lines[0])
        self.assertIn('"board": "blackpill"', lines[1])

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

    def test_remove_device_without_board(self):
        with self.assertRaises(ValueError):
            device_registry.remove_device(_DEV_NO_BOARD)


if __name__ == "__main__":
    unittest.main()
