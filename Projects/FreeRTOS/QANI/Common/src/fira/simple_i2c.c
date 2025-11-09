/**
 * @file simple_i2c.c
 * @brief Raw I2C signal generation - NO SDK DEPENDENCIES
 * 
 * This bypasses all Nordic SDK and Qorvo complications.
 * Just generates I2C protocol directly on P0.06 (SCL) and P1.01 (SDA).
 */

#include <stdint.h>
#include <stdbool.h>

// Raw nRF52833 register access
#define NRF_P0_BASE   0x50000000UL
#define NRF_P1_BASE   0x50000300UL

typedef struct {
    volatile uint32_t RESERVED0[321];
    volatile uint32_t OUT;                     // 0x504
    volatile uint32_t OUTSET;                  // 0x508  
    volatile uint32_t OUTCLR;                  // 0x50C
    volatile uint32_t IN;                      // 0x510
    volatile uint32_t DIR;                     // 0x514
    volatile uint32_t DIRSET;                  // 0x518
    volatile uint32_t DIRCLR;                  // 0x51C
    volatile uint32_t LATCH;                   // 0x520
    volatile uint32_t DETECTMODE;              // 0x524
    volatile uint32_t RESERVED1[118];
    volatile uint32_t PIN_CNF[32];             // 0x700-0x77C
} NRF_GPIO_Type;

#define NRF_P0 ((NRF_GPIO_Type*)NRF_P0_BASE)
#define NRF_P1 ((NRF_GPIO_Type*)NRF_P1_BASE)

// I2C pins
#define SCL_PIN 6   // P0.06
#define SDA_PIN 1   // P1.01 (bit 1 of port 1)

// I2C timing (100 kHz)
#define I2C_DELAY_US 5  // 5µs = 100kHz

/**
 * @brief Raw delay function
 */
static void delay_us(uint32_t us) {
    // Further adjusted delay - observed 150ms vs 250ms suggests need for more delay
    volatile uint32_t cycles = us * 13; // Increased from 8 to 13 cycles per µs
    while(cycles--);
}

/**
 * @brief Initialize I2C pins as open-drain outputs
 */
void simple_i2c_init(void) {
    // Configure P0.06 (SCL) as output, open-drain
    NRF_P0->PIN_CNF[SCL_PIN] = 
        (1 << 0) |    // DIR = Output
        (0 << 1) |    // INPUT = Connect
        (0 << 2) |    // PULL = Disabled  
        (6 << 8) |    // DRIVE = Open drain, high drive
        (0 << 16);    // SENSE = Disabled
    
    // Configure P1.01 (SDA) as output, open-drain
    NRF_P1->PIN_CNF[SDA_PIN] = 
        (1 << 0) |    // DIR = Output
        (0 << 1) |    // INPUT = Connect
        (0 << 2) |    // PULL = Disabled
        (6 << 8) |    // DRIVE = Open drain, high drive  
        (0 << 16);    // SENSE = Disabled
    
    // Set as outputs and start high (idle state)
    NRF_P0->DIRSET = (1 << SCL_PIN);
    NRF_P1->DIRSET = (1 << SDA_PIN);
    NRF_P0->OUTSET = (1 << SCL_PIN);  // SCL high
    NRF_P1->OUTSET = (1 << SDA_PIN);  // SDA high
}

/**
 * @brief Generate I2C START condition
 */
static void i2c_start(void) {
    // START: SDA goes low while SCL is high
    NRF_P0->OUTSET = (1 << SCL_PIN);  // SCL high
    NRF_P1->OUTSET = (1 << SDA_PIN);  // SDA high
    delay_us(I2C_DELAY_US);
    
    NRF_P1->OUTCLR = (1 << SDA_PIN);  // SDA low (START)
    delay_us(I2C_DELAY_US);
    
    NRF_P0->OUTCLR = (1 << SCL_PIN);  // SCL low
    delay_us(I2C_DELAY_US);
}

/**
 * @brief Generate I2C STOP condition  
 */
static void i2c_stop(void) {
    // STOP: SDA goes high while SCL is high
    NRF_P1->OUTCLR = (1 << SDA_PIN);  // SDA low
    NRF_P0->OUTCLR = (1 << SCL_PIN);  // SCL low
    delay_us(I2C_DELAY_US);
    
    NRF_P0->OUTSET = (1 << SCL_PIN);  // SCL high
    delay_us(I2C_DELAY_US);
    
    NRF_P1->OUTSET = (1 << SDA_PIN);  // SDA high (STOP)
    delay_us(I2C_DELAY_US);
}

/**
 * @brief Send one byte over I2C
 */
