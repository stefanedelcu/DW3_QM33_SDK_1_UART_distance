/**
 * @file      i2c_pin_diagnostics.c
 *
 * @brief     I2C pin diagnostics to identify hardware issues
 *
 * @author    GitHub Copilot
 *
 * @copyright SPDX-FileCopyrightText: Copyright (c) 2024-2025 Qorvo US, Inc.
 *            SPDX-License-Identifier: LicenseRef-QORVO-2
 *
 */

#include "i2c_pin_diagnostics.h"
#include "i2c_ranging.h"
#include "nrfx_twi.h"
#include "nrf_gpio.h"
#include "qlog.h"
#include "nrf_delay.h"

/* Pin definitions (same as I2C ranging) */
#define SCL_PIN     6   /* P0.06 */
#define SDA_PIN     33  /* P1.01 */

/* Forward declarations */
static void disable_twi_peripheral(void);
static void enable_manual_gpio_control(void);
static void generate_scl_pattern(void);
static void generate_sda_pattern(void);
static bool test_pin_control(uint32_t pin, const char* pin_name);

/**
 * @brief Disable TWI peripheral to take manual control of pins
 */
static void disable_twi_peripheral(void)
{
    /* Disable TWI1 peripheral completely */
    NRF_TWI1->ENABLE = 0;
    
    /* Reset pin selection */
    NRF_TWI1->PSELSCL = 0xFFFFFFFF;
    NRF_TWI1->PSELSDA = 0xFFFFFFFF;
    
    QLOGI("PIN_DIAG: TWI peripheral disabled");
}

/**
 * @brief Configure pins for manual GPIO control
 */
static void enable_manual_gpio_control(void)
{
    /* Configure SCL pin as output, no pull, standard drive */
    nrf_gpio_cfg(SCL_PIN,
                 NRF_GPIO_PIN_DIR_OUTPUT,
                 NRF_GPIO_PIN_INPUT_DISCONNECT,
                 NRF_GPIO_PIN_NOPULL,
                 NRF_GPIO_PIN_S0S1,
                 NRF_GPIO_PIN_NOSENSE);
                 
    /* Configure SDA pin as output, no pull, standard drive */
    nrf_gpio_cfg(SDA_PIN,
                 NRF_GPIO_PIN_DIR_OUTPUT,
                 NRF_GPIO_PIN_INPUT_DISCONNECT,
                 NRF_GPIO_PIN_NOPULL,
                 NRF_GPIO_PIN_S0S1,
                 NRF_GPIO_PIN_NOSENSE);
                 
    /* Set both pins high initially */
    nrf_gpio_pin_set(SCL_PIN);
    nrf_gpio_pin_set(SDA_PIN);
    
    QLOGI("PIN_DIAG: GPIO manual control enabled - SCL=%d, SDA=%d", SCL_PIN, SDA_PIN);
}

/**
 * @brief Test if a pin can be controlled independently
 */
static bool test_pin_control(uint32_t pin, const char* pin_name)
{
    bool success = true;
    
    QLOGI("PIN_DIAG: Testing %s (pin %d) control...", pin_name, pin);
    
    /* Test high */
    nrf_gpio_pin_set(pin);
    nrf_delay_ms(100);
    
    /* Test low */
    nrf_gpio_pin_clear(pin);
    nrf_delay_ms(100);
    
    /* Test high again */
    nrf_gpio_pin_set(pin);
    nrf_delay_ms(100);
    
    QLOGI("PIN_DIAG: %s control test complete", pin_name);
    return success;
}

/**
 * @brief Generate slow square wave on SCL (1Hz)
 */
static void __attribute__((unused)) generate_scl_pattern(void)
{
    QLOGI("PIN_DIAG: Starting SCL pattern (slow square wave - 1Hz)");
    
    for (int i = 0; i < 10; i++)  /* 10 cycles = 10 seconds */
    {
        nrf_gpio_pin_set(SCL_PIN);      /* High for 500ms */
        nrf_delay_ms(500);
        nrf_gpio_pin_clear(SCL_PIN);    /* Low for 500ms */
        nrf_delay_ms(500);
        
        QLOGI("PIN_DIAG: SCL cycle %d/10", i+1);
    }
    
    nrf_gpio_pin_set(SCL_PIN);  /* End high */
}

/**
 * @brief Generate fast pulses on SDA (10Hz bursts)
 */
static void __attribute__((unused)) generate_sda_pattern(void)
{
    QLOGI("PIN_DIAG: Starting SDA pattern (fast pulses - 10Hz bursts)");
    
    for (int burst = 0; burst < 5; burst++)  /* 5 bursts */
    {
        QLOGI("PIN_DIAG: SDA burst %d/5", burst+1);
        
        /* Generate 10 fast pulses (10Hz = 100ms period, 50ms high/low) */
        for (int pulse = 0; pulse < 10; pulse++)
        {
            nrf_gpio_pin_set(SDA_PIN);      /* High for 50ms */
            nrf_delay_ms(50);
            nrf_gpio_pin_clear(SDA_PIN);    /* Low for 50ms */
            nrf_delay_ms(50);
        }
        
        /* Pause between bursts */
        nrf_gpio_pin_set(SDA_PIN);  /* High during pause */
        nrf_delay_ms(1000);  /* 1 second pause */
    }
    
    nrf_gpio_pin_set(SDA_PIN);  /* End high */
}

