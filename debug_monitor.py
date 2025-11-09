#!/usr/bin/env python3
"""
Simple debug monitor for DWM3001CDK UART output
Shows real-time debug messages to help identify crashes
"""
import serial
import time
import sys

def main():
    # Try to find the UART port
    uart_ports = [
        '/dev/cu.usbserial-210321A1AD02',  # Primary UART
        '/dev/cu.usbmodem0007602036191'    # J-Link UART
    ]
    
    ser = None
    for port in uart_ports:
        try:
            ser = serial.Serial(port, 115200, timeout=1)
            print(f"✅ Connected to {port} at 115200 baud")
            break
        except:
            continue
    
    if ser is None:
        print("❌ Could not find UART port")
        return
    
    print("🔍 Monitoring debug output... (Ctrl+C to exit)")
    print("=" * 60)
    
    try:
        while True:
            if ser.in_waiting > 0:
                line = ser.readline().decode('ascii', errors='ignore').strip()
                if line:
                    timestamp = time.strftime("%H:%M:%S")
                    print(f"[{timestamp}] {line}")
            time.sleep(0.01)
    except KeyboardInterrupt:
        print("\n👋 Monitoring stopped")
    finally:
        ser.close()

if __name__ == "__main__":
    main()