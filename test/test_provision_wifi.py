"""Factory SoftAP credential tooling: format parity with firmware and file outputs."""
import argparse
import csv
import importlib.util
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("provision_wifi", ROOT / "TOOLCONF/provision_wifi.py")
provision = importlib.util.module_from_spec(spec)
spec.loader.exec_module(provision)


class ProvisionWifiTests(unittest.TestCase):
    def args(self, folder, **overrides):
        values = dict(mac="24:0A:C4:12:1A:2B", ssid=None, prefix="XIAO-Camera", password=None,
                      out=str(Path(folder) / "out"), records=str(Path(folder) / "labels.csv"), bin=False)
        values.update(overrides)
        return argparse.Namespace(**values)

    def test_alphabet_matches_firmware(self):
        source = (ROOT / "WifiStack/WifiMgr/WifiMgr_Credentials.c").read_text()
        self.assertIn(f'"{provision.ALPHABET}"', source)
        self.assertEqual(len(set(provision.ALPHABET)), 32)

    def test_password_format(self):
        password = provision.generate_password(lambda n: bytes(range(n)))
        self.assertEqual(password, "2345-6789-ABCD-EFGH")
        password = provision.generate_password()
        self.assertRegex(password, r"^([2-9A-HJ-NP-Z]{4}-){3}[2-9A-HJ-NP-Z]{4}$")

    def test_ssid_from_mac(self):
        mac = provision.parse_mac("24-0a-c4-12-1a-2b")
        self.assertEqual(provision.default_ssid(mac), "XIAO-Camera-1A2B")
        with self.assertRaises(ValueError):
            provision.parse_mac("24:0A")
        with self.assertRaises(ValueError):
            provision.default_ssid(mac, "p" * 28)

    def test_build_writes_csv_and_records(self):
        with tempfile.TemporaryDirectory() as folder:
            first = provision.build(self.args(folder))
            second = provision.build(self.args(folder, mac="240AC4121A2C"))
            self.assertNotEqual(first["password"], second["password"])
            text = Path(first["csv"]).read_text()
            self.assertIn("neo_wifi,namespace,,", text)
            self.assertIn("ssid,data,string,XIAO-Camera-1A2B", text)
            self.assertIn(f"psk,data,string,{first['password']}", text)
            self.assertEqual(Path(first["csv"]).stat().st_mode & 0o077, 0)
            with open(Path(folder) / "labels.csv", newline="") as handle:
                rows = list(csv.reader(handle))
            self.assertEqual(rows[0], ["mac", "ssid", "password"])
            self.assertEqual(rows[2][1], "XIAO-Camera-1A2C")

    def test_bin_invokes_generator(self):
        calls = []
        with tempfile.TemporaryDirectory() as folder:
            result = provision.build(self.args(folder, bin=True), run=lambda c, check: calls.append(c))
        self.assertIn("esp_idf_nvs_partition_gen", calls[0])
        self.assertEqual(calls[0][-1], provision.NVS_SIZE)
        self.assertTrue(result["bin"].endswith("wifi_240AC4121A2B.bin"))

    def test_rejects_bad_values(self):
        with tempfile.TemporaryDirectory() as folder:
            for overrides in ({"password": "short"}, {"password": "has,comma"},
                              {"ssid": "s" * 33}, {"password": "tab\tinside"}):
                with self.assertRaises(ValueError):
                    provision.build(self.args(folder, **overrides))


if __name__ == "__main__":
    unittest.main()
