#include "gpio_test.h"
#include "nrf.h"

// Use LED pins from DWM3001CDK board and I2C test pins
#define TEST_PIN_LED1    4  // BSP_LED_0
#define TEST_PIN_LED2    5  // BSP_LED_1
#define TEST_PIN_SDA     26 // I2C SDA pin
#define TEST_PIN_SCL     27 // I2C SCL pin

static volatile uint32_t heartbeat = 0;

// Simple delay that doesn't rely on complex libraries
static void simple_delay(volatile uint32_t count)
{
    for (volatile uint32_t i = 0; i < count; i++)
    {
        __NOP();
        heartbeat++;  // Show we're alive
    }
}

void gpio_test_init(void) {
    // Configure pins 4, 5, 26, and 27 as outputs with standard drive strength
    // Pin 4 (LED1)
    NRF_P0->PIN_CNF[4] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
                         (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
                         (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
                         (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
                         (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
    
    // Pin 5 (LED2)  
    NRF_P0->PIN_CNF[5] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
                         (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
                         (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
                         (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
                         (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
    
    // Pin 26 (I2C SDA)
    NRF_P0->PIN_CNF[26] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
                          (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
                          (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
                          (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
                          (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
    
    // Pin 27 (I2C SCL)
    NRF_P0->PIN_CNF[27] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
                          (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
                          (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
                          (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
                          (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
    
    // Set pins as outputs in direction register
    NRF_P0->DIRSET = (1 << 4) | (1 << 5) | (1 << 26) | (1 << 27);
    
    // Start with all pins LOW
    NRF_P0->OUTCLR = (1 << 4) | (1 << 5) | (1 << 26) | (1 << 27);
}

void gpio_test_toggle_pins(void)
{
    // Infinite loop - continuous testing
    while (1)
    {
        // Phase 1: LED pins test - long periods (2 seconds each)
        // This should be visible both on LEDs and logic analyzer
        
        // LEDs OFF (high for active-low LEDs), other pins LOW  
        NRF_P0->OUTSET = (1 << TEST_PIN_LED1) | (1 << TEST_PIN_LED2);
        NRF_P0->OUTCLR = (1 << TEST_PIN_SDA) | (1 << TEST_PIN_SCL);
        simple_delay(32000000);  // ~2 seconds
        
        // LEDs ON (low for active-low LEDs), other pins HIGH
        NRF_P0->OUTCLR = (1 << TEST_PIN_LED1) | (1 << TEST_PIN_LED2);
        NRF_P0->OUTSET = (1 << TEST_PIN_SDA) | (1 << TEST_PIN_SCL);
        simple_delay(32000000);  // ~2 seconds
        
        // Phase 2: Fast toggle all pins for logic analyzer
        for (int i = 0; i < 100; i++)
        {
            // All high
            NRF_P0->OUTSET = (1 << TEST_PIN_LED1) | (1 << TEST_PIN_LED2) | 
                             (1 << TEST_PIN_SDA) | (1 << TEST_PIN_SCL);
            simple_delay(160000);  // ~10ms
            
            // All low  
            NRF_P0->OUTCLR = (1 << TEST_PIN_LED1) | (1 << TEST_PIN_LED2) | 
                             (1 << TEST_PIN_SDA) | (1 << TEST_PIN_SCL);
            simple_delay(160000);  // ~10ms
        }
        
        // Phase 3: Individual pin test
        for (int pin = 0; pin < 4; pin++)
        {
            uint32_t test_pins[] = {TEST_PIN_LED1, TEST_PIN_LED2, TEST_PIN_SDA, TEST_PIN_SCL};
            uint32_t pin_mask = (1 << test_pins[pin]);
            
            for (int i = 0; i < 20; i++)
            {
                NRF_P0->OUTSET = pin_mask;
                simple_delay(80000);   // ~5ms
                NRF_P0->OUTCLR = pin_mask;
                simple_delay(80000);   // ~5ms
            }
        }
    }
}