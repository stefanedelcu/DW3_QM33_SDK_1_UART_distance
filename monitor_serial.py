#!/usr/bin/env python3
import serial
import time
import sys

try:
    # Open serial port
    ser = serial.Serial('/dev/cu.usbmodem0007602036191', 115200)
    print("✅ Connected to DWM3001CDK serial port")
    print("🔍 Waiting for data... (Press Ctrl+C to exit)")
    print("-" * 50)
    
    while True:
        if ser.in_waiting > 0:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            if line:
                timestamp = time.strftime("%H:%M:%S")
                print(f"[{timestamp}] {line}")
        time.sleep(0.01)
        
except KeyboardInterrupt:
    print("\n👋 Exiting...")
except Exception as e:
    print(f"❌ Error: {e}")
finally:
    if 'ser' in locals():
        ser.close()