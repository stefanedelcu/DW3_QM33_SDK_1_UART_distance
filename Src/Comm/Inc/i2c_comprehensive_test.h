#ifndef I2C_COMPREHENSIVE_TEST_H
#define I2C_COMPREHENSIVE_TEST_H

#include <stdint.h>
#include <stdbool.h>

// Comprehensive I2C diagnostics
void i2c_comprehensive_test_init(void);
void i2c_comprehensive_test_run(void);
void i2c_comprehensive_test_twi_registers(void);
void i2c_comprehensive_test_pin_config(void);
void i2c_comprehensive_test_bitbang_full(void);

#endif // I2C_COMPREHENSIVE_TEST_H