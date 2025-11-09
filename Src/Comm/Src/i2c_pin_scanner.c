#include "i2c_pin_scanner.h"
#include "nrf_gpio.h"
#include "nrfx_twi.h"
#include "nrf_delay.h"
#include "qlog.h"
#include "nrf.h"

// LED pins for visual feedback
#define LED1_PIN        4
#define LED2_PIN        5

// Possible I2C pin combinations to test
typedef struct {
    uint8_t scl_pin;
    uint8_t sda_pin;
    const char* description;
} i2c_pin_combo_t;

static const i2c_pin_combo_t pin_combinations[] = {
    {32, 26, "DW_GP5 (32) + Pin 26"},
    {32, 31, "DW_GP5 (32) + Pin 31"},  
    {32, 30, "DW_GP5 (32) + Pin 30"},
    {32, 27, "DW_GP5 (32) + Pin 27"},
    {32, 28, "DW_GP5 (32) + Pin 28"},
    {23, 26, "Pin 23 + Pin 26"},
    {27, 26, "Pin 27 + Pin 26"},
    {29, 28, "Pin 29 + Pin 28"},
    {30, 31, "Pin 30 + Pin 31"}
};

#define NUM_PIN_COMBINATIONS (sizeof(pin_combinations) / sizeof(pin_combinations[0]))

static const nrfx_twi_t m_twi_scanner = NRFX_TWI_INSTANCE(1);
static volatile bool twi_tx_done = false;
static volatile bool twi_error = false;

// TWI event handler for pin scanning
static void twi_scanner_handler(nrfx_twi_evt_t const * p_event, void * p_context)
{
    switch (p_event->type)
    {
        case NRFX_TWI_EVT_DONE:
            twi_tx_done = true;
            nrf_gpio_pin_toggle(LED1_PIN); // Toggle LED1 on success
            break;
            
        case NRFX_TWI_EVT_ADDRESS_NACK:
        case NRFX_TWI_EVT_DATA_NACK:
        default:
            twi_error = true;
            break;
    }
}

void i2c_pin_scanner_init(void)
{
    QLOGI("=== I2C Pin Scanner Init ===");
    
    // Initialize LEDs
    nrf_gpio_cfg_output(LED1_PIN);
    nrf_gpio_cfg_output(LED2_PIN);
    nrf_gpio_pin_clear(LED1_PIN);
    nrf_gpio_pin_clear(LED2_PIN);
    
    QLOGI("Pin scanner initialized");
}

static bool test_pin_combination(uint8_t scl_pin, uint8_t sda_pin)
{
    ret_code_t err_code;
    bool success = false;
    
    QLOGI("Testing SCL=%d, SDA=%d", scl_pin, sda_pin);
    
    // Configure TWI with these pins
    const nrfx_twi_config_t twi_config = {
        .scl                = scl_pin,
        .sda                = sda_pin,
        .frequency          = NRF_TWI_FREQ_100K,
        .interrupt_priority = APP_IRQ_PRIORITY_HIGH,
        .hold_bus_uninit    = false
    };
    
    // Initialize TWI
    err_code = nrfx_twi_init(&m_twi_scanner, &twi_config, twi_scanner_handler, NULL);
    if (err_code != NRF_SUCCESS)
    {
        QLOGE("TWI init failed for SCL=%d, SDA=%d: 0x%08X", scl_pin, sda_pin, err_code);
        return false;
    }
    
    nrfx_twi_enable(&m_twi_scanner);
    
    // Test transmission
    uint8_t test_data[] = {0xAA, 0x55};
    twi_tx_done = false;
    twi_error = false;
    
    err_code = nrfx_twi_tx(&m_twi_scanner, 0x48, test_data, sizeof(test_data), false);
    if (err_code == NRF_SUCCESS)
    {
        // Wait for completion
        int timeout = 100; // 100ms timeout
        while (timeout-- > 0 && !twi_tx_done && !twi_error)
        {
            nrf_delay_ms(1);
        }
        
        if (twi_tx_done)
        {
            QLOGI("SUCCESS: TWI transmission completed on SCL=%d, SDA=%d", scl_pin, sda_pin);
            success = true;
            
            // Visual indication
            nrf_gpio_pin_set(LED2_PIN);
            nrf_delay_ms(500);
            nrf_gpio_pin_clear(LED2_PIN);
        }
        else if (twi_error)
        {
            QLOGI("TWI error on SCL=%d, SDA=%d", scl_pin, sda_pin);
        }
        else
        {
            QLOGI("TWI timeout on SCL=%d, SDA=%d", scl_pin, sda_pin);
        }
    }
    else
    {
        QLOGE("TWI tx start failed for SCL=%d, SDA=%d: 0x%08X", scl_pin, sda_pin, err_code);
    }
    
    // Cleanup
    nrfx_twi_disable(&m_twi_scanner);
    nrfx_twi_uninit(&m_twi_scanner);
    
    return success;
}

void i2c_pin_scanner_test_combinations(void)
{
    QLOGI("=== Scanning I2C Pin Combinations ===");
    
    bool found_working_combo = false;
    
    for (int i = 0; i < NUM_PIN_COMBINATIONS; i++)
    {
        const i2c_pin_combo_t* combo = &pin_combinations[i];
        
        QLOGI("Testing combination %d: %s", i + 1, combo->description);
        
        if (test_pin_combination(combo->scl_pin, combo->sda_pin))
        {
            QLOGI("*** WORKING COMBINATION FOUND: %s ***", combo->description);
            found_working_combo = true;
            
            // Flash both LEDs to indicate success
            for (int flash = 0; flash < 5; flash++)
            {
                nrf_gpio_pin_set(LED1_PIN);
                nrf_gpio_pin_set(LED2_PIN);
                nrf_delay_ms(200);
                nrf_gpio_pin_clear(LED1_PIN);
                nrf_gpio_pin_clear(LED2_PIN);
                nrf_delay_ms(200);
            }
        }
        
        nrf_delay_ms(100); // Brief pause between tests
    }
    
    if (!found_working_combo)
    {
        QLOGE("No working I2C pin combination found!");
    }
    
    QLOGI("=== Pin Scanning Complete ===");
}