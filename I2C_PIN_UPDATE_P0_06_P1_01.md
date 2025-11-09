# I2C Pin Configuration Update - P0.06 and P1.01

## Summary

**User Request**: Changed I2C pins from DWM3001CDK module pins (DW_GP5/DW_GP6) to specific nRF52833 GPIO pins P0.06 and P1.01.

## New Pin Configuration

### I2C Pins:
- **SCL (Clock)**: P0.06 (GPIO 6)
- **SDA (Data)**: P1.01 (GPIO 33)

### Hardware Connection:
```
I2C Device SCL ← P0.06 (GPIO 6)
I2C Device SDA ← P1.01 (GPIO 33)
```

## Files Updated

### 1. I2C Configuration Header
**File**: `Src/Comm/Inc/i2c_ranging.h`
```c
#define I2C_RANGING_SCL_PIN         6   /* Clock on P0.06 */
#define I2C_RANGING_SDA_PIN         33  /* Data on P1.01 (GPIO 33) */
```

### 2. Comprehensive Test Module
**File**: `Src/Comm/Src/i2c_comprehensive_test.c`
```c
#define I2C_SCL_PIN     6   // Clock on P0.06
#define I2C_SDA_PIN     33  // Data on P1.01 (GPIO 33)
```

### 3. Pin Diagnostics Module
**File**: `Src/Comm/Src/i2c_pin_diagnostics.c`
```c
#define SCL_PIN     6   /* P0.06 */
#define SDA_PIN     33  /* P1.01 */
```

### 4. GPIO Pattern Test (FIRA)
**File**: `Projects/FreeRTOS/QANI/Common/src/fira/fira_niq.c`
- Updated GPIO configuration for P0.06 and P1.01
- Updated pattern generation using correct port registers:
  - P0.06 uses `NRF_P0->PIN_CNF[6]` and `NRF_P0->OUT` bit 6
  - P1.01 uses `NRF_P1->PIN_CNF[1]` and `NRF_P1->OUT` bit 1

## GPIO Pattern Test Details

When UWB ranging starts with iPhone, the firmware generates:
- **P0.06 (GPIO 6)**: 1Hz square wave (500ms high/low)
- **P1.01 (GPIO 33)**: 5Hz square wave (100ms high/low)

This allows hardware validation with logic analyzer on the correct pins.

## Build and Flash Status

✅ **Build**: Successful compilation with new pin configuration  
✅ **Flash**: Firmware successfully uploaded to DWM3001CDK  
✅ **Ready**: System ready for I2C communication testing  

## Next Steps

1. **Connect I2C Device**: Wire SCL to P0.06 and SDA to P1.01
2. **Test Communication**: Start UWB ranging with iPhone to trigger I2C data transmission
3. **Verify Signals**: Use logic analyzer to confirm signals on P0.06 and P1.01

## Hardware Notes

- **P0.06**: nRF52833 Port 0, Pin 6
- **P1.01**: nRF52833 Port 1, Pin 1 (GPIO 33 in linear numbering)
- Both pins configured with internal 3.3V pull-ups for I2C compatibility
- 100kHz I2C frequency maintained

The firmware is now configured and ready for I2C communication using P0.06 and P1.01 pins as requested.