#include "nrf.h"
#include "i2c_direct_test.h"

// I2C pins for DWM3001CDK
#define I2C_SDA_PIN    26
#define I2C_SCL_PIN    27

// Simple delay function
static void simple_delay(volatile uint32_t count)
{
    for (volatile uint32_t i = 0; i < count; i++)
    {
        __NOP();
    }
}

void i2c_direct_test_init(void)
{
    // Configure pins as GPIO outputs first for bit-banging I2C
    // SDA Pin 26
    NRF_P0->PIN_CNF[I2C_SDA_PIN] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
                                    (GPIO_PIN_CNF_INPUT_Connect << GPIO_PIN_CNF_INPUT_Pos) |
                                    (GPIO_PIN_CNF_PULL_Pullup << GPIO_PIN_CNF_PULL_Pos) |
                                    (GPIO_PIN_CNF_DRIVE_S0D1 << GPIO_PIN_CNF_DRIVE_Pos) |  // Open drain
                                    (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
    
    // SCL Pin 27
    NRF_P0->PIN_CNF[I2C_SCL_PIN] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
                                    (GPIO_PIN_CNF_INPUT_Connect << GPIO_PIN_CNF_INPUT_Pos) |
                                    (GPIO_PIN_CNF_PULL_Pullup << GPIO_PIN_CNF_PULL_Pos) |
                                    (GPIO_PIN_CNF_DRIVE_S0D1 << GPIO_PIN_CNF_DRIVE_Pos) |  // Open drain
                                    (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
    
    // Set as outputs
    NRF_P0->DIRSET = (1 << I2C_SDA_PIN) | (1 << I2C_SCL_PIN);
    
    // Start with both lines HIGH (idle state)
    NRF_P0->OUTSET = (1 << I2C_SDA_PIN) | (1 << I2C_SCL_PIN);
}

// Bit-bang I2C start condition
static void i2c_start(void)
{
    // Start condition: SDA goes LOW while SCL is HIGH
    NRF_P0->OUTSET = (1 << I2C_SCL_PIN);    // SCL HIGH
    simple_delay(100);
    NRF_P0->OUTSET = (1 << I2C_SDA_PIN);    // SDA HIGH
    simple_delay(100);
    NRF_P0->OUTCLR = (1 << I2C_SDA_PIN);    // SDA LOW (start condition)
    simple_delay(100);
    NRF_P0->OUTCLR = (1 << I2C_SCL_PIN);    // SCL LOW
    simple_delay(100);
}

// Bit-bang I2C stop condition
static void i2c_stop(void)
{
    // Stop condition: SDA goes HIGH while SCL is HIGH
    NRF_P0->OUTCLR = (1 << I2C_SDA_PIN);    // SDA LOW
    simple_delay(100);
    NRF_P0->OUTSET = (1 << I2C_SCL_PIN);    // SCL HIGH
    simple_delay(100);
    NRF_P0->OUTSET = (1 << I2C_SDA_PIN);    // SDA HIGH (stop condition)
    simple_delay(100);
}

// Bit-bang I2C write byte
static void i2c_write_byte(uint8_t data)
{
    for (int i = 7; i >= 0; i--)
    {
        // Set data bit
        if (data & (1 << i))
        {
            NRF_P0->OUTSET = (1 << I2C_SDA_PIN);    // SDA HIGH
        }
        else
        {
            NRF_P0->OUTCLR = (1 << I2C_SDA_PIN);    // SDA LOW
        }
        simple_delay(50);
        
        // Clock pulse
        NRF_P0->OUTSET = (1 << I2C_SCL_PIN);    // SCL HIGH
        simple_delay(100);
        NRF_P0->OUTCLR = (1 << I2C_SCL_PIN);    // SCL LOW
        simple_delay(50);
    }
    
    // ACK/NACK bit (we don't care about response for this test)
    NRF_P0->OUTSET = (1 << I2C_SDA_PIN);    // Release SDA
    simple_delay(50);
    NRF_P0->OUTSET = (1 << I2C_SCL_PIN);    // SCL HIGH
    simple_delay(100);
    NRF_P0->OUTCLR = (1 << I2C_SCL_PIN);    // SCL LOW
    simple_delay(50);
}

void i2c_direct_test_send_pattern(void)
{
    // Send 5 different I2C patterns for easy logic analyzer identification
    for (int test = 0; test < 5; test++)
    {
        i2c_start();
        
        // Send address byte (0x42 << 1) | 0 = 0x84 (write)
        i2c_write_byte(0x84);
        
        // Send test pattern data
        i2c_write_byte(0xAA);  // Pattern byte 1
        i2c_write_byte(0x55);  // Pattern byte 2  
        i2c_write_byte(test);  // Test number (0-4)
        i2c_write_byte(0xFF);  // Pattern byte 4
        
        i2c_stop();
        
        // Delay between transmissions
        simple_delay(500000);  // ~50ms delay
    }
}

void i2c_direct_test_continuous(void)
{
    while (1)
    {
        i2c_direct_test_send_pattern();
        simple_delay(2000000);  // ~200ms between pattern sets
    }
}