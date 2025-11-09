/**
 * @file      i2c_direct_hw.h
 *
 * @brief     Direct hardware I2C control using nRF52833 TWI registers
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
 * @brief Initialize I2C using direct register access
 */
void i2c_direct_hw_init(void);

/**
 * @brief Send test data using direct register access
 */
void i2c_direct_hw_test(void);

#ifdef __cplusplus
}
#endif