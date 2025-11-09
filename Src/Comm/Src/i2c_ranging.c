/**
 * @file      i2c_ranging.c
 *
 * @brief     I2C communication module for sending UWB ranging data
 *
 * @author    GitHub Copilot
 *
 bool i2c_ranging_send_data(int16_t distance_cm, 
                          float azimuth_deg, 
                          float elevation_deg,
                          uint8_t status, 
                          uint8_t rssi, 
                          uint32_t timestamp_ms)
{
    static uint32_t call_counter = 0;
    call_counter++;
    
    QLOGI("I2C_SEND_DATA: Call #%d - Distance:%dcm Status:%d", call_counter, distance_cm, status);
    
    if (!m_twi_initialized)
    {
        QLOGE("I2C_TX: TWI not initialized");
        return false;
    } SPDX-FileCopyrightText: Copyright (c) 2024-2025 Qorvo US, Inc.
 *            SPDX-License-Identifier: LicenseRef-QORVO-2
 *
 */

#include "i2c_ranging.h"
#include "nrfx_twi.h"
#include "nrf_gpio.h"
#include "qlog.h"
#include <string.h>

/* TWI instance */
static const nrfx_twi_t m_twi = NRFX_TWI_INSTANCE(I2C_RANGING_INSTANCE_ID);

/* TWI initialization status */
static bool m_twi_initialized = false;

/* Transmission status tracking */
static volatile bool m_twi_tx_done = false;
static volatile bool m_twi_tx_error = false;

/* Forward declarations */
static uint8_t calculate_checksum(const uint8_t *data, uint8_t length);
static void twi_handler(nrfx_twi_evt_t const *p_event, void *p_context);

/**
 * @brief TWI event handler
 */
static void twi_handler(nrfx_twi_evt_t const *p_event, void *p_context)
{
    switch (p_event->type)
    {
        case NRFX_TWI_EVT_DONE:
            /* Transaction completed successfully */
            m_twi_tx_done = true;
            m_twi_tx_error = false;
            break;
            
        case NRFX_TWI_EVT_ADDRESS_NACK:
            QLOGE("I2C_HANDLER: Address NACK received");
            m_twi_tx_done = true;
            m_twi_tx_error = true;
            break;
            
        case NRFX_TWI_EVT_DATA_NACK:
            QLOGE("I2C_HANDLER: Data NACK received");
            m_twi_tx_done = true;
            m_twi_tx_error = true;
            break;
            
        default:
            QLOGE("I2C_HANDLER: Unknown error: %d", p_event->type);
            m_twi_tx_done = true;
            m_twi_tx_error = true;
            break;
    }
}

/**
 * @brief Calculate simple XOR checksum
 */
static uint8_t calculate_checksum(const uint8_t *data, uint8_t length)
{
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < length; i++)
    {
        checksum ^= data[i];
    }
    return checksum;
}

