#include "config.h"

#ifdef RS41
#include <string.h>

#include "drivers/hal/system.h"
#include "drivers/hal/spi.h"
#include "drivers/hal/pwm.h"
#include "drivers/hal/delay.h"
#include "drivers/hal/datatimer.h"
#include "drivers/si4032/si4032.h"
#include "log.h"

#include "radio_si4032.h"
#include "codecs/mfsk/mfsk.h"

#define CW_SYMBOL_RATE_MULTIPLIER 4

/**
 * I have attempted to implement Bell 202 frequency generation using hardware DMA and PWM, but have failed to generate
 * correct symbol rate that other APRS equipment are able to decode. I have tried to decode the DMA-based modulation with
 * some tools intended for debugging APRS and while some bytes are decoded correctly every once in a while,
 * the timings are mostly off for some unknown reason.
 *
 * The Bell 202 modulation implementation uses hardware PWM to generate the individual tone frequencies,
 * but when si4032_use_dma is false, the symbol timing is created in a loop with delay that was chosen
 * carefully via experiments.
 */
// static bool si4032_use_dma = false;

// TODO: Add support for multiple APRS baud rates
// This delay is for RS41 radiosondes
#define symbol_delay_bell_202_1200bps_us 823
#define SI4032_DEVIATION_HZ_625_CATS 8 // 4800 / 625
#define SI4032_DEVIATION_HZ_625_APRS_9600 5 // 3125 / 625 (~3 kHz standard G3RUH deviation)
#define SI4032_DEVIATION_HZ_625_RS41 4 // 2500 / 625 (RS41 nominal deviation is about 2.4 kHz)

static volatile bool radio_si4032_state_change = false;
static volatile uint32_t radio_si4032_freq = 0;
static volatile int8_t radio_dma_transfer_stop_after_counter = -1;

#if RADIO_TX_RS41
#define RS41_BAUD_RATE 4800
static uint8_t *radio_rs41_data;
static volatile uint32_t radio_rs41_bit_count;
static volatile uint32_t radio_rs41_bit_index;
#endif

uint16_t radio_si4032_fill_pwm_buffer(uint16_t offset, uint16_t length, uint16_t *buffer);

