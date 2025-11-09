/**
 * @file simple_i2c.h  
 * @brief Raw I2C signal generation - NO SDK DEPENDENCIES
 */

#ifndef SIMPLE_I2C_H
#define SIMPLE_I2C_H

#include <stdint.h>

/**
 * @brief Initialize I2C pins as open-drain outputs
 */
void simple_i2c_init(void);

/**
 * @brief Send complete I2C transaction with ranging data
 */
void simple_i2c_send_ranging_data(uint16_t distance_cm, float azimuth, float elevation, 
                                 uint8_t status, uint8_t rssi, uint32_t timestamp);

/**
 * @brief Test pattern generation - completely independent
 */
void simple_i2c_test_continuous(void);

#endif // SIMPLE_I2C_H