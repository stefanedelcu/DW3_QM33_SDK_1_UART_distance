/**
 * @file      i2c_pin_test.c
 *
 * @brief     Direct pin manipulation test for I2C pins 26/27
 *
 * @author    GitHub Copilot
 *
 * @copyright SPDX-FileCopyrightText: Copyright (c) 2024-2025 Qorvo US, Inc.
 *            SPDX-License-Identifier: LicenseRef-QORVO-2
 *
 */

#include "i2c_pin_test.h"
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "qlog.h"

#define I2C_SCL_PIN 23  /* Confirmed working pin */
#define I2C_SDA_PIN 26  /* Confirmed working pin */

void i2c_pin_test_direct_toggle(void)
{
    QLOGI("I2C Pin Test: Starting FAST GPIO toggle test on pins %d (SDA) and %d (SCL)", I2C_SDA_PIN, I2C_SCL_PIN);
    
    // Configure pins as GPIO outputs
    nrf_gpio_cfg_output(I2C_SCL_PIN);
    nrf_gpio_cfg_output(I2C_SDA_PIN);
    
    // Start with both pins HIGH (idle state for I2C)
    nrf_gpio_pin_set(I2C_SCL_PIN);
    nrf_gpio_pin_set(I2C_SDA_PIN);
    
    // Generate fast test pattern: simple toggling
    for (int cycle = 0; cycle < 3; cycle++)
    {
        // Simple alternating pattern - much faster
        for (int i = 0; i < 10; i++)
        {
            nrf_gpio_pin_clear(I2C_SCL_PIN); // SCL low
            nrf_gpio_pin_clear(I2C_SDA_PIN); // SDA low
            for(volatile int j = 0; j < 1000; j++); // Very short delay
            
            nrf_gpio_pin_set(I2C_SCL_PIN);   // SCL high  
            nrf_gpio_pin_set(I2C_SDA_PIN);   // SDA high
            for(volatile int j = 0; j < 1000; j++); // Very short delay
        }
    }
    
    // Return pins to high (idle state)
    nrf_gpio_pin_set(I2C_SCL_PIN);
    nrf_gpio_pin_set(I2C_SDA_PIN);
    
    QLOGI("I2C Pin Test: FAST test complete - check logic analyzer for signals on pins %d and %d", I2C_SDA_PIN, I2C_SCL_PIN);
}