bool radio_start_transmit_si4032(radio_transmit_entry *entry, radio_module_state *shared_state)
{
    uint16_t frequency_offset;
    uint32_t frequency_deviation = 5;
    uint32_t data_rate = 0;
    si4032_modulation_type modulation_type;
    bool use_direct_mode;
    bool use_fifo_mode = false;

    switch (entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP:
            #if ENABLE_FM_CW
            frequency_offset = 0;
            modulation_type = SI4032_MODULATION_TYPE_FSK;
            use_direct_mode = true;
            #else
            frequency_offset = 1;
            modulation_type = SI4032_MODULATION_TYPE_OOK;
            use_direct_mode = false;
            data_timer_init(entry->symbol_rate * CW_SYMBOL_RATE_MULTIPLIER);
            #endif
            break;
        case RADIO_DATA_MODE_RTTY:
            frequency_offset = 0;
            modulation_type = SI4032_MODULATION_TYPE_NONE;
            use_direct_mode = false;
            break;
        case RADIO_DATA_MODE_APRS_1200:
            frequency_offset = 0;
            modulation_type = SI4032_MODULATION_TYPE_FSK;
            use_direct_mode = true;
            // if (si4032_use_dma) {
            //     pwm_data_timer_init();
            //     radio_si4032_fill_pwm_buffer(0, PWM_TIMER_DMA_BUFFER_SIZE, pwm_timer_dma_buffer);
            // }
            break;
        case RADIO_DATA_MODE_HORUS_V2:
        case RADIO_DATA_MODE_HORUS_V3: {
            fsk_tone *idle_tone = mfsk_get_idle_tone(&entry->fsk_encoder);
            frequency_offset = (uint16_t) idle_tone->index + HORUS_FREQUENCY_OFFSET_SI4032;
            // Report from Mark VK5QI: https://github.com/mikaelnousiainen/RS41ng/issues/49
            // The use of OOK mode for sending 4FSK seems to be producing more transmitter sidebands than should be the case.
            // -> The modulation type NONE produces significantly weaker sidebands, resulting in cleaner signal.
            modulation_type = SI4032_MODULATION_TYPE_NONE;
            use_direct_mode = false;

            data_timer_init(entry->fsk_encoder_api->get_symbol_rate(&entry->fsk_encoder));
            break;
        }
        case RADIO_DATA_MODE_CATS:
            frequency_offset = 0;
            frequency_deviation = SI4032_DEVIATION_HZ_625_CATS;
            modulation_type = SI4032_MODULATION_TYPE_FIFO_FSK;
            use_direct_mode = false;
            use_fifo_mode = true;
            data_rate = 9600;
            break;
        case RADIO_DATA_MODE_APRS_9600:
            frequency_offset = 0;
            frequency_deviation = SI4032_DEVIATION_HZ_625_APRS_9600;
            modulation_type = SI4032_MODULATION_TYPE_FIFO_FSK;
            use_direct_mode = false;
            use_fifo_mode = true;
            data_rate = 9600;
            break;
#if RADIO_TX_RS41
        case RADIO_DATA_MODE_RS41:
            // Direct asynchronous FSK: the data timer clocks the bits out on the SDI pin.
            // (FIFO mode cannot send a 360-byte frame: the packet length register is 8 bits.)
            frequency_offset = 0;
            frequency_deviation = SI4032_DEVIATION_HZ_625_RS41;
            modulation_type = SI4032_MODULATION_TYPE_FSK;
            use_direct_mode = false;
            break;
#endif
        case RADIO_DATA_MODE_LONG_TONE:
            #if ENABLE_FM_CW
            frequency_offset = 0;
            modulation_type = SI4032_MODULATION_TYPE_FSK;
            use_direct_mode = true;
            #else
            frequency_offset = 1;
            modulation_type = SI4032_MODULATION_TYPE_OOK;
            use_direct_mode = false;
            #endif
            break;
        default:
            return false;
    }

    si4032_set_tx_frequency(((float) entry->frequency) / 1000000.0f);
    si4032_set_tx_power(entry->tx_power);
    si4032_set_frequency_offset(frequency_offset);
    si4032_set_modulation_type(modulation_type);
    si4032_set_frequency_deviation(frequency_deviation);

    if(use_fifo_mode) {
        si4032_set_data_rate(data_rate);
    }
    else {
        si4032_enable_tx();
    }

    if (use_direct_mode) {
        spi_uninit();
        pwm_timer_init(100 * 100); // TODO: Idle tone
        pwm_timer_use(true);
        pwm_timer_pwm_enable(true);
        si4032_use_direct_mode(true);
    }

    switch (entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP:
            #if ENABLE_FM_CW
            // Direct mode already set up; start with PWM off (key off = dead carrier)
            pwm_timer_pwm_enable(false);
            pwm_timer_set_frequency(pwm_calculate_period(FM_TONE_FREQ * 100));
            shared_state->radio_manual_transmit_active = true;
            #else
            spi_uninit();
            // system_disable_tick();
            si4032_use_sdi_pin(true);
            shared_state->radio_interrupt_transmit_active = true;
            #endif
            break;
        case RADIO_DATA_MODE_APRS_1200:
            // if (si4032_use_dma) {
            //     shared_state->radio_dma_transfer_active = true;
            //     radio_dma_transfer_stop_after_counter = -1;
            //     system_disable_tick();
            //     pwm_dma_start();
            // } else {
            shared_state->radio_manual_transmit_active = true;
            // }
            break;
        case RADIO_DATA_MODE_HORUS_V2:
        case RADIO_DATA_MODE_HORUS_V3:
            // system_disable_tick();
            shared_state->radio_interrupt_transmit_active = true;
            break;
        case RADIO_DATA_MODE_CATS:
        case RADIO_DATA_MODE_APRS_9600:
            shared_state->radio_fifo_transmit_active = true;
            break;
#if RADIO_TX_RS41
        case RADIO_DATA_MODE_RS41:
            radio_rs41_data = entry->fsk_encoder_api->get_data(&entry->fsk_encoder);
            radio_rs41_bit_count = (uint32_t) entry->fsk_encoder_api->get_data_len(&entry->fsk_encoder) * 8;
            radio_rs41_bit_index = 0;
            spi_uninit();
            si4032_use_sdi_pin(true);
            shared_state->radio_interrupt_transmit_active = true;
            data_timer_init(RS41_BAUD_RATE);
            break;
#endif
        case RADIO_DATA_MODE_LONG_TONE:
            #if !ENABLE_FM_CW
            // CW carrier: hold SDI pin high for continuous carrier
            spi_uninit();
            si4032_use_sdi_pin(true);
            si4032_set_sdi_pin(true);
            #endif
            shared_state->radio_manual_transmit_active = true;
            break;
        default:
            break;
    }

    return true;
}

