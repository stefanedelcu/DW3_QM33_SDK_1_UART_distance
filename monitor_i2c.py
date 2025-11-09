#!/usr/bin/env python3
"""
Simple serial monitor to view I2C debug output from DWM3001CDK
"""

import serial
import sys
import time

def monitor_serial(port, baudrate=115200):
    try:
        print(f"=== I2C Debug Console Monitor ===")
        print(f"Connecting to {port} at {baudrate} baud...")
        print("Press Ctrl+C to exit")
        print("=" * 50)
        
        # Open serial connection
        ser = serial.Serial(port, baudrate, timeout=1)
        time.sleep(2)  # Give device time to start
        
        print("Connected! Monitoring I2C debug output...")
        print("Reset the device now to see startup I2C initialization!")
        print("=" * 50)
        
        while True:
            if ser.in_waiting > 0:
                # Read available data
                data = ser.read(ser.in_waiting)
                try:
                    # Decode and print
                    text = data.decode('utf-8', errors='ignore')
                    print(text, end='')
                    sys.stdout.flush()
                except:
                    # If decode fails, print as hex
                    print(f"[HEX: {data.hex()}]")
            
            time.sleep(0.01)  # Small delay to prevent busy waiting
            
    except KeyboardInterrupt:
        print("\n\nSerial monitor stopped by user.")
    except Exception as e:
        print(f"Error: {e}")
        print("Make sure the device is connected and no other programs are using the serial port.")
    finally:
        if 'ser' in locals():
            ser.close()

if __name__ == "__main__":
    # Use the debug UART port
    port = "/dev/cu.usbserial-210321A1AD02"
    monitor_serial(port)