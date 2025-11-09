/**
 * @file      i2c_pin_test.h
 *
 * @brief     Direct pin manipulation test for I2C pins 26/27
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

/**
 * @brief Test I2C pins 26/27 by directly manipulating them as GPIO
 * This bypasses the TWI peripheral to verify basic pin functionality
 */
void i2c_pin_test_direct_toggle(void);

#ifdef __cplusplus
}
#endif