static void i2c_send_byte(uint8_t data) {
    for(int bit = 7; bit >= 0; bit--) {
        // Set SDA according to bit value
        if(data & (1 << bit)) {
            NRF_P1->OUTSET = (1 << SDA_PIN);  // SDA high
        } else {
            NRF_P1->OUTCLR = (1 << SDA_PIN);  // SDA low
        }
        delay_us(I2C_DELAY_US);
        
        // Clock the bit
        NRF_P0->OUTSET = (1 << SCL_PIN);  // SCL high
        delay_us(I2C_DELAY_US);
        NRF_P0->OUTCLR = (1 << SCL_PIN);  // SCL low
        delay_us(I2C_DELAY_US);
    }
    
    // ACK/NACK cycle (we ignore the response)
    NRF_P1->OUTSET = (1 << SDA_PIN);  // Release SDA
    delay_us(I2C_DELAY_US);
    NRF_P0->OUTSET = (1 << SCL_PIN);  // SCL high
    delay_us(I2C_DELAY_US);
    NRF_P0->OUTCLR = (1 << SCL_PIN);  // SCL low
    delay_us(I2C_DELAY_US);
}

/**
 * @brief Send complete I2C transaction with ranging data
 */
void simple_i2c_send_ranging_data(uint16_t distance_cm, float azimuth, float elevation, 
                                 uint8_t status, uint8_t rssi, uint32_t timestamp) {
    
    uint8_t data_packet[16] = {
        0xA5,                                    // Header
        (uint8_t)(distance_cm & 0xFF),           // Distance low byte
        (uint8_t)((distance_cm >> 8) & 0xFF),    // Distance high byte
        (uint8_t)((int16_t)azimuth & 0xFF),      // Azimuth low byte
        (uint8_t)(((int16_t)azimuth >> 8) & 0xFF), // Azimuth high byte
        (uint8_t)((int16_t)elevation & 0xFF),    // Elevation low byte
        (uint8_t)(((int16_t)elevation >> 8) & 0xFF), // Elevation high byte
        status,                                  // Status
        rssi,                                    // RSSI
        (uint8_t)(timestamp & 0xFF),             // Timestamp byte 0
        (uint8_t)((timestamp >> 8) & 0xFF),      // Timestamp byte 1
        (uint8_t)((timestamp >> 16) & 0xFF),     // Timestamp byte 2
        (uint8_t)((timestamp >> 24) & 0xFF),     // Timestamp byte 3
        0x00, 0x00, 0x00                         // Padding
    };
    
    // I2C transaction to address 0x42
    i2c_start();
    i2c_send_byte(0x84);  // Address 0x42 + Write bit (0)
    
    // Send all 16 bytes
    for(int i = 0; i < 16; i++) {
        i2c_send_byte(data_packet[i]);
    }
    
    i2c_stop();
}

/**
 * @brief Test pattern generation - completely independent
 */
void simple_i2c_test_continuous(void) {
    static uint32_t test_counter = 0;
    
    // Initialize once
    simple_i2c_init();
    
    // Run forever - independent of any RTOS or SDK
    while(1) {
        test_counter++;
        
        // HEARTBEAT: Single pulse every iteration (target 5ms, observed 3ms is close)
        NRF_P0->OUTSET = (1 << SCL_PIN);
        NRF_P1->OUTSET = (1 << SDA_PIN);
        delay_us(4000);  // Increased from 2500 to get closer to 5ms
        NRF_P0->OUTCLR = (1 << SCL_PIN);
        NRF_P1->OUTCLR = (1 << SDA_PIN);
        
        // Send actual I2C data every 4 iterations (every 1 second at 250ms period)
        if(test_counter % 4 == 0) {
            // Wait after heartbeat
            delay_us(30000);  // Increased delay
            
            // MARKER: Long pulse to indicate I2C transmission starting
            NRF_P0->OUTSET = (1 << SCL_PIN);
            NRF_P1->OUTSET = (1 << SDA_PIN);
            delay_us(15000);  // Increased for longer marker pulse
            NRF_P0->OUTCLR = (1 << SCL_PIN);
            NRF_P1->OUTCLR = (1 << SDA_PIN);
            
            delay_us(8000);  // Gap before I2C
            
            // Send real I2C protocol data
            simple_i2c_send_ranging_data(
                100 + (test_counter / 4),     // Distance increments each second
                45.0f,                        // Azimuth
                -15.0f,                       // Elevation
                1,                            // Status = 1 (valid)
                180,                          // RSSI
                test_counter * 250            // Timestamp (ms)
            );
            
            delay_us(8000);  // Gap after I2C
            
            // SUCCESS: Double pulse to indicate I2C transmission completed  
            for(int success = 0; success < 2; success++) {
                NRF_P0->OUTSET = (1 << SCL_PIN);
                NRF_P1->OUTSET = (1 << SDA_PIN);
                delay_us(2000);  // Increased for more visible success pulses
                NRF_P0->OUTCLR = (1 << SCL_PIN);
                NRF_P1->OUTCLR = (1 << SDA_PIN);
                delay_us(2000);  // Gap between success pulses
            }
        }
        
        // Main loop delay to achieve 250ms period (observed 150ms suggests need for more delay)
        delay_us(200000);  // Increased from 125ms to compensate for faster than expected timing
    }
}