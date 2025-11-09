#!/usr/bin/env python3
"""
Debug Serial Monitor for DWM3001CDK Hardware UART
Connects to P0.19 (TX) / P0.15 (RX) at 115200 baud

Usage: python3 debug_serial_monitor.py
"""

import serial
import time
import sys
import glob

def find_serial_ports():
    """Find available serial ports on macOS"""
    # Check for common DWM3001CDK UART ports
    possible_ports = glob.glob('/dev/cu.usbmodem*') + glob.glob('/dev/cu.usbserial*')
    
    if not possible_ports:
        print("❌ No serial ports found")
        print("Available ports:")
        import subprocess
        result = subprocess.run(['ls', '/dev/cu.*'], capture_output=True, text=True, shell=True)
        print(result.stdout)
        return None
    
    print("📱 Available serial ports:")
    for i, port in enumerate(possible_ports):
        print(f"  {i+1}. {port}")
    
    # For DWM3001CDK with J-Link, typically the usbmodem port is the debug UART
    modem_ports = [p for p in possible_ports if 'usbmodem' in p]
    if modem_ports:
        return modem_ports[0]  # Return first modem port
    else:
        return possible_ports[0]  # Return first available port

def main():
    print("🔧 DWM3001CDK Debug UART Monitor")
    print("=" * 50)
    
    # Check if port specified as argument
    if len(sys.argv) > 1:
        port = sys.argv[1]
        print(f"🔌 Using specified port: {port}")
    else:
        # Find serial port
        port = find_serial_ports()
        if not port:
            sys.exit(1)
    
    print(f"🔌 Connecting to: {port}")
    print(f"⚡ Baud rate: 115200")
    print(f"📡 Hardware UART: P0.19(TX) / P0.15(RX)")
    print("=" * 50)
    
    try:
        # Open serial connection
        ser = serial.Serial(
            port=port,
            baudrate=115200,
            bytesize=serial.EIGHTBITS,
            parity=serial.PARITY_NONE,
            stopbits=serial.STOPBITS_ONE,
            timeout=1,
            xonxoff=False,
            rtscts=False,
            dsrdtr=False
        )
        
        print(f"✅ Connected to {port}")
        print("📊 Listening for debug data... (Ctrl+C to exit)")
        print("-" * 50)
        
        # Clear any initial data
        ser.flushInput()
        
        line_count = 0
        
        while True:
            try:
                # Read line from serial port
                if ser.in_waiting > 0:
                    line = ser.readline().decode('utf-8', errors='ignore').strip()
                    if line:
                        line_count += 1
                        timestamp = time.strftime('%H:%M:%S')
                        
                        # Color coding for different message types
                        if 'RANGING:' in line:
                            print(f"🎯 [{timestamp}] {line}")
                        elif 'R:' in line and ',' in line:
                            print(f"📏 [{timestamp}] {line}")
                        elif 'DEBUG_UART:' in line:
                            print(f"🔧 [{timestamp}] {line}")
                        elif 'ERROR' in line or 'FAIL' in line:
                            print(f"❌ [{timestamp}] {line}")
                        elif 'SUCCESS' in line or 'OK' in line:
                            print(f"✅ [{timestamp}] {line}")
                        else:
                            print(f"📝 [{timestamp}] {line}")
                
                # Small delay to prevent CPU spinning
                time.sleep(0.01)
                
            except UnicodeDecodeError:
                continue
                
    except serial.SerialException as e:
        print(f"❌ Serial error: {e}")
        print("💡 Try different ports:")
        print("   python3 debug_serial_monitor.py /dev/cu.usbmodem0007602036191")
        print("   python3 debug_serial_monitor.py /dev/cu.usbserial-210321A1AD02")
        print("\n🔧 Troubleshooting:")
        print("   - Make sure DWM3001CDK is connected via USB")
        print("   - Firmware is flashed and running")
        print("   - No other terminal programs are using the port")
        print("   - Try unplugging and reconnecting the device")
    except KeyboardInterrupt:
        print(f"\n🛑 Monitoring stopped. Received {line_count} lines.")
    except Exception as e:
        print(f"❌ Unexpected error: {e}")
    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()
            print("🔌 Serial port closed.")

if __name__ == "__main__":
    main()