static uint32_t radio_next_symbol_si4032(radio_transmit_entry *entry, radio_module_state *shared_state)
{
    switch (entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP:
            return 0;
        case RADIO_DATA_MODE_RTTY:
            return 0;
        case RADIO_DATA_MODE_APRS_1200: {
            int8_t next_tone_index = entry->fsk_encoder_api->next_tone(&entry->fsk_encoder);
            if (next_tone_index < 0) {
                return 0;
            }

            return shared_state->radio_current_fsk_tones[next_tone_index].frequency_hz_100;
        }
        default:
            return 0;
    }
}

bool radio_transmit_symbol_si4032(radio_transmit_entry *entry, radio_module_state *shared_state)
{
    uint32_t frequency = radio_next_symbol_si4032(entry, shared_state);

    if (frequency == 0) {
        return false;
    }

    radio_si4032_freq = frequency;
    radio_si4032_state_change = true;

    return true;
}

static void radio_handle_main_loop_manual_si4032(radio_transmit_entry *entry, radio_module_state *shared_state)
{
    switch (entry->data_mode) {
        #if ENABLE_FM_CW
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP: {
            fsk_encoder_api *fsk_encoder_api = entry->fsk_encoder_api;
            fsk_encoder *fsk_enc = &entry->fsk_encoder;
            int8_t tone_index;
            uint32_t symbol_delay_ms = 1000 / entry->symbol_rate;

            // Dead carrier before CW
            delay_ms(FM_CW_TX_DELAY);

            while ((tone_index = fsk_encoder_api->next_tone(fsk_enc)) >= 0) {
                pwm_timer_pwm_enable(tone_index != 0);
                delay_ms(symbol_delay_ms);
                shared_state->radio_symbol_count_loop++;
            }

            pwm_timer_pwm_enable(false);

            // Dead carrier after CW
            delay_ms(FM_CW_TX_DELAY);

            shared_state->radio_transmission_finished = true;
            break;
        }
        #endif
        case RADIO_DATA_MODE_LONG_TONE: {
            #if ENABLE_FM_CW
            // Dead carrier before tone
            pwm_timer_pwm_enable(false);
            delay_ms(FM_CW_TX_DELAY);

            // FM tone
            uint32_t tone_period = pwm_calculate_period(entry->symbol_rate * 100);
            pwm_timer_pwm_enable(true);
            pwm_timer_set_frequency(tone_period);
            delay_ms(RADIO_TX_LONG_TONE_DURATION_SECONDS * 1000);

            // Dead carrier after tone
            pwm_timer_pwm_enable(false);
            delay_ms(FM_CW_TX_DELAY);
            #else
            delay_ms(RADIO_TX_LONG_TONE_DURATION_SECONDS * 1000);
            #endif

            shared_state->radio_transmission_finished = true;
            break;
        }
        default:
            break;
    }

    if (shared_state->radio_transmission_finished) {
        return;
    }

    fsk_encoder_api *fsk_encoder_api = entry->fsk_encoder_api;
    fsk_encoder *fsk_enc = &entry->fsk_encoder;

    for (uint8_t i = 0; i < shared_state->radio_current_fsk_tone_count; i++) {
        precalculated_pwm_periods[i] = pwm_calculate_period(shared_state->radio_current_fsk_tones[i].frequency_hz_100);
    }

    switch (entry->data_mode) {
        case RADIO_DATA_MODE_APRS_1200: {
            // Bell-202 symbols are bit-banged here in thread mode, with the symbol
            // period timed by delay_us_loop() (a busy spin on the TIM1 hardware
            // counter, i.e. real elapsed time). Any ISR that preempts this loop and
            // overruns a symbol boundary stretches that symbol and corrupts the
            // 1200-baud timing, breaking the decode. The 10 kHz TIM6 scheduler tick
            // (and the GPS DMA drain it runs) is the dominant offender, so stop it
            // for the duration of the packet. The tone itself keeps coming out of
            // hardware TIM15, and SysTick (1 kHz, trivial) is harmless. GPS is paused
            // during TX (radio.c) and resynced afterward.
            int8_t tone_index;

            system_disable_tick();

            while ((tone_index = fsk_encoder_api->next_tone(fsk_enc)) >= 0) {
                pwm_timer_set_frequency(precalculated_pwm_periods[tone_index]);
                shared_state->radio_symbol_count_loop++;
                delay_us_loop(symbol_delay_bell_202_1200bps_us);
            }

            system_enable_tick();

            radio_si4032_state_change = false;
            shared_state->radio_transmission_finished = true;
            break;
        }
        default:
            break;
    }
}