bool i2c_ranging_init(void)
{
    nrfx_err_t err_code;
    
    if (m_twi_initialized)
    {
        QLOGW("I2C: Already initialized");
        return true;
    }
    
    QLOGI("=== I2C INITIALIZATION START ===");
    QLOGI("I2C: Target pins - SCL: P0.06 (GPIO %d), SDA: P1.01 (GPIO %d)", I2C_RANGING_SCL_PIN, I2C_RANGING_SDA_PIN);
    QLOGI("I2C: Slave address: 0x%02X, Frequency: 100kHz", I2C_RANGING_SLAVE_ADDR);
    
    /* Initialize LED1 (P0.04) for visual I2C activity indication */
    nrf_gpio_cfg_output(4);  /* Configure P0.04 as output */
    nrf_gpio_pin_set(4);     /* Start with LED OFF (active low) */
    QLOGI("I2C: LED1 (P0.04) configured for I2C activity indication");
    
    /* Force any previous TWI to be completely disabled */
    /* Note: nrfx_twi_init_check doesn't exist, so we'll rely on init to fail if already initialized */
    
    /* Explicitly configure GPIO pins as high-impedance first to clear any previous config */
    nrf_gpio_cfg_default(I2C_RANGING_SCL_PIN);
    nrf_gpio_cfg_default(I2C_RANGING_SDA_PIN);
    QLOGI("I2C: GPIO pins reset to default state");
    
    /* Small delay to let pins settle */
    for (volatile int i = 0; i < 10000; i++);
    
    /* Configure GPIO pins with internal pull-ups (3.3V safe) */
    nrf_gpio_cfg(I2C_RANGING_SCL_PIN, 
                 NRF_GPIO_PIN_DIR_INPUT, 
                 NRF_GPIO_PIN_INPUT_CONNECT, 
                 NRF_GPIO_PIN_PULLUP, 
                 NRF_GPIO_PIN_S0D1, 
                 NRF_GPIO_PIN_NOSENSE);
    nrf_gpio_cfg(I2C_RANGING_SDA_PIN, 
                 NRF_GPIO_PIN_DIR_INPUT, 
                 NRF_GPIO_PIN_INPUT_CONNECT, 
                 NRF_GPIO_PIN_PULLUP, 
                 NRF_GPIO_PIN_S0D1, 
                 NRF_GPIO_PIN_NOSENSE);
    
    QLOGI("I2C: GPIO pins configured with internal 3.3V pull-ups");
    
    /* Read back GPIO states to verify configuration */
    uint32_t scl_state = nrf_gpio_pin_read(I2C_RANGING_SCL_PIN);
    uint32_t sda_state = nrf_gpio_pin_read(I2C_RANGING_SDA_PIN);
    QLOGI("I2C: Pin states after config - SCL: %d, SDA: %d (should be 1 with pull-ups)", (int)scl_state, (int)sda_state);
    (void)scl_state; (void)sda_state; /* Suppress unused variable warnings */
                 
    /* Configure TWI */
    const nrfx_twi_config_t twi_config = {
        .scl                = I2C_RANGING_SCL_PIN,
        .sda                = I2C_RANGING_SDA_PIN,
        .frequency          = I2C_RANGING_FREQUENCY,
        .interrupt_priority = NRFX_TWI_DEFAULT_CONFIG_IRQ_PRIORITY,
        .hold_bus_uninit    = false
    };
    
    QLOGI("I2C: Initializing TWI instance %d with config...", I2C_RANGING_INSTANCE_ID);
    
    /* Initialize TWI */
    err_code = nrfx_twi_init(&m_twi, &twi_config, twi_handler, NULL);
    if (err_code != NRFX_SUCCESS)
    {
        QLOGE("I2C: TWI INIT FAILED! Error code: %d (0x%02X)", err_code, err_code);
        QLOGE("I2C: Check if TWI%d is already in use or pins are conflicting", I2C_RANGING_INSTANCE_ID);
        return false;
    }
    QLOGI("I2C: TWI initialization successful!");
    
    /* Enable TWI */
    nrfx_twi_enable(&m_twi);
    QLOGI("I2C: TWI peripheral enabled and ready");
    
    m_twi_initialized = true;
    QLOGI("=== I2C INITIALIZATION COMPLETE ===");
    
    /* Immediately test with a simple transmission to verify it's working */
    QLOGI("I2C: Running immediate post-init test...");
    uint8_t test_data = 0xAA;
    err_code = nrfx_twi_tx(&m_twi, I2C_RANGING_SLAVE_ADDR, &test_data, 1, false);
    if (err_code == NRFX_SUCCESS)
    {
        QLOGI("I2C: Post-init test transmission started successfully!");
    }
    else
    {
        QLOGE("I2C: Post-init test transmission failed: %d", err_code);
    }
    
    return true;
}