void i2c_pin_diagnostics_run(void)
{
    QLOGI("PIN_DIAG: ========================================");
    QLOGI("PIN_DIAG: Starting I2C Pin Diagnostics");
    QLOGI("PIN_DIAG: SCL = GPIO %d (P0.06)", SCL_PIN);
    QLOGI("PIN_DIAG: SDA = GPIO %d (P1.01)", SDA_PIN);
    QLOGI("PIN_DIAG: ========================================");
    
    /* Step 1: Disable I2C peripheral */
    QLOGI("PIN_DIAG: Step 1 - Disabling TWI peripheral");
    disable_twi_peripheral();
    nrf_delay_ms(100);
    
    /* Step 2: Enable manual GPIO control */
    QLOGI("PIN_DIAG: Step 2 - Enabling manual GPIO control");
    enable_manual_gpio_control();
    nrf_delay_ms(500);
    
    /* Step 3: Test individual pin control */
    QLOGI("PIN_DIAG: Step 3 - Testing individual pin control");
    test_pin_control(SCL_PIN, "SCL");
    test_pin_control(SDA_PIN, "SDA");
    
    /* Step 4: Generate distinctive patterns */
    QLOGI("PIN_DIAG: Step 4 - Generating distinctive patterns");
    QLOGI("PIN_DIAG: CONNECT YOUR LOGIC ANALYZER NOW!");
    QLOGI("PIN_DIAG: SCL (GPIO 6, P0.06) = Slow square wave (1Hz)");
    QLOGI("PIN_DIAG: SDA (GPIO 33, P1.01) = Fast pulse bursts (10Hz)");
    nrf_delay_ms(3000);  /* Give time to connect analyzer */
    
    i2c_pin_diagnostics_generate_patterns();
    
    QLOGI("PIN_DIAG: ========================================");
    QLOGI("PIN_DIAG: Diagnostics complete!");
    QLOGI("PIN_DIAG: Check logic analyzer for:");
    QLOGI("PIN_DIAG: - SCL: Slow 1Hz square wave");
    QLOGI("PIN_DIAG: - SDA: Fast 10Hz pulse bursts");
    QLOGI("PIN_DIAG: If both pins show same signal, hardware issue!");
    QLOGI("PIN_DIAG: ========================================");
}

bool i2c_pin_diagnostics_test_independence(void)
{
    disable_twi_peripheral();
    enable_manual_gpio_control();
    
    QLOGI("PIN_DIAG: Testing pin independence...");
    
    /* Test 1: SCL high, SDA low */
    nrf_gpio_pin_set(SCL_PIN);
    nrf_gpio_pin_clear(SDA_PIN);
    nrf_delay_ms(200);
    
    /* Test 2: SCL low, SDA high */
    nrf_gpio_pin_clear(SCL_PIN);
    nrf_gpio_pin_set(SDA_PIN);
    nrf_delay_ms(200);
    
    /* Test 3: Both high */
    nrf_gpio_pin_set(SCL_PIN);
    nrf_gpio_pin_set(SDA_PIN);
    nrf_delay_ms(200);
    
    /* Test 4: Both low */
    nrf_gpio_pin_clear(SCL_PIN);
    nrf_gpio_pin_clear(SDA_PIN);
    nrf_delay_ms(200);
    
    /* End with both high */
    nrf_gpio_pin_set(SCL_PIN);
    nrf_gpio_pin_set(SDA_PIN);
    
    QLOGI("PIN_DIAG: Independence test complete");
    QLOGI("PIN_DIAG: Check logic analyzer - if pins show different signals, they work independently");
    
    return true;  /* Cannot automatically detect, requires visual inspection */
}

void i2c_pin_diagnostics_generate_patterns(void)
{
    QLOGI("PIN_DIAG: Generating patterns - this will take about 15 seconds");
    
    /* Set both pins high initially */
    nrf_gpio_pin_set(SCL_PIN);
    nrf_gpio_pin_set(SDA_PIN);
    nrf_delay_ms(1000);
    
    /* Start both patterns at the same time in a simple way */
    /* We'll alternate between SCL and SDA patterns to show clear differences */
    
    QLOGI("PIN_DIAG: Phase 1 - SCL pattern only (SDA stays high)");
    nrf_gpio_pin_set(SDA_PIN);  /* Keep SDA high */
    
    /* Generate 5 slow SCL cycles */
    for (int i = 0; i < 5; i++)
    {
        nrf_gpio_pin_clear(SCL_PIN);
        nrf_delay_ms(500);
        nrf_gpio_pin_set(SCL_PIN);
        nrf_delay_ms(500);
    }
    
    QLOGI("PIN_DIAG: Phase 2 - SDA pattern only (SCL stays high)");
    nrf_gpio_pin_set(SCL_PIN);  /* Keep SCL high */
    
    /* Generate 20 fast SDA pulses */
    for (int i = 0; i < 20; i++)
    {
        nrf_gpio_pin_clear(SDA_PIN);
        nrf_delay_ms(50);
        nrf_gpio_pin_set(SDA_PIN);
        nrf_delay_ms(50);
    }
    
    QLOGI("PIN_DIAG: Phase 3 - Both pins alternating (opposite phases)");
    
    /* Generate opposite signals */
    for (int i = 0; i < 10; i++)
    {
        nrf_gpio_pin_set(SCL_PIN);      /* SCL high */
        nrf_gpio_pin_clear(SDA_PIN);    /* SDA low */
        nrf_delay_ms(200);
        
        nrf_gpio_pin_clear(SCL_PIN);    /* SCL low */
        nrf_gpio_pin_set(SDA_PIN);      /* SDA high */
        nrf_delay_ms(200);
    }
    
    /* End with both high */
    nrf_gpio_pin_set(SCL_PIN);
    nrf_gpio_pin_set(SDA_PIN);
    
    QLOGI("PIN_DIAG: Pattern generation complete!");
}