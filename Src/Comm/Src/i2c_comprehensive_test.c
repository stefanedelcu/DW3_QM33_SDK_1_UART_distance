#include "i2c_comprehensive_test.h"
#include "nrf_gpio.h"
#include "nrf_twi.h"
#include "nrfx_twi.h"
#include "nrf_delay.h"
#include "app_util_platform.h"
#include "qlog.h"
#include "nrf.h"

// I2C pins - User requested: P0.06 and P1.01
#define I2C_SCL_PIN     6   // Clock on P0.06
#define I2C_SDA_PIN     33  // Data on P1.01 (GPIO 33)
#define I2C_SLAVE_ADDR  0x48

// LED pins for visual feedback
#define LED1_PIN        4
#define LED2_PIN        5

static const nrfx_twi_t m_twi = NRFX_TWI_INSTANCE(1);
static volatile bool twi_tx_done = false;
static volatile bool twi_error = false;

// TWI event handler
static void twi_handler(nrfx_twi_evt_t const * p_event, void * p_context)
{
    switch (p_event->type)
    {
        case NRFX_TWI_EVT_DONE:
            twi_tx_done = true;
            nrf_gpio_pin_toggle(LED1_PIN); // Toggle LED1 on success
            QLOGI("TWI: Transfer complete");
            break;
            
        case NRFX_TWI_EVT_ADDRESS_NACK:
            twi_error = true;
            QLOGE("TWI: Address NACK");
            break;
            
        case NRFX_TWI_EVT_DATA_NACK:
            twi_error = true;
            QLOGE("TWI: Data NACK");
            break;
            
        default:
            twi_error = true;
            QLOGE("TWI: Unknown event %d", p_event->type);
            break;
    }
}

void i2c_comprehensive_test_init(void)
{
    QLOGI("=== I2C Comprehensive Test Init ===");
    
    // Initialize LEDs
    nrf_gpio_cfg_output(LED1_PIN);
    nrf_gpio_cfg_output(LED2_PIN);
    nrf_gpio_pin_clear(LED1_PIN);
    nrf_gpio_pin_clear(LED2_PIN);
    
    QLOGI("LEDs initialized");
}

void i2c_comprehensive_test_pin_config(void)
{
    QLOGI("=== Testing Pin Configuration ===");
    
    // Test basic GPIO functionality first
    nrf_gpio_cfg_output(I2C_SCL_PIN);
    nrf_gpio_cfg_output(I2C_SDA_PIN);
    
    QLOGI("Testing GPIO output on I2C pins...");
    for (int i = 0; i < 10; i++)
    {
        nrf_gpio_pin_set(I2C_SCL_PIN);
        nrf_gpio_pin_set(I2C_SDA_PIN);
        nrf_delay_us(100);
        nrf_gpio_pin_clear(I2C_SCL_PIN);
        nrf_gpio_pin_clear(I2C_SDA_PIN);
        nrf_delay_us(100);
    }
    
    QLOGI("GPIO test complete - should see signals on logic analyzer");
    
    // Now configure for I2C with pullups
    nrf_gpio_cfg(I2C_SCL_PIN,
                 NRF_GPIO_PIN_DIR_INPUT,
                 NRF_GPIO_PIN_INPUT_DISCONNECT,
                 NRF_GPIO_PIN_PULLUP,
                 NRF_GPIO_PIN_S0D1,  // Open drain with drive strength
                 NRF_GPIO_PIN_NOSENSE);
                 
    nrf_gpio_cfg(I2C_SDA_PIN,
                 NRF_GPIO_PIN_DIR_INPUT,
                 NRF_GPIO_PIN_INPUT_DISCONNECT,
                 NRF_GPIO_PIN_PULLUP,
                 NRF_GPIO_PIN_S0D1,  // Open drain with drive strength
                 NRF_GPIO_PIN_NOSENSE);
    
    QLOGI("I2C pin configuration complete");
    
    // Check pin states
    bool scl_state = nrf_gpio_pin_read(I2C_SCL_PIN);
    bool sda_state = nrf_gpio_pin_read(I2C_SDA_PIN);
    QLOGI("Pin states - SCL: %d, SDA: %d (should both be 1 with pullups)", (int)scl_state, (int)sda_state);
    (void)scl_state; // Suppress unused variable warning
    (void)sda_state; // Suppress unused variable warning
}