void radio_handle_fifo_si4032(radio_transmit_entry *entry, radio_module_state *shared_state) {
#ifdef RADIO_LOGGING_ENABLE
    log_debug("Start FIFO TX\n");
#endif
    fsk_encoder_api *fsk_encoder_api = entry->fsk_encoder_api;
    fsk_encoder *fsk_enc = &entry->fsk_encoder;

    uint8_t *data = fsk_encoder_api->get_data(fsk_enc);
    uint16_t len = fsk_encoder_api->get_data_len(fsk_enc);

    bool overflow = false;

    uint16_t written = si4032_start_tx(data, len);
    data += written;
    len -= written;

    si4032_refill_buffer(data, len, &overflow);

    int err = si4032_wait_for_tx_complete(500);
    if (err != HAL_OK) {
        log_error("Error waiting for tx complete: %d\n", err);
        set_error_code(ERROR_RADIO_TX_TIMEOUT);
    }

#ifdef RADIO_LOGGING_ENABLE
    log_debug("Finished FIFO TX\n");
#endif

    shared_state->radio_transmission_finished = true;
}

void radio_handle_main_loop_si4032(radio_transmit_entry *entry, radio_module_state *shared_state)
{
    if (entry->radio_type != RADIO_TYPE_SI4032 || shared_state->radio_interrupt_transmit_active || shared_state->radio_transmission_finished) {
        return;
    }

    if (shared_state->radio_manual_transmit_active) {
        radio_handle_main_loop_manual_si4032(entry, shared_state);
        return;
    }

    if (shared_state->radio_fifo_transmit_active) {
        radio_handle_fifo_si4032(entry, shared_state);
        return;
    }

    if (radio_si4032_state_change) {
        radio_si4032_state_change = false;
        pwm_timer_set_frequency(radio_si4032_freq);
        shared_state->radio_symbol_count_loop++;
    }
}

inline void radio_handle_data_timer_si4032()
{
    static int cw_symbol_rate_multiplier = CW_SYMBOL_RATE_MULTIPLIER;

    if (radio_current_transmit_entry->radio_type != RADIO_TYPE_SI4032 || !radio_shared_state.radio_interrupt_transmit_active) {
        return;
    }

    switch (radio_current_transmit_entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP: {
            cw_symbol_rate_multiplier--;
            if (cw_symbol_rate_multiplier > 0) {
                break;
            }

            cw_symbol_rate_multiplier = CW_SYMBOL_RATE_MULTIPLIER;

            fsk_encoder_api *fsk_encoder_api = radio_current_transmit_entry->fsk_encoder_api;
            fsk_encoder *fsk_enc = &radio_current_transmit_entry->fsk_encoder;
            int8_t tone_index;

            tone_index = fsk_encoder_api->next_tone(fsk_enc);
            if (tone_index < 0) {
                si4032_set_sdi_pin(false);
                #ifdef RADIO_LOGGING_ENABLE
                log_info("CW TX finished\n");
                #endif
                radio_shared_state.radio_interrupt_transmit_active = false;
                radio_shared_state.radio_transmission_finished = true;
                // system_enable_tick();
                break;
            }

            si4032_set_sdi_pin(tone_index == 0 ? false : true);

            radio_shared_state.radio_symbol_count_interrupt++;
            break;
        }
#if RADIO_TX_RS41
        case RADIO_DATA_MODE_RS41: {
            uint32_t n = radio_rs41_bit_index;
            if (n >= radio_rs41_bit_count) {
                si4032_set_sdi_pin(false);
                radio_shared_state.radio_interrupt_transmit_active = false;
                radio_shared_state.radio_transmission_finished = true;
                break;
            }
            // Bytes are already in on-air order: most significant bit first
            si4032_set_sdi_pin((radio_rs41_data[n >> 3] >> (7 - (n & 7))) & 1);
            radio_rs41_bit_index = n + 1;
            radio_shared_state.radio_symbol_count_interrupt++;
            break;
        }
#endif
        case RADIO_DATA_MODE_HORUS_V2:
        case RADIO_DATA_MODE_HORUS_V3: {
            fsk_encoder_api *fsk_encoder_api = radio_current_transmit_entry->fsk_encoder_api;
            fsk_encoder *fsk_enc = &radio_current_transmit_entry->fsk_encoder;
            int8_t tone_index;

            tone_index = fsk_encoder_api->next_tone(fsk_enc);
            if (tone_index < 0) {
                #ifdef RADIO_LOGGING_ENABLE
                log_info("Horus TX finished\n");
                #endif
                radio_shared_state.radio_interrupt_transmit_active = false;
                radio_shared_state.radio_transmission_finished = true;
                // system_enable_tick();
                break;
            }

            si4032_set_frequency_offset_small(tone_index + HORUS_FREQUENCY_OFFSET_SI4032);

            radio_shared_state.radio_symbol_count_interrupt++;
            break;
        }
        default:
            break;
    }
}

