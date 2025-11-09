#!/usr/bin/env python3
"""
Raspberry Pi I2C Slave Test for DWM3001CDK Ranging Data

Requirements:
- Enable I2C on Raspberry Pi (raspi-config)
- Install: pip3 install smbus

Connections:
- RPi GPIO 2 (SDA) to DWM3001CDK GPIO 26
- RPi GPIO 3 (SCL) to DWM3001CDK GPIO 27  
- Common Ground

Note: This monitors I2C bus traffic as master, reading from slave address 0x42
For true slave mode, you'd need specialized hardware or kernel modules.
"""

import smbus
import struct
import time

# I2C Configuration
I2C_BUS = 1  # Use I2C bus 1 on Raspberry Pi
SLAVE_ADDR = 0x42

# Data packet structure (matches C struct)
PACKET_FORMAT = '<BBHHHHBBL'  # little-endian format
PACKET_SIZE = 16

def calculate_checksum(data):
    """Calculate XOR checksum of data bytes"""
    checksum = 0
    for byte in data[1:-1]:  # Exclude header and checksum itself
        checksum ^= byte
    return checksum

def decode_packet(data):
    """Decode ranging data packet"""
    if len(data) != PACKET_SIZE:
        return None
        
    # Unpack data
    header, length, distance, azimuth_x100, elevation_x100, status, rssi, timestamp = struct.unpack(PACKET_FORMAT, data)
    
    # Verify header
    if header != 0xA5:
        print(f"Invalid header: 0x{header:02X}")
        return None
    
    # Extract and verify checksum
    checksum = data[-1]
    calc_checksum = calculate_checksum(data)
    
    if checksum != calc_checksum:
        print(f"Checksum error: got 0x{checksum:02X}, expected 0x{calc_checksum:02X}")
        return None
    
    return {
        'distance_cm': distance,
        'azimuth_deg': azimuth_x100 / 100.0,
        'elevation_deg': elevation_x100 / 100.0,
        'status': status,
        'rssi': rssi,
        'timestamp_ms': timestamp & 0xFFFFFFFF  # Handle uint32
    }

def main():
    print("Raspberry Pi I2C Monitor for DWM3001CDK Ranging Data")
    print("Press Ctrl+C to exit...")
    
    try:
        bus = smbus.SMBus(I2C_BUS)
        print(f"I2C bus {I2C_BUS} opened successfully")
        
        while True:
            try:
                # Try to read from the slave address
                # Note: This won't work in true slave mode, just for demonstration
                data = bus.read_i2c_block_data(SLAVE_ADDR, 0, PACKET_SIZE)
                
                packet = decode_packet(bytes(data))
                if packet:
                    print("=== UWB Ranging Data ===")
                    print(f"Distance: {packet['distance_cm']} cm")
                    print(f"Azimuth: {packet['azimuth_deg']:.2f}°")  
                    print(f"Elevation: {packet['elevation_deg']:.2f}°")
                    print(f"Status: {packet['status']}")
                    print(f"RSSI: {packet['rssi']}")
                    print(f"Timestamp: {packet['timestamp_ms']} ms")
                    print()
                    
            except OSError as e:
                # No data available or device not responding
                pass
                
            time.sleep(0.1)  # Check every 100ms
            
    except KeyboardInterrupt:
        print("\nExiting...")
    except Exception as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    main()