#!/usr/bin/env python3
"""
PocketMiner - Post-build script to merge binaries
Based on SparkMiner's approach with improvements
"""

import os
import sys
import subprocess
import shutil
from pathlib import Path


def find_esp_tool():
    """Find esptool.py in the system"""
    try:
        result = subprocess.run(
            ["python", "-c", "import esptool; print(esptool.__file__)"],
            capture_output=True,
            text=True,
        )
        if result.returncode == 0:
            return "python"
    except:
        pass

    # Try to find esptool.py directly
    esptool_path = shutil.which("esptool.py")
    if esptool_path:
        return esptool_path

    # Check in platformio packages
    pio_home = os.path.expanduser("~/.platformio")
    esptool_paths = [
        f"{pio_home}/penv/bin/esptool.py",
        f"{pio_home}/packages/tool-esptoolpy/esptool.py",
    ]

    for path in esptool_paths:
        if os.path.exists(path):
            return path

    return None


def merge_binaries(env_name):
    """Merge bootloader, partition table, and application binaries"""

    # Build paths
    build_dir = Path(f".pio/build/{env_name}")
    if not build_dir.exists():
        print(f"Build directory not found: {build_dir}")
        return False

    # Find binaries
    bootloader = build_dir / "bootloader.bin"
    partitions = build_dir / "partitions.bin"
    app_bin = build_dir / "pocketminer.bin"  # Will be renamed from .ino.bin

    # Find the actual application binary
    for bin_file in build_dir.glob("*.ino.bin"):
        app_bin = bin_file
        break

    if not all([bootloader.exists(), partitions.exists(), app_bin.exists()]):
        print(f"Missing binaries for {env_name}:")
        print(f"  Bootloader: {bootloader.exists()}")
        print(f"  Partitions: {partitions.exists()}")
        print(f"  App: {app_bin.exists()}")
        return False

    # Output directory
    output_dir = Path("firmware")
    output_dir.mkdir(exist_ok=True)

    # Create merged binary name
    device_name = {
        "cyd_2432s028": "CYD-2432S028",
        "lilygo_tdisplay_s3": "LilyGO-T-Display-S3",
        "m5stickc_plus2": "M5StickC-Plus2",
        "esp32_geek": "ESP32-Geek",
    }.get(env_name, env_name.upper())

    output_file = output_dir / f"PocketMiner-{device_name}.bin"

    # Find esptool
    esptool_cmd = find_esp_tool()
    if not esptool_cmd:
        print("ERROR: esptool.py not found!")
        return False

    # Build merge command
    if esptool_cmd == "python":
        cmd = [
            "python",
            "-m",
            "esptool",
            "--chip",
            "esp32",
            "merge_bin",
            "-o",
            str(output_file),
            "--flash_mode",
            "dio",
            "--flash_freq",
            "40m",
            "--flash_size",
            "4MB",
            "0x1000",
            str(bootloader),
            "0x8000",
            str(partitions),
            "0x10000",
            str(app_bin),
        ]
    else:
        cmd = [
            esptool_cmd,
            "--chip",
            "esp32",
            "merge_bin",
            "-o",
            str(output_file),
            "--flash_mode",
            "dio",
            "--flash_freq",
            "40m",
            "--flash_size",
            "4MB",
            "0x1000",
            str(bootloader),
            "0x8000",
            str(partitions),
            "0x10000",
            str(app_bin),
        ]

    print(f"Merging binaries for {env_name}...")
    try:
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode == 0:
            print(f"✓ Created {output_file}")

            # Also create upgrade-only binary (just app)
            upgrade_file = output_dir / f"PocketMiner-{device_name}-Upgrade.bin"
            shutil.copy2(app_bin, upgrade_file)
            print(f"✓ Created {upgrade_file}")
            return True
        else:
            print(f"ERROR: {result.stderr}")
            return False

    except Exception as e:
        print(f"ERROR: {e}")
        return False


def main():
    """Main entry point"""
    import sys

    # Get environment name from command line or default to first
    if len(sys.argv) > 1:
        env_names = sys.argv[1:]
    else:
        env_names = ["cyd_2432s028"]  # Default

    print("PocketMiner - Binary Merger")
    print("=" * 40)

    success_count = 0
    for env_name in env_names:
        if merge_binaries(env_name):
            success_count += 1

    print("=" * 40)
    print(f"Completed: {success_count}/{len(env_names)} builds")

    return 0 if success_count == len(env_names) else 1


if __name__ == "__main__":
    sys.exit(main())
