# I2C Bus Analysis Guide for DWM3001CDK Ranging Data

## Logic Analyzer Setup

### Connections:
- CH0: GPIO 27 (SCL) 
- CH1: GPIO 26 (SDA)
- GND: Common ground

### Settings:
- Sample Rate: 10 MHz minimum
- Trigger: I2C Start condition
- Protocol Decoder: I2C, Address = 0x42

### Expected Traffic:
1. **I2C Start Condition**
2. **Address Frame**: 0x84 (0x42 << 1 + Write bit)
3. **Data Frames**: 16 bytes total
   ```
   Byte 0:  0xA5 (Header)
   Byte 1:  0x0E (Length = 14 bytes after header)
   Byte 2-3: Distance (int16, little endian)
   Byte 4-5: Azimuth * 100 (int16, little endian) 
   Byte 6-7: Elevation * 100 (int16, little endian)
   Byte 8:   Status
   Byte 9:   RSSI
   Byte 10-13: Timestamp (uint32, little endian)
   Byte 14:  Checksum (XOR of bytes 1-13)
   ```
4. **I2C Stop Condition**

### Timing Analysis:
- **Frequency**: 100 kHz I2C clock
- **Packet Rate**: Depends on UWB ranging frequency
- **Transaction Time**: ~1.6ms per 16-byte packet

## Oscilloscope Method

### Probe Setup:
- CH1: SCL (GPIO 27) - should show 100 kHz clock during transmission
- CH2: SDA (GPIO 26) - should show data transitions

### Trigger Settings:
- Trigger on SDA falling edge (Start condition)
- Time base: 10 μs/div
- Voltage: 1V/div (3.3V logic levels)

### What to Look For:
- Clean 3.3V logic levels
- Proper I2C timing (setup/hold times)
- ACK/NACK responses from slave
- No glitches or noise on lines