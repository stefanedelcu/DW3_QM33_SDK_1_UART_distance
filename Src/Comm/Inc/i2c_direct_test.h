#ifndef I2C_DIRECT_TEST_H
#define I2C_DIRECT_TEST_H

#include <stdint.h>

/**
 * @brief Initialize I2C pins for direct bit-banging test
 */
void i2c_direct_test_init(void);

/**
 * @brief Send I2C test pattern (5 transmissions)
 */
void i2c_direct_test_send_pattern(void);

/**
 * @brief Run continuous I2C test pattern (infinite loop)
 */
void i2c_direct_test_continuous(void);

#endif // I2C_DIRECT_TEST_H