#!/usr/bin/env python3
"""
Nordic UART Service BLE Monitor
Connect to DWM3001 device and display ranging data
"""

import asyncio
import sys
import signal
from bleak import BleakClient, BleakScanner

# Nordic UART Service UUIDs
NUS_SERVICE_UUID = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
NUS_RX_CHAR_UUID = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"  # For receiving data from device
NUS_TX_CHAR_UUID = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"  # For sending data to device

class BLEMonitor:
    def __init__(self):
        self.client = None
        self.running = True
        
    def data_handler(self, sender, data):
        """Handle received data from the Nordic UART Service"""
        try:
            message = data.decode('utf-8').strip()
            print(f"📡 Received: {message}")
            
            # Parse ranging data format: "R:123cm,S:-45,P:0"
            if message.startswith('R:'):
                parts = message.split(',')
                if len(parts) >= 3:
                    distance = parts[0][2:]  # Remove "R:"
                    rssi = parts[1][2:]      # Remove "S:"
                    status = parts[2][2:]    # Remove "P:"
                    print(f"  📏 Distance: {distance}")
                    print(f"  📶 RSSI: {rssi} dBm")
                    print(f"  ✅ Status: {status}")
                    print()
        except Exception as e:
            print(f"❌ Error parsing data: {e}")
            print(f"   Raw data: {data.hex()}")

    async def scan_and_connect(self):
        """Scan for DWM3001 device and connect"""
        print("🔍 Scanning for BLE devices...")
        
        devices = await BleakScanner.discover(timeout=10.0)
        
        target_device = None
        for device in devices:
            name = device.name or "Unknown"
            print(f"Found: {name} ({device.address})")
            
            # Look for DWM3001 or devices with Nordic UART Service
            if any(keyword in name.lower() for keyword in ['dwm', 'dw3', 'qorvo', 'nordic']):
                target_device = device
                print(f"🎯 Target device found: {name}")
                break
        
        if not target_device:
            # Try to connect to any device that advertises NUS
            print("🔍 Scanning for Nordic UART Service...")
            for device in devices:
                try:
                    async with BleakClient(device.address) as client:
                        services = await client.get_services()
                        for service in services:
                            if service.uuid.lower() == NUS_SERVICE_UUID.lower():
                                target_device = device
                                print(f"🎯 Found NUS device: {device.name or 'Unknown'}")
                                break
                        if target_device:
                            break
                except:
                    continue
                    
        if not target_device:
            print("❌ No compatible device found. Make sure your DWM3001 is advertising.")
            return False
            
        return await self.connect_to_device(target_device)

    async def connect_to_device(self, device):
        """Connect to the specified device"""
        try:
            print(f"🔗 Connecting to {device.name or 'Unknown'} ({device.address})...")
            
            self.client = BleakClient(device.address)
            await self.client.connect()
            
            print("✅ Connected!")
            
            # Check if Nordic UART Service is available
            services = await self.client.get_services()
            nus_service = None
            
            for service in services:
                if service.uuid.lower() == NUS_SERVICE_UUID.lower():
                    nus_service = service
                    break
                    
            if not nus_service:
                print("❌ Nordic UART Service not found on this device")
                return False
                
            print("📋 Nordic UART Service found!")
            
            # Enable notifications on RX characteristic
            await self.client.start_notify(NUS_RX_CHAR_UUID, self.data_handler)
            print("🔔 Notifications enabled")
            print("📡 Monitoring data... (Press Ctrl+C to stop)")
            print("=" * 50)
            
            return True
            
        except Exception as e:
            print(f"❌ Connection failed: {e}")
            return False

    async def monitor(self):
        """Main monitoring loop"""
        try:
            while self.running:
                await asyncio.sleep(1)
        except KeyboardInterrupt:
            print("\n🛑 Stopping monitor...")
        finally:
            if self.client and self.client.is_connected:
                await self.client.disconnect()
                print("🔌 Disconnected")

def signal_handler(signum, frame):
    print("\n🛑 Interrupt received, stopping...")
    sys.exit(0)

async def main():
    signal.signal(signal.SIGINT, signal_handler)
    
    monitor = BLEMonitor()
    
    if await monitor.scan_and_connect():
        await monitor.monitor()
    else:
        print("❌ Failed to connect to device")

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n👋 Goodbye!")