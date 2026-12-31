#!/usr/bin/env python3
"""Merge ESP32-S3 bootloader, partition table, boot_app0, and app firmware into a single 0x0 factory image."""

import argparse
import glob
import os
import subprocess
import sys


def find_pio_core_dir():
    env_dir = os.environ.get("PLATFORMIO_CORE_DIR", "").strip()
    if env_dir:
        return env_dir
    return os.path.expanduser("~/.platformio")


def find_first(patterns, label):
    for pat in patterns:
        matches = sorted(glob.glob(pat, recursive=True))
        for m in matches:
            if os.path.isfile(m):
                return m
    raise FileNotFoundError(f"Could not locate {label}. Checked patterns: {patterns}")


def main():
    parser = argparse.ArgumentParser(description="Merge Grind Control ESP32-S3 binaries into a factory flash image.")
    parser.add_argument(
        "--build-dir",
        default=".pio/build/crowpanel_21_s3",
        help="PlatformIO build output directory containing bootloader.bin, partitions.bin, and firmware.bin",
    )
    parser.add_argument(
        "--out",
        required=True,
        help="Output path for the merged factory binary (e.g. dist/firmware-factory.bin)",
    )
    args = parser.parse_args()

    build_dir = os.path.abspath(args.build_dir)
    out_path = os.path.abspath(args.out)
    pio_core = find_pio_core_dir()
    pkgs_dir = os.path.join(pio_core, "packages")

    bootloader = os.path.join(build_dir, "bootloader.bin")
    partitions = os.path.join(build_dir, "partitions.bin")
    firmware = os.path.join(build_dir, "firmware.bin")

    for path, name in [(bootloader, "bootloader.bin"), (partitions, "partitions.bin"), (firmware, "firmware.bin")]:
        if not os.path.isfile(path):
            print(f"[MERGE] ERROR: Missing {name} at {path}", file=sys.stderr)
            return 1

    try:
        esptool_py = find_first(
            [os.path.join(pkgs_dir, "tool-esptoolpy*", "esptool.py")],
            "esptool.py",
        )
        boot_app0 = find_first(
            [
                os.path.join(pkgs_dir, "framework-arduinoespressif32*", "tools", "partitions", "boot_app0.bin"),
                os.path.join(pkgs_dir, "framework-arduinoespressif32*", "**", "boot_app0.bin"),
            ],
            "boot_app0.bin",
        )
    except FileNotFoundError as exc:
        print(f"[MERGE] ERROR: {exc}", file=sys.stderr)
        return 1

    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    cmd = [
        sys.executable,
        esptool_py,
        "--chip",
        "esp32s3",
        "merge_bin",
        "--flash_mode",
        "dio",
        "--flash_freq",
        "80m",
        "--flash_size",
        "16MB",
        "-o",
        out_path,
        "0x0",
        bootloader,
        "0x8000",
        partitions,
        "0xe000",
        boot_app0,
        "0x10000",
        firmware,
    ]
    print(f"[MERGE] Running: {' '.join(cmd)}")
    res = subprocess.run(cmd, check=False)
    if res.returncode != 0:
        print(f"[MERGE] ERROR: esptool merge_bin failed with exit code {res.returncode}", file=sys.stderr)
        return res.returncode

    if not os.path.isfile(out_path) or os.path.getsize(out_path) < 1_000_000:
        print(f"[MERGE] ERROR: Output image missing or too small: {out_path}", file=sys.stderr)
        return 1

    print(f"[MERGE] Created {out_path} ({os.path.getsize(out_path)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
