"""Host-side checks: configuration validation and wrong-board upload prevention."""
import contextlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import keychain
import keychain_config


class UploadToolsTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.config = {"wifi": {"ssid": "Test mạng", "password": 'test"\\password'},
                       "ota": {"hostname": "mini-keychain", "password": "x" * 48},
                       "usb": {"expected_mac": "aa:bb:cc:dd:ee:ff"}}

    def tearDown(self):
        self.temp.cleanup()

    def load(self):
        (self.root / "device_secrets.json").write_text(json.dumps(self.config))
        with patch.object(keychain_config, "ROOT", self.root):
            return keychain_config.load_config()

    def test_unicode_and_escaped_wifi(self):
        self.assertEqual(self.load(), self.config)

    def test_invalid_hostname_and_short_ota_password(self):
        for field, value in (("hostname", "bad/host"), ("password", "short")):
            with self.subTest(field=field):
                original = self.config["ota"][field]
                self.config["ota"][field] = value
                with self.assertRaises(ValueError):
                    self.load()
                self.config["ota"][field] = original

    def test_ssid_byte_limit_and_nul(self):
        for value in ("é" * 17, "test\0name", ""):
            with self.subTest(value=value):
                self.config["wifi"]["ssid"] = value
                with self.assertRaises(ValueError):
                    self.load()

    def test_usb_rejects_wrong_or_missing_mac(self):
        for output in ("MAC: d0:cf:13:09:09:40\n", "No MAC found\n"):
            with self.subTest(output=output), \
                 patch.object(sys, "argv", ["keychain.py", "usb", "--port", "/dev/test"]), \
                 patch.object(keychain, "load_config", return_value=self.config), \
                 patch.object(keychain, "pio") as pio, \
                 patch.object(keychain, "packages_dir", return_value=self.root), \
                 patch.object(keychain.subprocess, "run", return_value=
                              subprocess.CompletedProcess([], 0, output, "")):
                with self.assertRaisesRegex(ValueError, "MAC does not match"):
                    keychain.main()
                # Only build was called. Upload is never called for another board.
                self.assertEqual(pio.call_args_list, [unittest.mock.call("run", "-e", keychain.ENV)])

    def test_wifi_failure_propagates_without_printing_password(self):
        class FakeEspota:
            def main(inner, args):
                self.assertIn(self.config["ota"]["password"], args)
                self.assertIn("192.0.2.1", args)
                self.assertNotIn("--debug", args)
                return 1
        output = io.StringIO()
        with patch.object(sys, "argv", ["keychain.py", "wifi", "--host", "test.local"]), \
             patch.object(keychain, "load_config", return_value=self.config), \
             patch.object(keychain, "pio"), \
             patch.object(keychain, "packages_dir", return_value=self.root), \
             patch.object(keychain.socket, "gethostbyname", return_value="192.0.2.1"), \
             patch.object(keychain, "load_tool", return_value=FakeEspota()), \
             contextlib.redirect_stdout(output):
            self.assertEqual(keychain.main(), 1)
        self.assertNotIn(self.config["ota"]["password"], output.getvalue())
        self.assertNotIn("verified", output.getvalue())


if __name__ == "__main__":
    unittest.main()
