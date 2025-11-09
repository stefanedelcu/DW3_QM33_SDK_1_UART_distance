#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (c) 2024 Qorvo US, Inc.
# SPDX-License-Identifier: LicenseRef-QORVO-2

"""
Quick flash script for nRF52840 with QANI firmware
Usage: python3 quick_flash_nrf52840.py
"""

import os
import sys
import subprocess

def main():
    # Default paths and settings for nRF52840
    firmware_path = "/Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/BuildOutput/QANI/FreeRTOS/DWM3001CDK/Debug/DWM3001CDK-QANI-FreeRTOS.hex"
    cpu = "nrf52840"
    
    # Check if firmware exists
    if not os.path.exists(firmware_path):
        print(f"Error: Firmware file not found at {firmware_path}")
        print("Please build the firmware first using the 'Build the firmware' task.")
        sys.exit(1)
    
    # Run the flash script
    script_dir = os.path.dirname(os.path.abspath(__file__))
    flash_script = os.path.join(script_dir, "flash_target.py")
    
    try:
        subprocess.run([sys.executable, flash_script, firmware_path, cpu], check=True)
        print("✅ Firmware successfully flashed to nRF52840!")
    except subprocess.CalledProcessError as e:
        print(f"❌ Flash failed with error code {e.returncode}")
        sys.exit(1)
    except Exception as e:
        print(f"❌ Unexpected error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()