bool radio_stop_transmit_si4032(radio_transmit_entry *entry, radio_module_state *shared_state)
{
    bool use_direct_mode = false;

    switch (entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP:
            #if ENABLE_FM_CW
            use_direct_mode = true;
            #else
            si4032_use_sdi_pin(false);
            data_timer_uninit();
            spi_init();
            #endif
            break;
        case RADIO_DATA_MODE_RTTY:
        case RADIO_DATA_MODE_HORUS_V2:
        case RADIO_DATA_MODE_HORUS_V3:
            data_timer_uninit();
            break;
#if RADIO_TX_RS41
        case RADIO_DATA_MODE_RS41:
            data_timer_uninit();
            si4032_set_sdi_pin(false);
            si4032_use_sdi_pin(false);
            spi_init();
            break;
#endif
        case RADIO_DATA_MODE_APRS_1200:
            use_direct_mode = true;
            break;
        case RADIO_DATA_MODE_LONG_TONE:
            #if ENABLE_FM_CW
            use_direct_mode = true;
            #else
            si4032_set_sdi_pin(false);
            si4032_use_sdi_pin(false);
            spi_init();
            #endif
            break;
        default:
            break;
    }

    if (use_direct_mode) {
        si4032_use_direct_mode(false);
        pwm_timer_pwm_enable(false);
        pwm_timer_use(false);
        pwm_timer_uninit();
        spi_init();
    }

    si4032_inhibit_tx();

    switch (entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP:
            // system_enable_tick();
            break;
        case RADIO_DATA_MODE_APRS_1200:
            // if (si4032_use_dma) {
            //     pwm_data_timer_uninit();
            //     system_enable_tick();
            // }
            break;
        case RADIO_DATA_MODE_HORUS_V2:
        case RADIO_DATA_MODE_HORUS_V3:
            // system_enable_tick();
            break;
        default:
            break;
    }

    return true;
}

uint16_t radio_si4032_fill_pwm_buffer(uint16_t offset, uint16_t length, uint16_t *buffer)
{
    uint16_t count = 0;
    for (uint16_t i = offset; i < (offset + length); i++, count++) {
        uint32_t frequency = radio_next_symbol_si4032(radio_current_transmit_entry, &radio_shared_state);
        if (frequency == 0) {
            // TODO: fill the other side of the buffer with zeroes too?
            memset(buffer + offset, 0, (length - i) * sizeof(uint16_t));
            break;
        }
        buffer[i] = pwm_calculate_period(frequency);
    }

    return count;
}

#if 0
bool radio_si4032_stop_dma_transfer_if_requested(radio_module_state *shared_state)
{
    if (radio_dma_transfer_stop_after_counter > 0) {
        radio_dma_transfer_stop_after_counter--;
    } else if (radio_dma_transfer_stop_after_counter == 0) {
        pwm_dma_stop();
        radio_dma_transfer_stop_after_counter = -1;
        shared_state->radio_transmission_finished = true;
        shared_state->radio_dma_transfer_active = false;
        return true;
    }

    return false;
}

uint16_t radio_si4032_handle_pwm_transfer_half(uint16_t buffer_size, uint16_t *buffer)
{
    if (radio_si4032_stop_dma_transfer_if_requested(&radio_shared_state)) {
        return 0;
    }
    if (radio_shared_state.radio_transmission_finished) {
        //log_info("Should not be here, half-transfer!\n");
    }

    uint16_t length = radio_si4032_fill_pwm_buffer(0, buffer_size / 2, buffer);
    if (radio_dma_transfer_stop_after_counter < 0 && length < buffer_size / 2) {
        radio_dma_transfer_stop_after_counter = 2;
    }

    return length;
}

uint16_t radio_si4032_handle_pwm_transfer_full(uint16_t buffer_size, uint16_t *buffer)
{
    if (radio_si4032_stop_dma_transfer_if_requested(&radio_shared_state)) {
        return 0;
    }
    if (radio_shared_state.radio_transmission_finished) {
        //log_info("Should not be here, transfer complete!\n");
    }

    uint16_t length = radio_si4032_fill_pwm_buffer(buffer_size / 2, buffer_size / 2, buffer);
    if (radio_dma_transfer_stop_after_counter < 0 && length < buffer_size / 2) {
        radio_dma_transfer_stop_after_counter = 2;
    }

    return length;
}
#endif

void radio_init_si4032()
{
    return;
}
#endif
