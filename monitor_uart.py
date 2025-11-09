#!/usr/bin/env python3
"""
Simple UART monitor for DWM3001CDK board
"""
import serial
import sys

def main():
    try:
        # Try both possible UART devices
        uart_devices = ['/dev/cu.usbmodem0007602036191', '/dev/cu.usbserial-210321A1AD02']
        
        for device in uart_devices:
            try:
                print(f"Trying to connect to {device}...")
                ser = serial.Serial(device, 115200, timeout=1)
                print(f"Connected to {device} at 115200 baud")
                print("Monitoring UART output (Press Ctrl+C to exit):")
                print("-" * 50)
                
                while True:
                    line = ser.readline().decode('utf-8', errors='ignore').strip()
                    if line:
                        print(line)
                        
            except serial.SerialException as e:
                print(f"Could not connect to {device}: {e}")
                continue
            except Exception as e:
                print(f"Error with {device}: {e}")
                continue
                
        print("Could not connect to any UART device")
        
    except KeyboardInterrupt:
        print("\nMonitoring stopped")
        if 'ser' in locals():
            ser.close()

if __name__ == "__main__":
    main()