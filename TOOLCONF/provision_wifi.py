#!/usr/bin/env python3
"""Create per-device SoftAP credentials as an NVS partition image for factory flashing.

The firmware (WifiStack WifiCred) reads namespace ``neo_wifi`` keys ``ssid`` and ``psk``.
Each call writes one device's NVS CSV (and, with --bin, the partition image) plus one row in
the label record file. The record file holds passphrases: keep it with factory secrets.
"""
import argparse
import csv
from pathlib import Path
import re
import secrets
import subprocess
import sys

NAMESPACE = "neo_wifi"
SSID_PREFIX = "XIAO-Camera"
ALPHABET = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ"  # Must match WifiMgr_Credentials.c.
NVS_OFFSET = "0x9000"  # Default ESP-IDF single-app partition table.
NVS_SIZE = "0x6000"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def parse_mac(text):
    digits = re.sub(r"[:\-]", "", text)
    require(re.fullmatch(r"[0-9A-Fa-f]{12}", digits), "MAC must be 12 hex digits")
    return bytes.fromhex(digits)


def default_ssid(mac, prefix=SSID_PREFIX):
    require(1 <= len(prefix) <= 27, "SSID prefix must be 1..27 characters")
    return f"{prefix}-{mac[4]:02X}{mac[5]:02X}"


def generate_password(token_bytes=secrets.token_bytes):
    raw = token_bytes(16)
    symbols = "".join(ALPHABET[byte & 0x1F] for byte in raw)
    return "-".join(symbols[index:index + 4] for index in range(0, 16, 4))


def validate(ssid, password):
    require(1 <= len(ssid.encode()) <= 32, "SSID must be 1..32 bytes")
    require(8 <= len(password) <= 63, "Passphrase must be 8..63 characters")
    require(all(0x20 <= ord(c) <= 0x7E for c in password), "Passphrase must be printable ASCII")


def nvs_csv(ssid, password):
    return ("key,type,encoding,value\n"
            f"{NAMESPACE},namespace,,\n"
            f"ssid,data,string,{ssid}\n"
            f"psk,data,string,{password}\n")


def build(args, run=subprocess.run):
    mac = parse_mac(args.mac)
    ssid = args.ssid or default_ssid(mac, args.prefix)
    password = args.password or generate_password()
    validate(ssid, password)
    require("," not in ssid and "," not in password, "Commas are not allowed in NVS CSV values")
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    stem = mac.hex().upper()
    csv_path = out / f"wifi_{stem}.csv"
    csv_path.write_text(nvs_csv(ssid, password))
    csv_path.chmod(0o600)
    result = {"mac": stem, "ssid": ssid, "password": password, "csv": str(csv_path)}
    if args.bin:
        bin_path = out / f"wifi_{stem}.bin"
        run([sys.executable, "-m", "esp_idf_nvs_partition_gen", "generate",
             str(csv_path), str(bin_path), NVS_SIZE], check=True)
        result["bin"] = str(bin_path)
    records = Path(args.records)
    new_file = not records.exists()
    with records.open("a", newline="") as handle:
        writer = csv.writer(handle)
        if new_file:
            writer.writerow(["mac", "ssid", "password"])
        writer.writerow([stem, ssid, password])
    records.chmod(0o600)
    return result


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--mac", required=True, help="Device SoftAP MAC (esptool read_mac, +1 from base)")
    parser.add_argument("--ssid", help="Override the generated <prefix>-XXXX SSID")
    parser.add_argument("--prefix", default=SSID_PREFIX)
    parser.add_argument("--password", help="Override the random passphrase (development only)")
    parser.add_argument("--out", default="_out/provisioning")
    parser.add_argument("--records", default="_out/provisioning/labels.csv")
    parser.add_argument("--bin", action="store_true",
                        help="Also build the NVS image (pip install esp-idf-nvs-partition-gen)")
    args = parser.parse_args(argv)
    try:
        result = build(args)
    except (ValueError, subprocess.CalledProcessError) as error:
        print(f"provision_wifi: {error}", file=sys.stderr)
        return 1
    print(f"{result['mac']}: SSID {result['ssid']}; files in {Path(result['csv']).parent}")
    if "bin" in result:
        print(f"Flash with: esptool.py write_flash {NVS_OFFSET} {result['bin']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
