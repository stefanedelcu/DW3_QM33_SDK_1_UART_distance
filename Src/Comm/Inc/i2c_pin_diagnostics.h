/**
 * @file      i2c_pin_diagnostics.h
 *
 * @brief     I2C pin diagnostics to identify hardware issues
 *
 * @author    GitHub Copilot
 *
 * @copyright SPDX-FileCopyrightText: Copyright (c) 2024-2025 Qorvo US, Inc.
 *            SPDX-License-Identifier: LicenseRef-QORVO-2
 *
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Run I2C pin diagnostics to identify hardware issues
 * 
 * This function will:
 * 1. Disable I2C peripheral to take manual control of pins
 * 2. Generate different signals on SCL (GPIO 6, P0.06) vs SDA (GPIO 33, P1.01)
 * 3. Test for potential hardware shorts or pin conflicts
 * 4. Generate recognizable patterns for logic analyzer analysis
 */
void i2c_pin_diagnostics_run(void);

/**
 * @brief Test if pins can be controlled independently
 * 
 * @return true if pins can be controlled independently, false if there's a hardware issue
 */
bool i2c_pin_diagnostics_test_independence(void);

/**
 * @brief Generate distinctive patterns on SCL and SDA for logic analyzer
 * 
 * SCL will generate: slow square wave (1Hz)
 * SDA will generate: fast pulses (10Hz bursts)
 */
void i2c_pin_diagnostics_generate_patterns(void);

#ifdef __cplusplus
}
#endif