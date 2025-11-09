/**
 * @file      i2c_direct_hw.c
 *
 * @brief     Direct hardware I2C control using nRF52833 TWI registers
 *
 * @author    GitHub Copilot
 *
 * @copyright SPDX-FileCopyrightText: Copyright (c) 2024-2025 Qorvo US, Inc.
 *            SPDX-License-Identifier: LicenseRef-QORVO-2
 *
 */

#include "i2c_direct_hw.h"
#include "nrf.h"
#include "nrf_gpio.h"
#include "qlog.h"

#define I2C_SCL_PIN 23  /* Confirmed working pin */
#define I2C_SDA_PIN 26  /* Confirmed working pin */
#define I2C_SLAVE_ADDR 0x42

void i2c_direct_hw_init(void)
{
    QLOGI("I2C Direct HW: Initializing TWI1 with direct register access");
    
    // Disable TWI1 first
    NRF_TWI1->ENABLE = 0;
    
    // Configure pins for TWI function
    NRF_TWI1->PSELSCL = I2C_SCL_PIN;
    NRF_TWI1->PSELSDA = I2C_SDA_PIN;
    
    // Set frequency to 100kHz
    NRF_TWI1->FREQUENCY = TWI_FREQUENCY_FREQUENCY_K100;
    
    // Configure GPIO pins
    nrf_gpio_cfg(I2C_SCL_PIN,
                 NRF_GPIO_PIN_DIR_INPUT,
                 NRF_GPIO_PIN_INPUT_CONNECT,
                 NRF_GPIO_PIN_PULLUP,
                 NRF_GPIO_PIN_S0D1,
                 NRF_GPIO_PIN_NOSENSE);
                 
    nrf_gpio_cfg(I2C_SDA_PIN,
                 NRF_GPIO_PIN_DIR_INPUT,
                 NRF_GPIO_PIN_INPUT_CONNECT,
                 NRF_GPIO_PIN_PULLUP,
                 NRF_GPIO_PIN_S0D1,
                 NRF_GPIO_PIN_NOSENSE);
    
    // Enable TWI1
    NRF_TWI1->ENABLE = TWI_ENABLE_ENABLE_Enabled;
    
    QLOGI("I2C Direct HW: TWI1 enabled with pins SCL=%d, SDA=%d", I2C_SCL_PIN, I2C_SDA_PIN);
}

void i2c_direct_hw_test(void)
{
    QLOGI("I2C Direct HW: Starting test transmission");
    
    uint8_t test_data[] = {0xA5, 0x10, 0x20, 0x30, 0x40, 0x50};
    
    // Set slave address for transmission
    NRF_TWI1->ADDRESS = I2C_SLAVE_ADDR;
    
    // Clear events
    NRF_TWI1->EVENTS_STOPPED = 0;
    NRF_TWI1->EVENTS_ERROR = 0;
    NRF_TWI1->EVENTS_TXDSENT = 0;
    
    // Start transmission
    NRF_TWI1->TASKS_STARTTX = 1;
    
    // Send data bytes
    for (int i = 0; i < sizeof(test_data); i++)
    {
        // Wait for ready to send
        NRF_TWI1->TXD = test_data[i];
        
        // Wait for data sent event
        while (!NRF_TWI1->EVENTS_TXDSENT && !NRF_TWI1->EVENTS_ERROR)
        {
            // Wait
        }
        
        if (NRF_TWI1->EVENTS_ERROR)
        {
            QLOGE("I2C Direct HW: Error during transmission at byte %d", i);
            break;
        }
        
        // Clear the event
        NRF_TWI1->EVENTS_TXDSENT = 0;
        
        QLOGI("I2C Direct HW: Sent byte %d: 0x%02X", i, test_data[i]);
    }
    
    // Stop transmission
    NRF_TWI1->TASKS_STOP = 1;
    
    // Wait for stop
    while (!NRF_TWI1->EVENTS_STOPPED)
    {
        // Wait
    }
    
    NRF_TWI1->EVENTS_STOPPED = 0;
    
    QLOGI("I2C Direct HW: Test transmission complete");
}