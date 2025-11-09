#!/usr/bin/env python3
import serial
import time
import sys

def main():
    try:
        # Open serial connection
        ser = serial.Serial('/dev/cu.usbserial-210321A1AD02', 115200, timeout=1)
        print("Connected to DWM3001CDK board. Press Ctrl+C to exit.")
        print("Waiting for data...")
        
        while True:
            if ser.in_waiting > 0:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if line:
                    print(f"[{time.strftime('%H:%M:%S')}] {line}")
            time.sleep(0.01)
            
    except KeyboardInterrupt:
        print("\nExiting...")
    except Exception as e:
        print(f"Error: {e}")
    finally:
        if 'ser' in locals():
            ser.close()

if __name__ == "__main__":
    main()