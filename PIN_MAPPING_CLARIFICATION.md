# DWM3001CDK Pin Mapping Clarification

## Issue Resolution

**Problem**: Confusion between DWM3001CDK module pin names (DW_GP5/DW_GP6) and actual nRF52833 GPIO pin numbers.

**Root Cause**: Initial assumption that DW_GP5 = GPIO 30 and DW_GP6 = GPIO 31 was **incorrect**.

## Correct Pin Mapping

### DWM3001CDK to nRF52833 GPIO Mapping:
- **DW_GP5** = nRF52833 **GPIO 32** (Port P1.00)
- **DW_GP6** = nRF52833 **GPIO 31** (Port P0.31)

### I2C Configuration (Updated):
```c
#define I2C_RANGING_SCL_PIN         32  /* Clock on DW_GP5 (GPIO 32) */
#define I2C_RANGING_SDA_PIN         31  /* Data on DW_GP6 (GPIO 31) */
```

## Evidence Found

1. **Pin Scanner Code**: `/Src/Comm/Src/i2c_pin_scanner.c` explicitly shows:
   ```c
   {32, 26, "DW_GP5 (32) + Pin 26"},
   {32, 31, "DW_GP5 (32) + Pin 31"},  
   {32, 30, "DW_GP5 (32) + Pin 30"},
   ```

2. **User Observations**: 
   - User observed I2C signals on "pin 31 or dw_gp6" ✓
   - User saw signals on "pin 32 or dw_gp5" ✓

## Files Updated

- `Src/Comm/Inc/i2c_ranging.h` - Updated pin definitions
- `Src/Comm/Src/i2c_comprehensive_test.c` - Updated pin definitions and comments
- `Src/Comm/Src/i2c_pin_diagnostics.c` - Updated pin definitions and logging
- `Projects/FreeRTOS/QANI/Common/src/fira/fira_niq.c` - Updated GPIO test pattern

## Hardware Connection

For I2C communication:
- **Connect SCL to DW_GP5** (nRF52833 GPIO 32 / P1.00)
- **Connect SDA to DW_GP6** (nRF52833 GPIO 31 / P0.31)

## Status

✅ Firmware updated with correct pin mapping
✅ Successfully compiled and flashed
✅ Ready for I2C testing with proper pin connections

## Next Steps

1. Connect I2C device to the correct pins (DW_GP5/DW_GP6)
2. Test I2C communication with ranging data
3. Verify signals on logic analyzer with correct pin assignment