#ifndef I2C_PIN_SCANNER_H
#define I2C_PIN_SCANNER_H

#include <stdint.h>
#include <stdbool.h>

// Scan for correct I2C pins by testing different combinations
void i2c_pin_scanner_init(void);
void i2c_pin_scanner_test_combinations(void);

#endif // I2C_PIN_SCANNER_H