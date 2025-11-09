#!/usr/bin/env python3
"""
Multi-port serial monitor for DWM3001CDK
Checks multiple possible output methods
"""

import serial
import time
import threading
import sys

def monitor_port(port_name, label, duration=20):
    """Monitor a specific port"""
    try:
        print(f"\n[{label}] Connecting to {port_name}...")
        ser = serial.Serial(port_name, 115200, timeout=1)
        print(f"[{label}] Connected! Monitoring...")
        
        start_time = time.time()
        data_received = False
        
        while time.time() - start_time < duration:
            if ser.in_waiting:
                data = ser.read(ser.in_waiting)
                if data:
                    data_received = True
                    timestamp = time.strftime("%H:%M:%S")
                    try:
                        text = data.decode('utf-8', errors='ignore')
                        if text.strip():
                            for line in text.strip().split('\n'):
                                if line.strip():
                                    print(f"[{timestamp}] [{label}] {line.strip()}")
                        else:
                            print(f"[{timestamp}] [{label}] HEX: {data.hex()}")
                    except:
                        print(f"[{timestamp}] [{label}] RAW: {data.hex()}")
            time.sleep(0.1)
        
        ser.close()
        if not data_received:
            print(f"[{label}] No data received")
        return data_received
        
    except Exception as e:
        print(f"[{label}] Error: {e}")
        return False

def main():
    print("=== DWM3001CDK Multi-Port Monitor ===")
    print("Checking multiple serial interfaces...")
    
    # Ports to check
    ports = [
        ("/dev/cu.usbmodem0007602036191", "J-Link_Debug"),
        ("/dev/cu.usbserial-210321A1AD02", "USB_Serial")
    ]
    
    threads = []
    results = {}
    
    # Start monitoring threads
    for port, label in ports:
        def monitor_wrapper(p, l):
            results[l] = monitor_port(p, l, 15)
        
        thread = threading.Thread(target=monitor_wrapper, args=(port, label))
        thread.start()
        threads.append(thread)
    
    # Wait for all threads
    for thread in threads:
        thread.join()
    
    print("\n=== SUMMARY ===")
    for port, label in ports:
        status = "✅ DATA FOUND" if results.get(label, False) else "❌ NO DATA"
        print(f"{label} ({port}): {status}")
    
    print("\nIf no data was found, the firmware is likely using RTT.")
    print("Visual check: Is LED1 on the DWM3001CDK blinking?")

if __name__ == "__main__":
    main()