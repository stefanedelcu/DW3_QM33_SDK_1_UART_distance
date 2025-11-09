/**
 * @file      i2c_ranging.h
 *
 * @brief     I2C communication module for sending UWB ranging data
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

/* I2C Configuration - USER REQUESTED PINS */
#define I2C_RANGING_INSTANCE_ID     1
#define I2C_RANGING_SCL_PIN         6   /* Clock on P0.06 */
#define I2C_RANGING_SDA_PIN         33  /* Data on P1.01 (GPIO 33) */
#define I2C_RANGING_SLAVE_ADDR      0x42  /* 7-bit I2C slave address */
#define I2C_RANGING_FREQUENCY       NRF_TWI_FREQ_100K

/* Data packet structure for I2C transmission */
typedef struct {
    uint8_t header;           /* 0xA5 - Packet header/sync byte */
    uint8_t length;           /* Data length (excluding header and checksum) */
    int16_t distance_cm;      /* Distance in centimeters (signed) */
    int16_t azimuth_deg_x100; /* Azimuth angle in degrees * 100 (for 0.01° precision) */
    int16_t elevation_deg_x100; /* Elevation angle in degrees * 100 (for 0.01° precision) */
    uint8_t status;           /* Measurement status (0=OK, 1=Error) */
    uint8_t rssi;             /* RSSI value */
    uint32_t timestamp_ms;    /* Timestamp in milliseconds */
    uint8_t checksum;         /* Simple XOR checksum */
} __attribute__((packed)) i2c_ranging_packet_t;

#define I2C_RANGING_PACKET_HEADER   0xA5
#define I2C_RANGING_PACKET_LENGTH   (sizeof(i2c_ranging_packet_t) - 2) /* Exclude header and checksum */

/**
 * @brief Initialize I2C ranging communication module
 * 
 * @return true if initialization successful, false otherwise
 */
bool i2c_ranging_init(void);

/**
 * @brief Send ranging data over I2C
 * 
 * @param distance_cm Distance in centimeters
 * @param azimuth_deg Azimuth angle in degrees
 * @param elevation_deg Elevation angle in degrees  
 * @param status Measurement status (0=OK, 1=Error)
 * @param rssi RSSI value
 * @param timestamp_ms Timestamp in milliseconds
 * @return true if transmission successful, false otherwise
 */
bool i2c_ranging_send_data(int16_t distance_cm, 
                          float azimuth_deg, 
                          float elevation_deg,
                          uint8_t status, 
                          uint8_t rssi, 
                          uint32_t timestamp_ms);

/**
 * @brief Deinitialize I2C ranging communication module
 */
void i2c_ranging_deinit(void);

/**
 * @brief Test I2C bus by generating simple traffic (for debugging)
 * @brief This function sends test data to demonstrate I2C signals
 */
void i2c_ranging_test(void);

#ifdef __cplusplus
}
#endif