void i2c_comprehensive_test_twi_registers(void)
{
    QLOGI("=== Testing TWI Register Configuration ===");
    
    // Check if TWI1 peripheral is available
    QLOGI("TWI1 base address: 0x%08X", (uint32_t)NRF_TWI1);
    
    // Manual TWI1 configuration
    NRF_TWI1->ENABLE = TWI_ENABLE_ENABLE_Disabled;
    nrf_delay_ms(1);
    
    // Configure pins
    NRF_TWI1->PSELSCL = I2C_SCL_PIN;
    NRF_TWI1->PSELSDA = I2C_SDA_PIN;
    
    // Configure frequency (100kHz)
    NRF_TWI1->FREQUENCY = TWI_FREQUENCY_FREQUENCY_K100;
    
    // Clear events
    NRF_TWI1->EVENTS_RXDREADY = 0;
    NRF_TWI1->EVENTS_ERROR = 0;
    NRF_TWI1->EVENTS_STOPPED = 0;
    NRF_TWI1->EVENTS_TXDSENT = 0;
    
    // Enable TWI
    NRF_TWI1->ENABLE = TWI_ENABLE_ENABLE_Enabled;
    
    QLOGI("TWI1 Registers after config:");
    QLOGI("  ENABLE: 0x%08X", NRF_TWI1->ENABLE);
    QLOGI("  PSELSCL: %d", NRF_TWI1->PSELSCL);
    QLOGI("  PSELSDA: %d", NRF_TWI1->PSELSDA);
    QLOGI("  FREQUENCY: 0x%08X", NRF_TWI1->FREQUENCY);
    
    // Test simple transmission
    QLOGI("Testing manual TWI transmission...");
    
    // Set address and start condition
    NRF_TWI1->ADDRESS = I2C_SLAVE_ADDR;
    NRF_TWI1->TXD = 0xAA; // Test byte
    NRF_TWI1->TASKS_STARTTX = 1;
    
    // Wait for event with timeout
    int timeout = 1000;
    while (timeout-- > 0)
    {
        if (NRF_TWI1->EVENTS_TXDSENT)
        {
            QLOGI("TWI: TXDSENT event occurred");
            NRF_TWI1->EVENTS_TXDSENT = 0;
            break;
        }
        if (NRF_TWI1->EVENTS_ERROR)
        {
            QLOGI("TWI: ERROR event occurred - ERRORSRC: 0x%08X", NRF_TWI1->ERRORSRC);
            NRF_TWI1->EVENTS_ERROR = 0;
            break;
        }
        nrf_delay_us(10);
    }
    
    if (timeout <= 0)
    {
        QLOGE("TWI: Transmission timeout");
    }
    
    // Stop transmission
    NRF_TWI1->TASKS_STOP = 1;
    
    // Wait for stop
    timeout = 1000;
    while (timeout-- > 0 && !NRF_TWI1->EVENTS_STOPPED)
    {
        nrf_delay_us(10);
    }
    
    if (NRF_TWI1->EVENTS_STOPPED)
    {
        QLOGI("TWI: STOPPED event occurred");
        NRF_TWI1->EVENTS_STOPPED = 0;
    }
    else
    {
        QLOGE("TWI: Stop timeout");
    }
    
    // Disable TWI
    NRF_TWI1->ENABLE = TWI_ENABLE_ENABLE_Disabled;
}

