"""Run with the project's Python environment. No hardware or network access."""
import base64
import contextlib
import io
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import sys
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import configure


class ConfigTest(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.file = self.root / "secrets.yaml"
        self.networks = self.root / "networks.yaml"
        self.enterContext(patch.object(configure, "__file__", str(self.root / "tools/configure.py")))
        self.enterContext(patch.object(sys.stdin, "isatty", return_value=True))
        self.output = self.enterContext(contextlib.redirect_stdout(io.StringIO()))

    def create(self, ssid=""):
        with patch.object(sys, "argv", ["configure.py"]), patch("builtins.input", return_value=ssid), \
                patch.object(configure.getpass, "getpass", return_value="example # secret"):
            configure.main()
        values = yaml.safe_load(self.file.read_text())
        self.assertNotEqual(values["ota_encryption_key"], values["api_encryption_key"])
        for name in ("ota_encryption_key", "api_encryption_key"):
            self.assertEqual(len(base64.b64decode(values[name], validate=True)), 32)
        for value in values.values():
            self.assertNotIn(value, self.output.getvalue())
        return values

    def test_direct_mode(self):
        values = self.create()
        self.assertNotIn("wifi_ssid", values)
        self.assertEqual(yaml.safe_load(self.networks.read_text()), [])
        with self.assertRaises(SystemExit):
            self.create()
        self.assertEqual(values, yaml.safe_load(self.file.read_text()))

    def test_local_network(self):
        values = self.create("Example # 1")
        self.assertEqual(values["wifi_ssid"], "Example # 1")
        self.assertIn("!secret wifi_password", self.networks.read_text())

    def test_legacy_update_once(self):
        old = b'# Keep this comment\nweb_password: example\naccess_point_password: test'
        self.file.write_bytes(old)
        configure.add_ota_key(self.file)
        updated = self.file.read_bytes()
        self.assertTrue(updated.startswith(old))
        self.assertIn("ota_encryption_key", yaml.safe_load(updated))
        configure.add_ota_key(self.file)
        self.assertEqual(updated, self.file.read_bytes())

    def test_refuse_malformed_input(self):
        self.file.write_bytes(b'web_password: [bad')
        with self.assertRaises(SystemExit):
            configure.add_ota_key(self.file)
        self.assertEqual(self.file.read_bytes(), b'web_password: [bad')


if __name__ == "__main__":
    unittest.main()