bool i2c_ranging_send_data(int16_t distance_cm, 
                          float azimuth_deg, 
                          float elevation_deg,
                          uint8_t status, 
                          uint8_t rssi, 
                          uint32_t timestamp_ms)
{
    static uint32_t call_counter = 0;
    call_counter++;
    
    if (!m_twi_initialized)
    {
        QLOGE("I2C_SEND_DATA: TWI not initialized! Call #%d", call_counter);
        return false;
    }
    
    QLOGI("I2C_SEND_DATA: === TRANSMISSION #%d START ===", call_counter);
    QLOGI("I2C_SEND_DATA: Distance:%dcm, Azimuth:%.1f°, Elevation:%.1f°, Status:%d", 
          distance_cm, azimuth_deg, elevation_deg, status);
    
    /* Prepare data packet */
    i2c_ranging_packet_t packet;
    packet.header = I2C_RANGING_PACKET_HEADER;
    packet.length = I2C_RANGING_PACKET_LENGTH;
    packet.distance_cm = distance_cm;
    packet.azimuth_deg_x100 = (int16_t)(azimuth_deg * 100.0f);      /* Convert to 0.01° precision */
    packet.elevation_deg_x100 = (int16_t)(elevation_deg * 100.0f);  /* Convert to 0.01° precision */
    packet.status = status;
    packet.rssi = rssi;
    packet.timestamp_ms = timestamp_ms;
    
    /* Calculate checksum (exclude header and checksum field itself) */
    packet.checksum = calculate_checksum((uint8_t*)&packet.length, sizeof(packet) - 2);
    
    QLOGI("I2C_SEND_DATA: Packet size: %d bytes, Header: 0x%02X, Checksum: 0x%02X", 
          sizeof(packet), packet.header, packet.checksum);
    
    /* Reset completion flags */
    m_twi_tx_done = false;
    m_twi_tx_error = false;
    
    /* Visual indicator: Flash LED1 (P0.04) for I2C transmission */
    NRF_P0->OUTCLR = (1 << 4);  // LED1 ON (active low)
    
    /* Transmit data */
    nrfx_err_t err_code = nrfx_twi_tx(&m_twi, I2C_RANGING_SLAVE_ADDR, (uint8_t*)&packet, sizeof(packet), false);
    
    if (err_code != NRFX_SUCCESS)
    {
        QLOGE("I2C_SEND_DATA: TRANSMISSION START FAILED! Error: %d (0x%02X)", err_code, err_code);
        QLOGE("I2C_SEND_DATA: Call #%d to address 0x%02X FAILED", call_counter, I2C_RANGING_SLAVE_ADDR);
        
        /* Turn off LED on failure */
        NRF_P0->OUTSET = (1 << 4);  // LED1 OFF
        return false;
    }
    
    QLOGI("I2C_SEND_DATA: Transmission #%d to 0x%02X STARTED (non-blocking)", call_counter, I2C_RANGING_SLAVE_ADDR);
    QLOGI("I2C_SEND_DATA: Check pins P0.06 (SCL) and P1.01 (SDA) on logic analyzer!");
    QLOGI("I2C_SEND_DATA: LED1 flashing indicates I2C activity!");
    
    /* Longer delay for more visible LED flash */
    for (volatile int i = 0; i < 200000; i++);  /* Increased from 50000 to 200000 */
    NRF_P0->OUTSET = (1 << 4);  // LED1 OFF
    
    return true;
}

void i2c_ranging_deinit(void)
{
    if (m_twi_initialized)
    {
        nrfx_twi_uninit(&m_twi);
        m_twi_initialized = false;
        QLOGI("I2C: Deinitialized");
    }
}

void i2c_ranging_test(void)
{
    if (!m_twi_initialized)
    {
        QLOGE("I2C_TEST: Not initialized - cannot run test");
        return;
    }
    
    QLOGI("I2C_TEST: === STARTING AGGRESSIVE I2C HARDWARE TEST ===");
    QLOGI("I2C_TEST: Watch pins P0.06 (SCL) and P1.01 (SDA) on logic analyzer NOW!");
    
    /* Generate continuous I2C traffic with different patterns */
    for (int round = 1; round <= 3; round++)
    {
        QLOGI("I2C_TEST: === TEST ROUND %d/3 ===", round);
        
        /* Test different data patterns */
        uint8_t test_patterns[] = {0x00, 0xFF, 0xAA, 0x55, 0x42, 0x01, 0x10, 0x80};
        
        for (int i = 0; i < sizeof(test_patterns); i++)
        {
            uint8_t pattern = test_patterns[i];
            QLOGI("I2C_TEST: Sending pattern 0x%02X to address 0x%02X", pattern, I2C_RANGING_SLAVE_ADDR);
            
            nrfx_err_t err_code = nrfx_twi_tx(&m_twi, I2C_RANGING_SLAVE_ADDR, &pattern, 1, false);
            if (err_code == NRFX_SUCCESS)
            {
                QLOGI("I2C_TEST: Pattern 0x%02X transmission started", pattern);
            }
            else
            {
                QLOGE("I2C_TEST: Pattern 0x%02X transmission failed: %d", pattern, err_code);
            }
            
            /* Short delay between transmissions */
            for (volatile int k = 0; k < 5000; k++);
        }
        
        /* Send a full ranging packet */
        QLOGI("I2C_TEST: Sending test ranging packet (round %d)", round);
        bool success = i2c_ranging_send_data(100 + round, 45.0f + round, -10.0f - round, round, 150 + round, 1000 + round);
        QLOGI("I2C_TEST: Ranging packet result: %s", success ? "SUCCESS" : "FAILED");
        (void)success; /* Suppress unused variable warning */
        
        /* Longer delay between rounds */
        for (volatile int k = 0; k < 20000; k++);
    }
    
    QLOGI("I2C_TEST: === HARDWARE VALIDATION TEST COMPLETE ===");
    QLOGI("I2C_TEST: Check logic analyzer for I2C activity on P0.06/P1.01!");
}