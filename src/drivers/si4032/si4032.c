#include "drivers/hal/spi.h"
#include "drivers/hal/hal.h"
#include "drivers/hal/delay.h"
#ifndef RS41_RSM4x4
    #include <stm32f1xx_hal.h>
#else
    #include <stm32l4xx_hal.h>
#endif

#include "gpio.h"
#include "si4032.h"
#include "log.h"

#define SPI_WRITE_FLAG 0x80

#define SI4032_CLOCK 26.0f
#define EXPECTED_SI4032_CLOCK 30

static inline uint8_t si4032_write(uint8_t reg, uint8_t value)
{
    return spi_send_and_receive(BANK_NSEL, PIN_NSEL, ((reg | SPI_WRITE_FLAG) << 8U) | value);
}

static inline uint8_t si4032_read(uint8_t reg)
{
    return spi_send_and_receive(BANK_NSEL, PIN_NSEL, (reg << 8U) | 0xFFU);
}

void si4032_soft_reset()
{
    si4032_write(0x07, 0x80);
}

void si4032_enable_tx()
{
    // Modified to set the PLL and Crystal enable bits to high. Not sure if this makes much difference.
    si4032_write(0x07, 0x0B);
}

void si4032_inhibit_tx()
{
    // Sleep mode, but with PLL idle mode enabled, in an attempt to reduce drift on key-up.
    si4032_write(0x07, 0x03);
}

void si4032_disable_tx()
{
    si4032_write(0x07, 0x00);
}

// Returns number of bytes sent from *data
// If less than len, remaining bytes will need to be used to top up the buffer
uint16_t si4032_start_tx(uint8_t *data, int len)
{
    const uint8_t buffer_size = 64;

    // READY mode (crystal on): FIFO writes are lost while the chip is in standby, which is
    // where the previous transmission may have left it
    si4032_write(0x07, 0x01);
    delay_ms(2);

    // No TX header
    // Fixed packet length (don't transmit length)
    si4032_write(0x33, 0b00001000);

    // Clear fifo
    si4032_write(0x08, 1);
    si4032_write(0x08, 0);

    // set almost full threshold to buffer_size
    si4032_write(0x7C, buffer_size);

    // set almost empty threshold
    si4032_write(0x7D, 16);

    // enable interrupts
    si4032_write(0x05, 0b11100100);

    // Clear fifo underflow interrupt, along with other interrupts
    si4032_read(0x03);

    // disable packet handler - just transmit whatever's in the FIFO
    si4032_write(0x30, 0x00);

    // Set packet length (max 255 bytes)
    si4032_write(0x3E, len);

    // Fill our FIFO
    int fifo_len = len;
    if (fifo_len > buffer_size) {
        fifo_len = buffer_size;
    }
    for (int i = 0; i < fifo_len; i++) {
        si4032_write(0x7F, data[i]);
    }

    // Start transmitting
    si4032_write(0x07, 0x09);

    return fifo_len;
}

// Add additional bytes to the si4032's FIFO buffer
// Needed for large packets that don't fit in its buffer.
// Keep refilling it while transmitting
// Returns number of bytes taken from *data
// If less than len, you will need to keep calling this
uint16_t si4032_refill_buffer(uint8_t *data, int len, bool *overflow)
{
    // Top up only when the FIFO is almost empty (at or below the 0x7D threshold of 16 bytes),
    // with at most 64 - 16 - 1 bytes, so the 64-byte FIFO never overflows
    const int chunk = 64 - 16 - 1;
    int i = 0;
    uint32_t idle_us = 0;

    while (i < len) {
        uint8_t interrupts = si4032_read(0x03);
        if (interrupts & 0x80) {
            *overflow = true;   // ifferr: FIFO underflow / overflow
        }
        if (interrupts & 0x20) {
            for (int n = 0; n < chunk && i < len; n++) {
                si4032_write(0x7F, data[i++]);
            }
            idle_us = 0;
        } else {
            delay_us(100);
            idle_us += 100;
            if (idle_us > 1000000) {
                break;   // the FIFO never drained: give up instead of hanging
            }
        }
    }

    return i;
}

int si4032_wait_for_tx_complete(int timeout_ms)
{
    for (int i = 0; i < timeout_ms; i++) {
        uint8_t status = si4032_read(0x03);

        // ipksent is set
        if (status & 0x04) {
            return HAL_OK;
        }

        delay_ms(1);
    }

    // clear txon manually
    si4032_write(0x07, 0x00);

    return HAL_TIMEOUT;
}