void i2c_comprehensive_test_bitbang_full(void)
{
    QLOGI("=== Testing Full I2C Bit-bang Implementation ===");
    
    // Configure pins as open-drain outputs with pullups
    nrf_gpio_cfg(I2C_SCL_PIN,
                 NRF_GPIO_PIN_DIR_OUTPUT,
                 NRF_GPIO_PIN_INPUT_CONNECT,
                 NRF_GPIO_PIN_PULLUP,
                 NRF_GPIO_PIN_S0D1,
                 NRF_GPIO_PIN_NOSENSE);
                 
    nrf_gpio_cfg(I2C_SDA_PIN,
                 NRF_GPIO_PIN_DIR_OUTPUT,
                 NRF_GPIO_PIN_INPUT_CONNECT,
                 NRF_GPIO_PIN_PULLUP,
                 NRF_GPIO_PIN_S0D1,
                 NRF_GPIO_PIN_NOSENSE);
    
    // Start with both lines high
    nrf_gpio_pin_set(I2C_SCL_PIN);
    nrf_gpio_pin_set(I2C_SDA_PIN);
    nrf_delay_us(10);
    
    QLOGI("Starting I2C bit-bang transmission...");
    nrf_gpio_pin_set(LED2_PIN); // Indicate start
    
    // I2C Start condition
    nrf_gpio_pin_clear(I2C_SDA_PIN); // SDA low while SCL high
    nrf_delay_us(5);
    nrf_gpio_pin_clear(I2C_SCL_PIN); // SCL low
    nrf_delay_us(5);
    
    // Send address byte (0x48 << 1 | 0 for write = 0x90)
    uint8_t addr_byte = (I2C_SLAVE_ADDR << 1) | 0;
    for (int bit = 7; bit >= 0; bit--)
    {
        // Set data bit
        if (addr_byte & (1 << bit))
            nrf_gpio_pin_set(I2C_SDA_PIN);
        else
            nrf_gpio_pin_clear(I2C_SDA_PIN);
        
        nrf_delay_us(2);
        nrf_gpio_pin_set(I2C_SCL_PIN);   // Clock high
        nrf_delay_us(5);
        nrf_gpio_pin_clear(I2C_SCL_PIN); // Clock low
        nrf_delay_us(2);
    }
    
    // ACK bit (release SDA)
    nrf_gpio_pin_set(I2C_SDA_PIN);
    nrf_delay_us(2);
    nrf_gpio_pin_set(I2C_SCL_PIN);
    nrf_delay_us(5);
    bool ack = !nrf_gpio_pin_read(I2C_SDA_PIN);
    nrf_gpio_pin_clear(I2C_SCL_PIN);
    nrf_delay_us(2);
    
    QLOGI("Address ACK received: %s", ack ? "YES" : "NO");
    (void)ack; // Suppress unused variable warning
    
    // Send data bytes
    uint8_t test_data[] = {0xAA, 0x55, 0xCC, 0x33};
    for (int byte_idx = 0; byte_idx < 4; byte_idx++)
    {
        uint8_t data_byte = test_data[byte_idx];
        for (int bit = 7; bit >= 0; bit--)
        {
            if (data_byte & (1 << bit))
                nrf_gpio_pin_set(I2C_SDA_PIN);
            else
                nrf_gpio_pin_clear(I2C_SDA_PIN);
            
            nrf_delay_us(2);
            nrf_gpio_pin_set(I2C_SCL_PIN);
            nrf_delay_us(5);
            nrf_gpio_pin_clear(I2C_SCL_PIN);
            nrf_delay_us(2);
        }
        
        // ACK bit
        nrf_gpio_pin_set(I2C_SDA_PIN);
        nrf_delay_us(2);
        nrf_gpio_pin_set(I2C_SCL_PIN);
        nrf_delay_us(5);
        ack = !nrf_gpio_pin_read(I2C_SDA_PIN);
        nrf_gpio_pin_clear(I2C_SCL_PIN);
        nrf_delay_us(2);
        
        QLOGI("Data byte %d (0x%02X) ACK: %s", byte_idx, data_byte, ack ? "YES" : "NO");
    }
    
    // I2C Stop condition
    nrf_gpio_pin_clear(I2C_SDA_PIN); // SDA low
    nrf_delay_us(2);
    nrf_gpio_pin_set(I2C_SCL_PIN);   // SCL high
    nrf_delay_us(5);
    nrf_gpio_pin_set(I2C_SDA_PIN);   // SDA high while SCL high
    nrf_delay_us(10);
    
    nrf_gpio_pin_clear(LED2_PIN); // Indicate end
    QLOGI("I2C bit-bang transmission complete");
}

void i2c_comprehensive_test_run(void)
{
    QLOGI("=== Starting Comprehensive I2C Test ===");
    
    // Test 1: Pin configuration and GPIO functionality
    i2c_comprehensive_test_pin_config();
    nrf_delay_ms(100);
    
    // Test 2: TWI register manipulation  
    i2c_comprehensive_test_twi_registers();
    nrf_delay_ms(100);
    
    // Test 3: Full bit-bang implementation
    i2c_comprehensive_test_bitbang_full();
    nrf_delay_ms(100);
    
    // Test 4: NRFX driver test
    QLOGI("=== Testing NRFX TWI Driver ===");
    
    const nrfx_twi_config_t twi_config = {
        .scl                = I2C_SCL_PIN,
        .sda                = I2C_SDA_PIN,
        .frequency          = NRF_TWI_FREQ_100K,
        .interrupt_priority = APP_IRQ_PRIORITY_HIGH,
        .hold_bus_uninit    = false
    };
    
    ret_code_t err_code = nrfx_twi_init(&m_twi, &twi_config, twi_handler, NULL);
    if (err_code != NRF_SUCCESS)
    {
        QLOGE("NRFX TWI init failed: 0x%08X", err_code);
        return;
    }
    
    nrfx_twi_enable(&m_twi);
    QLOGI("NRFX TWI driver initialized");
    
    // Test transmission
    uint8_t test_data[] = {0x12, 0x34, 0x56, 0x78};
    twi_tx_done = false;
    twi_error = false;
    
    err_code = nrfx_twi_tx(&m_twi, I2C_SLAVE_ADDR, test_data, sizeof(test_data), false);
    if (err_code != NRF_SUCCESS)
    {
        QLOGE("NRFX TWI tx failed: 0x%08X", err_code);
    }
    else
    {
        QLOGI("NRFX TWI transmission started...");
        
        // Wait for completion
        int timeout = 1000;
        while (timeout-- > 0 && !twi_tx_done && !twi_error)
        {
            nrf_delay_ms(1);
        }
        
        if (twi_tx_done)
        {
            QLOGI("NRFX TWI transmission completed successfully");
        }
        else if (twi_error)
        {
            QLOGE("NRFX TWI transmission failed");
        }
        else
        {
            QLOGE("NRFX TWI transmission timeout");
        }
    }
    
    nrfx_twi_disable(&m_twi);
    nrfx_twi_uninit(&m_twi);
    
    QLOGI("=== Comprehensive I2C Test Complete ===");
}