void si4032_use_direct_mode(bool use)
{
    HAL_GPIO_WritePin(BANK_NSEL, PIN_NSEL, use ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void si4032_set_tx_frequency(const float frequency_mhz)
{
    uint8_t hbsel = (uint8_t) ((frequency_mhz * (30.0f / SI4032_CLOCK)) >= 480.0f ? 1 : 0);

    uint8_t fb = (uint8_t) ((((uint8_t) ((frequency_mhz * (30.0f / SI4032_CLOCK)) / 10) - 24) - (24 * hbsel)) /
                            (1 + hbsel));
    uint8_t gen_div = 3;  // constant - not possible to change!
    uint16_t fc = (uint16_t) (((frequency_mhz / ((SI4032_CLOCK / gen_div) * (hbsel + 1))) - fb - 24) * 64000);
#ifdef RADIO_LOGGING_ENABLE
    log_info("Setting tx frequency to %ld\n", (uint32_t) (1000000 * frequency_mhz));
#endif
    si4032_write(0x75, (uint8_t) (0b01000000 | (fb & 0b11111) | ((hbsel & 0b1) << 5)));
    si4032_write(0x76, (uint8_t) (((uint16_t) fc >> 8U) & 0xffU));
    si4032_write(0x77, (uint8_t) ((uint16_t) fc & 0xff));
}

void si4032_set_data_rate(const uint32_t rate_bps)
{
    uint32_t rate = (uint64_t) rate_bps * (1 << 21) * EXPECTED_SI4032_CLOCK / 1000000 / SI4032_CLOCK;

#ifdef RADIO_LOGGING_ENABLE
    log_info("Rate BPS:   %lu\n", rate_bps);
    log_info("Rate (raw): %lu\n", rate);
#endif

    si4032_write(0x6E, rate >> 8);
    si4032_write(0x6F, rate & 0xFF);
    si4032_write(0x70, 0b00100000);
}

void si4032_set_tx_power(uint8_t power)
{
    si4032_write(0x6D, power & 0x7U);
}

/**
 * The frequency offset can be calculated as Offset = 156.25 Hz x (hbsel + 1) x fo[7:0]. fo[9:0] is a twos complement value. fo[9] is the sign bit.
 * For 70cm band hbsel is 1, so offset step is 312.5 Hz
 */
void si4032_set_frequency_offset(uint16_t offset)
{
    si4032_write(0x73, offset);
    si4032_write(0x74, 0);
}

inline void si4032_set_frequency_offset_small(uint8_t offset)
{
    si4032_write(0x73, offset);
}

void si4032_set_frequency_deviation(uint8_t deviation)
{
    // The frequency deviation can be calculated: Fd = 625 Hz x fd[8:0].
    // Zero disables deviation between 0/1 bits
    si4032_write(0x72, deviation);
}

void si4032_set_modulation_type(si4032_modulation_type type)
{
    uint8_t value;
    switch (type) {
        case SI4032_MODULATION_TYPE_NONE:
            // No modulation (for modulating via frequency offset, e.g. for RTTY)
            value = 0x00;
            break;
        case SI4032_MODULATION_TYPE_OOK:
            // Direct Async Mode with OOK modulation
            value = 0b00010001;
            break;
        case SI4032_MODULATION_TYPE_FSK:
            // Direct Async Mode with FSK modulation
            value = 0b00010010;
            break;
        case SI4032_MODULATION_TYPE_FIFO_FSK:
            // FIFO with FSK modulation
            value = 0b00100010;
            break;
        default:
            return;
    }

    si4032_write(0x71, value);
}

int32_t si4032_read_temperature_celsius_100()
{
    // Set the input for ADC to the temperature sensor, "Register 0Fh. ADC Configuration"—adcsel[2:0] = 000
    // Set the reference for ADC, "Register 0Fh. ADC Configuration"—adcref[1:0] = 00
    si4032_write(0x0f, 0b00000000);
    // Set the temperature range for ADC, "Register 12h. Temperature Sensor Calibration"—tsrange[1:0]
    // Range: –64 ... 64 °C, Slope 8 mV/°C, ADC8 LSB 0.5 °C
    si4032_write(0x12, 0b00100000);
    // Set entsoffs = 1, "Register 12h. Temperature Sensor Calibration"
    // Trigger ADC reading, "Register 0Fh. ADC Configuration"—adcstart = 1
    si4032_write(0x0f, 0b10000000);
    // Read temperature value—Read contents of "Register 11h. ADC Value"
    int32_t raw_value = (int32_t) si4032_read(0x11);

#ifdef RADIO_LOGGING_ENABLE
    log_info("Raw temp: %li\n", raw_value);
#endif

    int32_t temperature = (int32_t) (-6400 + (raw_value * 100 * 500 / 1000));

    return temperature;
}

static void si4032_set_nsel_pin(bool high)
{
    HAL_GPIO_WritePin(BANK_NSEL, PIN_NSEL, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void si4032_set_sdi_pin(bool high)
{
    HAL_GPIO_WritePin(BANK_MOSI, PIN_MOSI, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void si4032_use_sdi_pin(bool use)
{
    si4032_set_nsel_pin(true);

    GPIO_InitTypeDef gpio_init;
    gpio_init.Pin = PIN_MOSI;
    gpio_init.Mode = use ? GPIO_MODE_OUTPUT_PP : GPIO_MODE_AF_PP;
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
#ifdef RS41_RSM4x4
    if (!use) {  // Using the alternate function
       gpio_init.Alternate = GPIO_AF14_TIM15;
    }
#endif // RSM4x4
    HAL_GPIO_Init(BANK_MOSI, &gpio_init);

    si4032_set_sdi_pin(false);
}

void si4032_init()
{
    GPIO_InitTypeDef gpio_init;

    // Si4032 chip select pin
    gpio_init.Pin = PIN_NSEL;
    gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(BANK_NSEL, &gpio_init);

    si4032_set_nsel_pin(true);

    si4032_soft_reset();

    __attribute__((unused)) uint8_t version = si4032_read(0x01);
    log_info("Si4032 version: %u\n", version);

    si4032_set_tx_power(0);

    // Temperature Value Offset
    si4032_write(0x13, 0xF0);
    // Temperature Sensor Calibration
    si4032_write(0x12, 0x00);

    // ADC configuration
    si4032_write(0x0f, 0x80);

    // Disable onboard reference heater (drive GPIO_1 low)
    si4032_write(0x0C, 0b11111);

    si4032_set_frequency_offset(0);
    si4032_set_frequency_deviation(5); // Was: 5 for APRS in RS41HUP?

    // enable interrupts
    si4032_write(0x05, 0b11100100);

    si4032_set_modulation_type(SI4032_MODULATION_TYPE_NONE);
}
