#include <stdio.h>

#include "config.h"
#include "log.h"
#include "strlcpy.h"
#include "template.h"
#include "drivers/hal/system.h"
#include "drivers/hal/delay.h"
#include "drivers/hal/usart_gps.h"
#include "codecs/morse/morse.h"
#include "codecs/bell/bell.h"
#include "codecs/mfsk/mfsk.h"
#include "codecs/raw/raw.h"
#include "codecs/jtencode/jtencode.h"
#include "gps.h"
#include "drivers/gps/gps_driver.h"
#include "radio_internal.h"
#include "landed.h"
#ifdef RS41
#include "radio_si4032.h"
#endif
#ifdef DFM17
#include "radio_si4063.h"
#endif
#include "radio_si5351.h"
#include "radio_payload_cw.h"
#include "radio_payload_aprs_position.h"
#include "radio_payload_aprs_weather.h"
#include "radio_payload_horus_v2.h"
#include "radio_payload_horus_v3.h"
#include "radio_payload_cats.h"
#include "radio_payload_rs41.h"
#include "radio_payload_wspr.h"
#include "radio_payload_jtencode.h"
#include "radio_payload_fsq.h"

#define RS41_CW_ID_ENABLED (RADIO_TX_RS41 && (RS41_BAND_PROFILE == RS41_BAND_HAM))

#if RS41_CW_ID_ENABLED
// HAM profile: periodic CW identification with the operator call sign on the RS41 frequency
static char *rs41_cw_id_messages[] = {
        "DE " CALLSIGN,
        NULL,
};
#endif

radio_transmit_entry radio_transmit_schedule[] = {
#ifdef RS41
    // Si4032
    #if RADIO_TX_HORUS_V2_CONTINUOUS
        {
                .enabled = true,
                .radio_type = RADIO_TYPE_SI4032,
                .data_mode = RADIO_DATA_MODE_HORUS_V2,
                .time_sync_seconds = HORUS_V2_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = HORUS_V2_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_TX_FREQUENCY_HORUS_V2,
                .tx_power = RADIO_SI4032_TX_POWER,
                .symbol_rate = HORUS_V2_BAUD_RATE_SI4032,
                .payload_encoder = &radio_horus_v2_payload_encoder,
                .fsk_encoder_api = &mfsk_fsk_encoder_api,
        },
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE
                {
                        .enabled = false,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = 0,
                        .time_sync_seconds_offset = 0,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
    #elif RADIO_TX_HORUS_V3_CONTINUOUS
        {
                .enabled = true,
                .radio_type = RADIO_TYPE_SI4032,
                .data_mode = RADIO_DATA_MODE_HORUS_V3,
                .time_sync_seconds = HORUS_V3_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = HORUS_V3_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_TX_FREQUENCY_HORUS_V3,
                .tx_power = RADIO_SI4032_TX_POWER,
                .symbol_rate = HORUS_V3_BAUD_RATE_SI4032,
                .payload_encoder = &radio_horus_v3_payload_encoder,
                .fsk_encoder_api = &mfsk_fsk_encoder_api,
        },
        #ifdef RADIO_TX_FREQUENCY_HORUS_V3_ALT
            {
                    .enabled = RADIO_TX_HORUS_V3,
                    .radio_type = RADIO_TYPE_SI4032,
                    .data_mode = RADIO_DATA_MODE_HORUS_V3,
                    .time_sync_seconds = HORUS_V3_TIME_SYNC_SECONDS,
                    .time_sync_seconds_offset = HORUS_V3_TIME_SYNC_OFFSET_SECONDS,
                    .frequency = RADIO_TX_FREQUENCY_HORUS_V3_ALT,
                    .tx_power = RADIO_SI4032_TX_POWER,
                    .symbol_rate = HORUS_V3_BAUD_RATE_SI4032,
                    .payload_encoder = &radio_horus_v3_payload_encoder,
                    .fsk_encoder_api = &mfsk_fsk_encoder_api,
            },
        #endif
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE
                {
                        .enabled = false,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = 0,
                        .time_sync_seconds_offset = 0,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
    #elif RADIO_TX_RS41_CONTINUOUS
        {
                .enabled = true,
                .radio_type = RADIO_TYPE_SI4032,
                .data_mode = RADIO_DATA_MODE_RS41,
                .transmit_count = 1,
                .time_sync_seconds = 0,
                .time_sync_seconds_offset = 0,
                .frequency = RADIO_TX_FREQUENCY_RS41,
                .tx_power = RS41_TX_POWER,
                .payload_encoder = &radio_rs41_payload_encoder,
                .fsk_encoder_api = &raw_fsk_encoder_api,
        },
        #if RS41_CW_ID_ENABLED
                {
                    .enabled = false,
                    .radio_type = RADIO_TYPE_SI4032,
                    .data_mode = RADIO_DATA_MODE_CW,
                    .transmit_count = 1,
                    .time_sync_seconds = 0,
                    .time_sync_seconds_offset = 0,
                    .frequency = RADIO_TX_FREQUENCY_RS41,
                    .tx_power = RS41_TX_POWER,
                    .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(CW_SPEED_WPM),
                    .payload_encoder = &radio_cw_payload_encoder,
                    .fsk_encoder_api = &morse_fsk_encoder_api,
                    .messages = rs41_cw_id_messages,
                },
        #endif
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE
                {
                        .enabled = false,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = 0,
                        .time_sync_seconds_offset = 0,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
    #else // (not) HORUS Continuous
        #if RADIO_TX_PIP
                {
                        .enabled = RADIO_TX_PIP,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = PIP_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = PIP_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE
                {
                        .enabled = false,  // Landed module enables this during PIPPING
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = 0,
                        .time_sync_seconds_offset = 0,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_CW
                {
                        .enabled = RADIO_TX_CW,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_CW,
                        .transmit_count = RADIO_TX_CW_COUNT,
                        .time_sync_seconds = CW_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = CW_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_CW,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(CW_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_APRS
                {
                        .enabled = RADIO_TX_APRS,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_APRS_1200,
                        .transmit_count = RADIO_TX_APRS_COUNT,
                        .time_sync_seconds = APRS_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = APRS_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_APRS_1200,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = 1200,
        #if APRS_WEATHER_REPORT_ENABLE
                        .payload_encoder = &radio_aprs_weather_report_payload_encoder,
        #else
                        .payload_encoder = &radio_aprs_position_payload_encoder,
        #endif
                        .fsk_encoder_api = &bell_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_HORUS_V2
                {
                        .enabled = RADIO_TX_HORUS_V2,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_HORUS_V2,
                        .transmit_count = RADIO_TX_HORUS_V2_COUNT,
                        .time_sync_seconds = HORUS_V2_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = HORUS_V2_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_HORUS_V2,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = HORUS_V2_BAUD_RATE_SI4032,
                        .payload_encoder = &radio_horus_v2_payload_encoder,
                        .fsk_encoder_api = &mfsk_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_HORUS_V3
                {
                        .enabled = RADIO_TX_HORUS_V3,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_HORUS_V3,
                        .transmit_count = RADIO_TX_HORUS_V3_COUNT,
                        .time_sync_seconds = HORUS_V3_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = HORUS_V3_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_HORUS_V3,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = HORUS_V3_BAUD_RATE_SI4032,
                        .payload_encoder = &radio_horus_v3_payload_encoder,
                        .fsk_encoder_api = &mfsk_fsk_encoder_api,
                },
                #ifdef RADIO_TX_FREQUENCY_HORUS_V3_ALT
                        {
                                .enabled = RADIO_TX_HORUS_V3,
                                .radio_type = RADIO_TYPE_SI4032,
                                .data_mode = RADIO_DATA_MODE_HORUS_V3,
                                .transmit_count = RADIO_TX_HORUS_V3_COUNT,
                                .time_sync_seconds = HORUS_V3_TIME_SYNC_SECONDS,
                                .time_sync_seconds_offset = HORUS_V3_TIME_SYNC_OFFSET_SECONDS,
                                .frequency = RADIO_TX_FREQUENCY_HORUS_V3_ALT,
                                .tx_power = RADIO_SI4032_TX_POWER,
                                .symbol_rate = HORUS_V3_BAUD_RATE_SI4032,
                                .payload_encoder = &radio_horus_v3_payload_encoder,
                                .fsk_encoder_api = &mfsk_fsk_encoder_api,
                        },
                #endif
        #endif
        #if RADIO_TX_CATS
                {
                    .enabled = RADIO_TX_CATS,
                    .radio_type = RADIO_TYPE_SI4032,
                    .data_mode = RADIO_DATA_MODE_CATS,
                    .transmit_count = RADIO_TX_CATS_COUNT,
                    .time_sync_seconds = CATS_TIME_SYNC_SECONDS,
                    .time_sync_seconds_offset = CATS_TIME_SYNC_OFFSET_SECONDS,
                    .frequency = RADIO_TX_FREQUENCY_CATS,
                    .tx_power = RADIO_SI4032_TX_POWER,
                    .payload_encoder = &radio_cats_payload_encoder,
                    .fsk_encoder_api = &raw_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_APRS_9600
                {
                    .enabled = RADIO_TX_APRS_9600,
                    .radio_type = RADIO_TYPE_SI4032,
                    .data_mode = RADIO_DATA_MODE_APRS_9600,
                    .transmit_count = RADIO_TX_APRS_9600_COUNT,
                    .time_sync_seconds = APRS_9600_TIME_SYNC_SECONDS,
                    .time_sync_seconds_offset = APRS_9600_TIME_SYNC_OFFSET_SECONDS,
                    .frequency = RADIO_TX_FREQUENCY_APRS_9600,
                    .tx_power = RADIO_SI4032_TX_POWER,
                    .payload_encoder = &radio_aprs_9600_position_payload_encoder,
                    .fsk_encoder_api = &raw_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_RS41
                {
                    .enabled = RADIO_TX_RS41,
                    .radio_type = RADIO_TYPE_SI4032,
                    .data_mode = RADIO_DATA_MODE_RS41,
                    .transmit_count = RADIO_TX_RS41_COUNT,
                    .time_sync_seconds = 0,
                    .time_sync_seconds_offset = 0,
                    .frequency = RADIO_TX_FREQUENCY_RS41,
                    .tx_power = RS41_TX_POWER,
                    .payload_encoder = &radio_rs41_payload_encoder,
                    .fsk_encoder_api = &raw_fsk_encoder_api,
                },
        #endif
        #if RS41_CW_ID_ENABLED
                {
                    .enabled = false,
                    .radio_type = RADIO_TYPE_SI4032,
                    .data_mode = RADIO_DATA_MODE_CW,
                    .transmit_count = 1,
                    .time_sync_seconds = 0,
                    .time_sync_seconds_offset = 0,
                    .frequency = RADIO_TX_FREQUENCY_RS41,
                    .tx_power = RS41_TX_POWER,
                    .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(CW_SPEED_WPM),
                    .payload_encoder = &radio_cw_payload_encoder,
                    .fsk_encoder_api = &morse_fsk_encoder_api,
                    .messages = rs41_cw_id_messages,
                },
        #endif
        #if RADIO_TX_LONG_TONE
                {
                        .enabled = RADIO_TX_LONG_TONE,
                        .radio_type = RADIO_TYPE_SI4032,
                        .data_mode = RADIO_DATA_MODE_LONG_TONE,
                        .transmit_count = RADIO_TX_LONG_TONE_COUNT,
                        .time_sync_seconds = LONG_TONE_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = LONG_TONE_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_LONG_TONE,
                        .tx_power = RADIO_SI4032_TX_POWER,
                        .symbol_rate = ENABLE_FM_CW ? FM_TONE_FREQ : 0,
                },
        #endif
    #endif // HORUS Continuous
#endif // RS41

#ifdef DFM17
    // Si4063
    #if RADIO_TX_HORUS_V2_CONTINUOUS
            {
                    .enabled = true,
                    .radio_type = RADIO_TYPE_SI4063,
                    .data_mode = RADIO_DATA_MODE_HORUS_V2,
                    .time_sync_seconds = HORUS_V2_TIME_SYNC_SECONDS,
                    .time_sync_seconds_offset = HORUS_V2_TIME_SYNC_OFFSET_SECONDS,
                    .frequency = RADIO_TX_FREQUENCY_HORUS_V2,
                    .tx_power = RADIO_SI4063_TX_POWER,
                    .symbol_rate = HORUS_V2_BAUD_RATE_SI4063,
                    .payload_encoder = &radio_horus_v2_payload_encoder,
                    .fsk_encoder_api = &mfsk_fsk_encoder_api,
            },
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE
                {
                        .enabled = false,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = 0,
                        .time_sync_seconds_offset = 0,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
    #elif RADIO_TX_HORUS_V3_CONTINUOUS
            {
                    .enabled = true,
                    .radio_type = RADIO_TYPE_SI4063,
                    .data_mode = RADIO_DATA_MODE_HORUS_V3,
                    .time_sync_seconds = HORUS_V3_TIME_SYNC_SECONDS,
                    .time_sync_seconds_offset = HORUS_V3_TIME_SYNC_OFFSET_SECONDS,
                    .frequency = RADIO_TX_FREQUENCY_HORUS_V3,
                    .tx_power = RADIO_SI4063_TX_POWER,
                    .symbol_rate = HORUS_V3_BAUD_RATE_SI4063,
                    .payload_encoder = &radio_horus_v3_payload_encoder,
                    .fsk_encoder_api = &mfsk_fsk_encoder_api,
            },
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE
                {
                        .enabled = false,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = 0,
                        .time_sync_seconds_offset = 0,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
    #else // (not) HORUS Continuous
        #if RADIO_TX_PIP
                {
                        .enabled = RADIO_TX_PIP,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = PIP_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = PIP_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE
                {
                        .enabled = false,  // Landed module enables this during PIPPING
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_PIP,
                        .transmit_count = RADIO_TX_PIP_COUNT,
                        .time_sync_seconds = 0,
                        .time_sync_seconds_offset = 0,
                        .frequency = RADIO_TX_FREQUENCY_PIP,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_CW
                {
                        .enabled = RADIO_TX_CW,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_CW,
                        .transmit_count = RADIO_TX_CW_COUNT,
                        .time_sync_seconds = CW_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = CW_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_CW,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(CW_SPEED_WPM),
                        .payload_encoder = &radio_cw_payload_encoder,
                        .fsk_encoder_api = &morse_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_APRS
                {
                        .enabled = RADIO_TX_APRS,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_APRS_1200,
                        .transmit_count = RADIO_TX_APRS_COUNT,
                        .time_sync_seconds = APRS_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = APRS_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_APRS_1200,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = 1200,
        #if APRS_WEATHER_REPORT_ENABLE
                        .payload_encoder = &radio_aprs_weather_report_payload_encoder,
        #else
                        .payload_encoder = &radio_aprs_position_payload_encoder,
        #endif
                        .fsk_encoder_api = &bell_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_HORUS_V2
                {
                        .enabled = RADIO_TX_HORUS_V2,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_HORUS_V2,
                        .transmit_count = RADIO_TX_HORUS_V2_COUNT,
                        .time_sync_seconds = HORUS_V2_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = HORUS_V2_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_HORUS_V2,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = HORUS_V2_BAUD_RATE_SI4063,
                        .payload_encoder = &radio_horus_v2_payload_encoder,
                        .fsk_encoder_api = &mfsk_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_HORUS_V3
                {
                        .enabled = RADIO_TX_HORUS_V3,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_HORUS_V3,
                        .transmit_count = RADIO_TX_HORUS_V3_COUNT,
                        .time_sync_seconds = HORUS_V3_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = HORUS_V3_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_HORUS_V3,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = HORUS_V3_BAUD_RATE_SI4063,
                        .payload_encoder = &radio_horus_v3_payload_encoder,
                        .fsk_encoder_api = &mfsk_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_CATS
                {
                        .enabled = RADIO_TX_CATS,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_CATS,
                        .transmit_count = RADIO_TX_CATS_COUNT,
                        .time_sync_seconds = CATS_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = CATS_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_CATS,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .payload_encoder = &radio_cats_payload_encoder,
                        .fsk_encoder_api = &raw_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_APRS_9600
                {
                        .enabled = RADIO_TX_APRS_9600,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_APRS_9600,
                        .transmit_count = RADIO_TX_APRS_9600_COUNT,
                        .time_sync_seconds = APRS_9600_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = APRS_9600_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_APRS_9600,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .payload_encoder = &radio_aprs_9600_position_payload_encoder,
                        .fsk_encoder_api = &raw_fsk_encoder_api,
                },
        #endif
        #if RADIO_TX_LONG_TONE
                {
                        .enabled = RADIO_TX_LONG_TONE,
                        .radio_type = RADIO_TYPE_SI4063,
                        .data_mode = RADIO_DATA_MODE_LONG_TONE,
                        .transmit_count = RADIO_TX_LONG_TONE_COUNT,
                        .time_sync_seconds = LONG_TONE_TIME_SYNC_SECONDS,
                        .time_sync_seconds_offset = LONG_TONE_TIME_SYNC_OFFSET_SECONDS,
                        .frequency = RADIO_TX_FREQUENCY_LONG_TONE,
                        .tx_power = RADIO_SI4063_TX_POWER,
                        .symbol_rate = ENABLE_FM_CW ? FM_TONE_FREQ : 0,
                },
        #endif
    #endif // HORUS Continuous
#endif // DFM17

// Si5351
#if RADIO_SI5351_ENABLE
#if RADIO_SI5351_TX_PIP
        {
                .enabled = RADIO_SI5351_TX_PIP,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_PIP,
                .transmit_count = RADIO_SI5351_TX_PIP_COUNT,
                .time_sync_seconds = PIP_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = PIP_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_PIP,
                .tx_power = RADIO_SI5351_TX_POWER,
                .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(PIP_SPEED_WPM),
                .payload_encoder = &radio_cw_payload_encoder,
                .fsk_encoder_api = &morse_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_CW
        {
                .enabled = RADIO_SI5351_TX_CW,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_CW,
                .transmit_count = RADIO_SI5351_TX_CW_COUNT,
                .time_sync_seconds = CW_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = CW_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_CW,
                .tx_power = RADIO_SI5351_TX_POWER,
                .symbol_rate = MORSE_WPM_TO_SYMBOL_RATE(CW_SPEED_WPM),
                .payload_encoder = &radio_cw_payload_encoder,
                .fsk_encoder_api = &morse_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_HORUS_V2
        {
                .enabled = RADIO_SI5351_TX_HORUS_V2,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_HORUS_V2,
                .transmit_count = RADIO_SI5351_TX_HORUS_V2_COUNT,
                .time_sync_seconds = HORUS_V2_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = HORUS_V2_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_HORUS_V2,
                .tx_power = RADIO_SI5351_TX_POWER,
                .symbol_rate = HORUS_V2_BAUD_RATE_SI5351,
                .payload_encoder = &radio_horus_v2_payload_encoder,
                .fsk_encoder_api = &mfsk_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_HORUS_V3
        {
                .enabled = RADIO_SI5351_TX_HORUS_V3,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_HORUS_V3,
                .transmit_count = RADIO_SI5351_TX_HORUS_V3_COUNT,
                .time_sync_seconds = HORUS_V3_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = HORUS_V3_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_HORUS_V3,
                .tx_power = RADIO_SI5351_TX_POWER,
                .symbol_rate = HORUS_V3_BAUD_RATE_SI5351,
                .payload_encoder = &radio_horus_v3_payload_encoder,
                .fsk_encoder_api = &mfsk_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_WSPR
        {
                .enabled = RADIO_SI5351_TX_WSPR,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_WSPR,
                .transmit_count = RADIO_SI5351_TX_WSPR_COUNT,
                .time_sync_seconds = WSPR_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = WSPR_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_WSPR,
                .tx_power = RADIO_SI5351_TX_POWER,
                .payload_encoder = &radio_wspr_payload_encoder,
                .fsk_encoder_api = &jtencode_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_FT8
        {
                .enabled = RADIO_SI5351_TX_FT8,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_FT8,
                .transmit_count = RADIO_SI5351_TX_FT8_COUNT,
                .time_sync_seconds = FT8_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = FT8_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_FT8,
                .tx_power = RADIO_SI5351_TX_POWER,
                .payload_encoder = &radio_ft8_payload_encoder,
                .fsk_encoder_api = &jtencode_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_JT9
        {
                .enabled = RADIO_SI5351_TX_JT9,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_JT9,
                .transmit_count = RADIO_SI5351_TX_JT9_COUNT,
                .time_sync_seconds = JT9_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = JT9_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_JT9,
                .tx_power = RADIO_SI5351_TX_POWER,
                .payload_encoder = &radio_jt9_payload_encoder,
                .fsk_encoder_api = &jtencode_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_JT4
        {
                .enabled = RADIO_SI5351_TX_JT4,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_JT4,
                .transmit_count = RADIO_SI5351_TX_JT4_COUNT,
                .time_sync_seconds = JT4_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = JT4_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_JT4,
                .tx_power = RADIO_SI5351_TX_POWER,
                .payload_encoder = &radio_jt4_payload_encoder,
                .fsk_encoder_api = &jtencode_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_JT65
        {
                .enabled = RADIO_SI5351_TX_JT65,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = RADIO_DATA_MODE_JT65,
                .transmit_count = RADIO_SI5351_TX_JT65_COUNT,
                .time_sync_seconds = JT65_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = JT65_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_JT65,
                .tx_power = RADIO_SI5351_TX_POWER,
                .payload_encoder = &radio_jt65_payload_encoder,
                .fsk_encoder_api = &jtencode_fsk_encoder_api,
        },
#endif
#if RADIO_SI5351_TX_FSQ
        {
                .enabled = RADIO_SI5351_TX_FSQ,
                .radio_type = RADIO_TYPE_SI5351,
                .data_mode = FSQ_SUBMODE,
                .transmit_count = RADIO_SI5351_TX_FSQ_COUNT,
                .time_sync_seconds = FSQ_TIME_SYNC_SECONDS,
                .time_sync_seconds_offset = FSQ_TIME_SYNC_OFFSET_SECONDS,
                .frequency = RADIO_SI5351_TX_FREQUENCY_FSQ,
                .tx_power = RADIO_SI5351_TX_POWER,
                .payload_encoder = &radio_fsq_payload_encoder,
                .fsk_encoder_api = &jtencode_fsk_encoder_api,
        },
#endif
#endif
        {
                .end = true,
        }
};

static volatile bool radio_module_initialized = false;

const bool wspr_locator_fixed_enabled = WSPR_LOCATOR_FIXED_ENABLED;

radio_transmit_entry *radio_current_transmit_entry = NULL;
uint8_t radio_transmit_entry_count = 0;
static uint8_t radio_next_non_synced_index = 0;

static volatile uint32_t radio_post_transmit_delay_counter = 0;
static volatile uint32_t radio_next_symbol_counter = 0;

static radio_transmit_entry *radio_start_transmit_entry = NULL;

char radio_current_payload_message[RADIO_PAYLOAD_MESSAGE_MAX_LENGTH];

uint8_t radio_current_payload[RADIO_PAYLOAD_MAX_LENGTH];
uint16_t radio_current_payload_length = 0;

uint8_t radio_current_symbol_data[RADIO_SYMBOL_DATA_MAX_LENGTH];

uint32_t precalculated_pwm_periods[FSK_TONE_COUNT_MAX];

static volatile uint32_t start_tick = 0, end_tick = 0;

#if RADIO_TX_WAIT_FOR_GPS_LOCK
static bool gps_fix_ever_acquired = false;
#endif

telemetry_data current_telemetry_data;

radio_module_state radio_shared_state = {
        .radio_transmission_active = false,
        .radio_transmission_finished = false,
        .radio_transmit_next_symbol_flag = false,
        .radio_symbol_count_interrupt = 0,
        .radio_symbol_count_loop = 0,
        .radio_dma_transfer_active = false,
        .radio_manual_transmit_active = false,
        .radio_interrupt_transmit_active = false,
        .radio_fifo_transmit_active = false,

        .radio_current_fsk_tones = NULL,
        .radio_current_fsk_tone_count = 0,
        .radio_current_tone_spacing_hz_100 = 0,

        .radio_current_symbol_rate = 0,
        .radio_current_symbol_delay_ms_100 = 0
};

static jtencode_mode_type radio_jtencode_mode_type_for(radio_data_mode mode)
{
    switch (mode) {
        case RADIO_DATA_MODE_WSPR:
            return JTENCODE_MODE_WSPR;
        case RADIO_DATA_MODE_FT8:
            return JTENCODE_MODE_FT8;
        case RADIO_DATA_MODE_JT9:
            return JTENCODE_MODE_JT9;
        case RADIO_DATA_MODE_JT65:
            return JTENCODE_MODE_JT65;
        case RADIO_DATA_MODE_JT4:
            return JTENCODE_MODE_JT4;
        case RADIO_DATA_MODE_FSQ_6:
            return JTENCODE_MODE_FSQ_6;
        case RADIO_DATA_MODE_FSQ_4_5:
            return JTENCODE_MODE_FSQ_4_5;
        case RADIO_DATA_MODE_FSQ_3:
            return JTENCODE_MODE_FSQ_3;
        case RADIO_DATA_MODE_FSQ_2:
            return JTENCODE_MODE_FSQ_2;
        default:
            return 0;
    }
}

static inline void radio_reset_next_symbol_counter()
{
    if (radio_shared_state.radio_current_symbol_rate > 0) {
        radio_next_symbol_counter = (uint32_t) (((float) SYSTEM_SCHEDULER_TIMER_TICKS_PER_SECOND) /
                                                (float) radio_shared_state.radio_current_symbol_rate);
    } else {
        radio_next_symbol_counter = (uint32_t) (((float) radio_shared_state.radio_current_symbol_delay_ms_100) *
                                                (float) SYSTEM_SCHEDULER_TIMER_TICKS_PER_SECOND / 100000.0f);
    }
}

static inline bool radio_should_transmit_next_symbol()
{
    return radio_next_symbol_counter == 0;
}

static bool radio_start_transmit(radio_transmit_entry *entry)
{
    bool success;

    radio_shared_state.radio_symbol_count_interrupt = 0;
    radio_shared_state.radio_symbol_count_loop = 0;

    // LONG_TONE has no payload or encoder — just a continuous carrier/tone
    if (entry->data_mode == RADIO_DATA_MODE_LONG_TONE) {
        bool enable_gps_during_transmit = true;
        radio_current_payload_length = 0;

        usart_gps_enable(enable_gps_during_transmit);

        switch (entry->radio_type) {
        #ifdef RS41
            case RADIO_TYPE_SI4032:
                success = radio_start_transmit_si4032(entry, &radio_shared_state);
                break;
        #endif
        #ifdef DFM17
            case RADIO_TYPE_SI4063:
                success = radio_start_transmit_si4063(entry, &radio_shared_state);
                break;
        #endif
            default:
                return false;
        }

        if (!success) {
            usart_gps_enable(true);
            return false;
        }

#if LEDS_ENABLE && (ENABLE_FOX_MODE || LEDS_ENABLE_RED_TX)
        set_red_led(true);
#endif

        log_info("TX start (long tone, %d sec)\n", RADIO_TX_LONG_TONE_DURATION_SECONDS);
        radio_shared_state.radio_transmission_active = true;
        return true;
    }

    telemetry_collect(&current_telemetry_data);

    if (entry->messages != NULL && entry->message_count > 0) {
        template_replace(radio_current_payload_message, sizeof(radio_current_payload_message),
                entry->messages[entry->current_message_index], &current_telemetry_data);
    } else {
        radio_current_payload_message[0] = '\0';
    }

    radio_current_payload_length = entry->payload_encoder->encode(
            radio_current_payload, sizeof(radio_current_payload),
            &current_telemetry_data, radio_current_payload_message);

    log_info("Full payload length: %d\n", radio_current_payload_length);

#if defined(SEMIHOSTING_ENABLE) && defined(RADIO_LOGGING_ENABLE)
    log_info("Payload: ");
    log_bytes_hex(radio_current_payload_length, (char *) radio_current_payload);
    log_info("\n    ");
    log_bytes(radio_current_payload_length, (char *) radio_current_payload);
    log_info("\n");
#endif

    // USART interrupts may interfere with transmission timing
    bool enable_gps_during_transmit = false;

    switch (entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP:
            // CW timing is not as critical
            enable_gps_during_transmit = true;

            morse_encoder_new(&entry->fsk_encoder, entry->symbol_rate);
            radio_shared_state.radio_current_symbol_rate = entry->fsk_encoder_api->get_symbol_rate(&entry->fsk_encoder);
            entry->fsk_encoder_api->get_tones(&entry->fsk_encoder, &radio_shared_state.radio_current_fsk_tone_count,
                    &radio_shared_state.radio_current_fsk_tones);
            entry->fsk_encoder_api->set_data(&entry->fsk_encoder, radio_current_payload_length, radio_current_payload);
            break;
        case RADIO_DATA_MODE_RTTY:
            break;
        case RADIO_DATA_MODE_APRS_1200:
            // APRS-1200 is bit-banged in thread mode with delay_us_loop() for symbol
            // timing, which measures real time and so is corrupted by any ISR that
            // preempts the loop. The Bell-202 symbol loop therefore stops the TIM6
            // scheduler tick for the duration of TX (see radio_si4032.c). Disable the
            // GPS DMA drain too: it cannot run while the tick is stopped, and leaving
            // it enabled would let stale bytes accumulate. The circular DMA buffer
            // wraps during TX and dma_rd_pos is resynced on re-enable in
            // radio_stop_transmit(). Position is already captured by telemetry_collect
            // before TX, and the time-sync scheduler keys off GPS time-of-week, so
            // pausing GPS for the packet does not drift the schedule.
            enable_gps_during_transmit = false;

            // TODO: make bell tones and flag field count configurable
            bell_encoder_new(&entry->fsk_encoder, entry->symbol_rate, BELL_FLAG_FIELD_COUNT_1200, bell202_tones);
            radio_shared_state.radio_current_symbol_rate = entry->fsk_encoder_api->get_symbol_rate(&entry->fsk_encoder);
            entry->fsk_encoder_api->get_tones(&entry->fsk_encoder, &radio_shared_state.radio_current_fsk_tone_count,
                    &radio_shared_state.radio_current_fsk_tones);
            entry->fsk_encoder_api->set_data(&entry->fsk_encoder, radio_current_payload_length, radio_current_payload);
            break;
        case RADIO_DATA_MODE_HORUS_V2:
            // GPS should not disturb the timing of Horus modes
            enable_gps_during_transmit = true;
            mfsk_encoder_new(&entry->fsk_encoder, MFSK_4, entry->symbol_rate, HORUS_V2_TONE_SPACING_HZ_SI5351 * 100);
            radio_shared_state.radio_current_symbol_rate = entry->fsk_encoder_api->get_symbol_rate(&entry->fsk_encoder);
            entry->fsk_encoder_api->get_tones(&entry->fsk_encoder, &radio_shared_state.radio_current_fsk_tone_count,
                    &radio_shared_state.radio_current_fsk_tones);
            radio_shared_state.radio_current_tone_spacing_hz_100 = entry->fsk_encoder_api->get_tone_spacing(
                    &entry->fsk_encoder);
            entry->fsk_encoder_api->set_data(&entry->fsk_encoder, radio_current_payload_length, radio_current_payload);
            break;
        case RADIO_DATA_MODE_HORUS_V3:
            // GPS should not disturb the timing of Horus modes
            enable_gps_during_transmit = true;

            mfsk_encoder_new(&entry->fsk_encoder, MFSK_4, entry->symbol_rate, HORUS_V3_TONE_SPACING_HZ_SI5351 * 100);
            radio_shared_state.radio_current_symbol_rate = entry->fsk_encoder_api->get_symbol_rate(&entry->fsk_encoder);
            entry->fsk_encoder_api->get_tones(&entry->fsk_encoder, &radio_shared_state.radio_current_fsk_tone_count,
                    &radio_shared_state.radio_current_fsk_tones);
            radio_shared_state.radio_current_tone_spacing_hz_100 = entry->fsk_encoder_api->get_tone_spacing(
                    &entry->fsk_encoder);
            entry->fsk_encoder_api->set_data(&entry->fsk_encoder, radio_current_payload_length, radio_current_payload);
            break;
#if RADIO_TX_RS41
        case RADIO_DATA_MODE_RS41:
            if (radio_current_payload_length == 0) {
                return false;
            }
            // fall through
#endif
        case RADIO_DATA_MODE_CATS:
        case RADIO_DATA_MODE_APRS_9600:
            enable_gps_during_transmit = true;

            raw_encoder_new(&entry->fsk_encoder);
            entry->fsk_encoder_api->set_data(&entry->fsk_encoder, radio_current_payload_length, radio_current_payload);
            break;
        case RADIO_DATA_MODE_WSPR:
        case RADIO_DATA_MODE_FT8:
        case RADIO_DATA_MODE_JT65:
        case RADIO_DATA_MODE_JT4:
        case RADIO_DATA_MODE_JT9:
        case RADIO_DATA_MODE_FSQ_2:
        case RADIO_DATA_MODE_FSQ_3:
        case RADIO_DATA_MODE_FSQ_4_5:
        case RADIO_DATA_MODE_FSQ_6: {
            // Timing of these slow modes is not as critical
            enable_gps_during_transmit = true;

            char locator[5];
            jtencode_mode_type jtencode_mode = radio_jtencode_mode_type_for(entry->data_mode);

            if (wspr_locator_fixed_enabled) {
                strlcpy(locator, WSPR_LOCATOR_FIXED, 4 + 1);
            } else {
                strlcpy(locator, current_telemetry_data.locator, 4 + 1);
            }

            success = jtencode_encoder_new(&entry->fsk_encoder, sizeof(radio_current_symbol_data),
                    radio_current_symbol_data, jtencode_mode, WSPR_CALLSIGN, locator, WSPR_DBM, FSQ_CALLSIGN_FROM);
            if (!success) {
                return false;
            }
            radio_shared_state.radio_current_symbol_delay_ms_100 = entry->fsk_encoder_api->get_symbol_delay(
                    &entry->fsk_encoder);
            radio_shared_state.radio_current_tone_spacing_hz_100 = entry->fsk_encoder_api->get_tone_spacing(
                    &entry->fsk_encoder);
            entry->fsk_encoder_api->set_data(&entry->fsk_encoder, radio_current_payload_length, radio_current_payload);
            break;
        }
        default:
            return false;
    }

    usart_gps_enable(enable_gps_during_transmit);
    if (!enable_gps_during_transmit) {
        gps_driver_reset_parser();
    }

    switch (entry->radio_type) {
#ifdef RS41
        case RADIO_TYPE_SI4032:
            success = radio_start_transmit_si4032(entry, &radio_shared_state);
            break;
#endif
#ifdef DFM17
        case RADIO_TYPE_SI4063:
            success = radio_start_transmit_si4063(entry, &radio_shared_state);
            break;
#endif
#if RADIO_SI5351_ENABLE
        case RADIO_TYPE_SI5351:
            success = radio_start_transmit_si5351(entry, &radio_shared_state);
            break;
#endif
        default:
            return false;
    }

    if (!success) {
        usart_gps_enable(true);
        // TODO: stop transmit here
        return false;
    }

#if LEDS_ENABLE && (ENABLE_FOX_MODE || LEDS_ENABLE_RED_TX)
    set_red_led(true);
#endif

    log_info("TX start\n");

    radio_shared_state.radio_transmission_active = true;

    return true;
}

static inline void radio_reset_transmit_state()
{
    radio_shared_state.radio_transmission_active = false;

    radio_next_symbol_counter = 0;
    radio_current_payload_length = 0;

    radio_shared_state.radio_current_fsk_tones = NULL;
    radio_shared_state.radio_current_fsk_tone_count = 0;
    radio_shared_state.radio_current_tone_spacing_hz_100 = 0;

    radio_shared_state.radio_current_symbol_rate = 0;
    radio_shared_state.radio_current_symbol_delay_ms_100 = 0;
}

static bool radio_stop_transmit(radio_transmit_entry *entry)
{
    bool success;

    switch (entry->radio_type) {
#ifdef RS41
        case RADIO_TYPE_SI4032:
            success = radio_stop_transmit_si4032(entry, &radio_shared_state);
            break;
#endif
#ifdef DFM17
        case RADIO_TYPE_SI4063:
            success = radio_stop_transmit_si4063(entry, &radio_shared_state);
            break;
#endif
#if RADIO_SI5351_ENABLE
        case RADIO_TYPE_SI5351:
            success = radio_stop_transmit_si5351(entry, &radio_shared_state);
            break;
#endif
        default:
            return false;
    }

    radio_reset_transmit_state();

    radio_shared_state.radio_manual_transmit_active = false;
    radio_shared_state.radio_interrupt_transmit_active = false;
    radio_shared_state.radio_fifo_transmit_active = false;
    radio_shared_state.radio_dma_transfer_active = false;

    switch (entry->data_mode) {
        case RADIO_DATA_MODE_CW:
        case RADIO_DATA_MODE_PIP:
            morse_encoder_destroy(&entry->fsk_encoder);
            break;
        case RADIO_DATA_MODE_RTTY:
            break;
        case RADIO_DATA_MODE_APRS_1200:
            bell_encoder_destroy(&entry->fsk_encoder);
            break;
        case RADIO_DATA_MODE_HORUS_V2:
        case RADIO_DATA_MODE_HORUS_V3:
            mfsk_encoder_destroy(&entry->fsk_encoder);
            break;
        case RADIO_DATA_MODE_CATS:
#if RADIO_TX_RS41
        case RADIO_DATA_MODE_RS41:
#endif
            raw_encoder_destroy(&entry->fsk_encoder);
            break;
        case RADIO_DATA_MODE_WSPR:
        case RADIO_DATA_MODE_FT8:
        case RADIO_DATA_MODE_JT65:
        case RADIO_DATA_MODE_JT4:
        case RADIO_DATA_MODE_JT9:
        case RADIO_DATA_MODE_FSQ_2:
        case RADIO_DATA_MODE_FSQ_3:
        case RADIO_DATA_MODE_FSQ_4_5:
        case RADIO_DATA_MODE_FSQ_6:
            jtencode_encoder_destroy(&entry->fsk_encoder);
            break;
        case RADIO_DATA_MODE_LONG_TONE:
            break;
        default:
            return false;
    }

    usart_gps_enable(true);

#if LEDS_ENABLE && (ENABLE_FOX_MODE || LEDS_ENABLE_RED_TX)
    set_red_led(false);
#endif

    return success;
}

static bool radio_transmit_symbol(radio_transmit_entry *entry)
{
    bool success;

    switch (entry->radio_type) {
#ifdef RS41
        case RADIO_TYPE_SI4032:
            success = radio_transmit_symbol_si4032(entry, &radio_shared_state);
            break;
#endif
#ifdef DFM17
        case RADIO_TYPE_SI4063:
            success = radio_transmit_symbol_si4063(entry, &radio_shared_state);
            break;
#endif
#if RADIO_SI5351_ENABLE
        case RADIO_TYPE_SI5351:
            success = radio_transmit_symbol_si5351(entry, &radio_shared_state);
            break;
#endif
        default:
            return false;
    }

    if (success) {
        radio_shared_state.radio_symbol_count_interrupt++;
    }

    return success;
}

static void radio_reset_transmit_delay_counter()
{
#if RADIO_TX_HORUS_V2_CONTINUOUS || RADIO_TX_HORUS_V3_CONTINUOUS
  #if LANDED_MODE_ENABLE
    if (landed_is_active() && !landed_is_fast_unthrottled()) {
        radio_post_transmit_delay_counter = RADIO_POST_TRANSMIT_DELAY_MS * SYSTEM_SCHEDULER_TIMER_TICKS_PER_SECOND / 1000;
        return;
    }
  #endif
    radio_post_transmit_delay_counter = 0;
#elif RADIO_TX_RS41_CONTINUOUS
  #if LANDED_MODE_ENABLE
    if (landed_is_active() && !landed_is_fast_unthrottled()) {
        radio_post_transmit_delay_counter = RADIO_POST_TRANSMIT_DELAY_MS * SYSTEM_SCHEDULER_TIMER_TICKS_PER_SECOND / 1000;
        return;
    }
  #endif
    // The frame takes RS41_FRAME_AIRTIME_MS; wait for the rest of the frame interval
    radio_post_transmit_delay_counter = (RS41_FRAME_INTERVAL_MS - RS41_FRAME_AIRTIME_MS) * SYSTEM_SCHEDULER_TIMER_TICKS_PER_SECOND / 1000;
#else
    radio_post_transmit_delay_counter = RADIO_POST_TRANSMIT_DELAY_MS * SYSTEM_SCHEDULER_TIMER_TICKS_PER_SECOND / 1000;
#endif
}

#if RS41_CW_ID_ENABLED
static bool rs41_cw_id_sent = false;
static uint32_t rs41_cw_id_last_ms = 0;

static inline bool radio_is_rs41_cw_id_entry(radio_transmit_entry *entry)
{
    return entry->messages == rs41_cw_id_messages;
}

// Enables the CW identification entry at start-up and then every RS41_CW_ID_INTERVAL_SECONDS
static void radio_rs41_cw_id_tick()
{
    if (rs41_cw_id_sent && (HAL_GetTick() - rs41_cw_id_last_ms) < RS41_CW_ID_INTERVAL_SECONDS * 1000UL) {
        return;
    }
    for (uint8_t i = 0; i < radio_transmit_entry_count; i++) {
        if (radio_is_rs41_cw_id_entry(&radio_transmit_schedule[i])) {
            radio_transmit_schedule[i].enabled = true;
        }
    }
}
#endif

static void radio_next_transmit_entry()
{
    radio_current_transmit_entry->current_message_index =
            (radio_current_transmit_entry->current_message_index + 1) % radio_current_transmit_entry->message_count;

    radio_current_transmit_entry->current_transmit_index =
            (radio_current_transmit_entry->current_transmit_index + 1) % radio_current_transmit_entry->transmit_count;

    if (radio_current_transmit_entry->current_transmit_index == 0) {
        radio_current_transmit_entry->pass_completed = true;
#if RS41_CW_ID_ENABLED
        if (radio_is_rs41_cw_id_entry(radio_current_transmit_entry)) {
            radio_current_transmit_entry->enabled = false;
            rs41_cw_id_sent = true;
            rs41_cw_id_last_ms = HAL_GetTick();
        }
#endif
#if LANDED_MODE_ENABLE
        /* In landed PIPPING/TRANSMITTING (and throttled FAST stages), disable the entry immediately
         * so the radio cannot start another pass before landed_update()
         * runs.  Do NOT disable during STABILIZING — the radio should
         * still operate normally while confirming landing. */
        if (landed_radio_single_pass()) {
            radio_current_transmit_entry->enabled = false;
        }
#endif
    }

    radio_reset_transmit_delay_counter();
}

void radio_handle_timer_tick()
{
    if (!radio_module_initialized || radio_shared_state.radio_dma_transfer_active
        || radio_shared_state.radio_manual_transmit_active || radio_shared_state.radio_interrupt_transmit_active) {
        return;
    }

    if (radio_shared_state.radio_transmission_active) {
        if (radio_next_symbol_counter > 0) {
            radio_next_symbol_counter--;
        }

        if (radio_should_transmit_next_symbol()) {
            radio_shared_state.radio_transmit_next_symbol_flag = true;
            radio_reset_next_symbol_counter();
        }
    } else {
        if (radio_post_transmit_delay_counter > 0) {
            radio_post_transmit_delay_counter--;
        }
    }
}

void radio_handle_data_timer_tick()
{
#ifdef RS41
    radio_handle_data_timer_si4032();
#endif
#ifdef DFM17
    radio_handle_data_timer_si4063();
#endif
#if RADIO_SI5351_ENABLE
    radio_handle_data_timer_si5351();
#endif
}

static bool radio_check_time_sync(radio_transmit_entry *entry, uint32_t time_millis, uint8_t gps_fix)
{
    uint32_t time_sync_offset_millis = entry->time_sync_seconds_offset * 1000;

    if (time_millis < time_sync_offset_millis) {
        return false;
    }

    uint32_t time_sync_millis = entry->time_sync_seconds * 1000;

    uint32_t time_with_offset_millis = time_millis - time_sync_offset_millis;
    uint32_t time_sync_period_millis = time_with_offset_millis % time_sync_millis;

    if (time_sync_period_millis >= RADIO_TIME_SYNC_THRESHOLD_MS) {
        return false;
    }

    log_info("Time: %lu, fix: %d, sync: %lu - Schedule TX at %ds offset %d\n",
            time_millis, gps_fix, time_sync_period_millis,
            entry->time_sync_seconds, entry->time_sync_seconds_offset);

    return true;
}

static radio_transmit_entry *radio_find_ready_entry()
{
    // Tier 1: current entry mid-repeat sequence
    if (radio_current_transmit_entry != NULL &&
        radio_current_transmit_entry->enabled &&
        radio_current_transmit_entry->current_transmit_index != 0) {
        if (radio_post_transmit_delay_counter > 0) {
            return NULL;
        }
        return radio_current_transmit_entry;
    }

    // Tier 2: scan time-synced entries for matching window
    gps_data gps;
    gps_driver_get_current_gps_data(&gps);

    if (gps.updated) {
        uint32_t time_millis = gps.time_of_week_millis - (gps_time_leap_seconds * 1000);

        for (uint8_t i = 0; i < radio_transmit_entry_count; i++) {
            radio_transmit_entry *entry = &radio_transmit_schedule[i];
            if (!entry->enabled || entry->time_sync_seconds == 0) continue;

            uint32_t offset_millis = entry->time_sync_seconds_offset * 1000;
            if (time_millis < offset_millis) continue;

            // The scheduled slot is constant across the whole tolerance window
            // (RADIO_TIME_SYNC_THRESHOLD_MS) and increments once per period.
            // Dedup on it so the entry fires exactly once per period, no matter
            // how many GPS measurements land inside the window.
            uint32_t slot = (time_millis - offset_millis) / (entry->time_sync_seconds * 1000);
            if (entry->last_tx_slot == slot) continue;

            if (radio_check_time_sync(entry, time_millis, gps.fix)) {
                entry->last_tx_slot = slot;
                return entry;
            }
        }
    }

    // Tier 3: non-time-synced entries, round-robin, respecting post-TX delay
    if (radio_post_transmit_delay_counter == 0) {
        for (uint8_t i = 0; i < radio_transmit_entry_count; i++) {
            uint8_t idx = (radio_next_non_synced_index + i) % radio_transmit_entry_count;
            radio_transmit_entry *entry = &radio_transmit_schedule[idx];
            if (!entry->enabled || entry->time_sync_seconds > 0) continue;

            radio_next_non_synced_index = (idx + 1) % radio_transmit_entry_count;
            return entry;
        }
    }

    return NULL;
}

void radio_handle_main_loop()
{
#if RS41_CW_ID_ENABLED
    radio_rs41_cw_id_tick();
#endif

    if (!radio_shared_state.radio_transmission_active &&
        !radio_shared_state.radio_transmission_finished) {

        radio_transmit_entry *ready = radio_find_ready_entry();

        if (ready != NULL) {
            #if defined(SEMIHOSTING_ENABLE) && defined(LOGGING_ENABLE)
            telemetry_collect(&current_telemetry_data);
            log_info("Battery: %d mV\n", current_telemetry_data.battery_voltage_millivolts);
            log_info("Internal temperature: %ld C\n", current_telemetry_data.internal_temperature_celsius_100 / 100);
            log_info("Button State: %d\n", current_telemetry_data.button_adc_value);
            log_info("Time: %02d:%02d:%02d\n",
                    current_telemetry_data.gps.hours, current_telemetry_data.gps.minutes,
                    current_telemetry_data.gps.seconds);
            log_info("Fix: %d, Sats: %d, OK packets: %d, Bad packets: %d\n",
                    current_telemetry_data.gps.fix, current_telemetry_data.gps.satellites_visible,
                    current_telemetry_data.gps.ok_packets, current_telemetry_data.gps.bad_packets);
            // Not needed since this is working well
            // log_info("Drain:  Interrupted: %lu, Not_Enabled: %lu, Null: %lu, Dma_not_running: %lu, Byte_Calls: %lu\n",
            //          drain_interrupted, drain_not_enabled, drain_null_instance, drain_dma_not_running, drain_byte_calls);
            log_info("Lat: %ld *1M, Lon: %ld *1M, Alt: %ld m\n",
                    current_telemetry_data.gps.latitude_degrees_10000000 / 10,
                    current_telemetry_data.gps.longitude_degrees_10000000 / 10,
                    (current_telemetry_data.gps.altitude_mm / 1000));
            #endif

            radio_current_transmit_entry = ready;
            radio_reset_transmit_delay_counter();
            radio_start_transmit_entry = ready;
        } else {
            delay_ms(100);
            return;
        }
    }

    if (radio_current_transmit_entry == NULL) {
        return;
    }

#ifdef RS41
    radio_handle_main_loop_si4032(radio_current_transmit_entry, &radio_shared_state);
#endif
#ifdef DFM17
    radio_handle_main_loop_si4063(radio_current_transmit_entry, &radio_shared_state);
#endif

#if RADIO_SI5351_ENABLE
    radio_handle_main_loop_si5351(radio_current_transmit_entry, &radio_shared_state);
#endif

    bool first_symbol = false;
    if (radio_start_transmit_entry != NULL) {
        log_info("Start transmit\n");
        bool success = radio_start_transmit(radio_start_transmit_entry);
        start_tick = HAL_GetTick();

        radio_start_transmit_entry = NULL;
        if (!success) {
            radio_next_transmit_entry();
            return;
        }

        if (!radio_shared_state.radio_dma_transfer_active) {
            first_symbol = true;
            radio_shared_state.radio_transmit_next_symbol_flag = true;
        }
    }

    if (radio_shared_state.radio_transmission_active
        && radio_shared_state.radio_transmit_next_symbol_flag
        && !radio_shared_state.radio_fifo_transmit_active) {
        radio_shared_state.radio_transmit_next_symbol_flag = false;

        if (!radio_shared_state.radio_manual_transmit_active && !radio_shared_state.radio_interrupt_transmit_active) {
            bool success = radio_transmit_symbol(radio_current_transmit_entry);
            if (success) {
                if (first_symbol) {
                    radio_reset_next_symbol_counter();
                }
            } else {
                radio_shared_state.radio_transmission_finished = true;
            }
        }
    }

    if (radio_shared_state.radio_transmission_finished) {
        end_tick = HAL_GetTick();
        radio_stop_transmit(radio_current_transmit_entry);
        radio_shared_state.radio_transmission_finished = false;

        radio_next_transmit_entry();
#ifdef RADIO_LOGGING_ENABLE
        log_info("TX stop\n");
        log_info("Symbol count (interrupt): %ld\n", radio_shared_state.radio_symbol_count_interrupt);
        log_info("Symbol count (loop): %ld\n", radio_shared_state.radio_symbol_count_loop);
        log_info("Total ticks: %ld\n", end_tick - start_tick);
        log_info("Next symbol counter: %ld\n", radio_next_symbol_counter);
        log_info("Symbol rate: %ld\n", radio_shared_state.radio_current_symbol_rate);
        log_info("Symbol delay: %ld\n", radio_shared_state.radio_current_symbol_delay_ms_100);
        log_info("Tone spacing: %ld\n", radio_shared_state.radio_current_tone_spacing_hz_100);
#endif
    }
}

void radio_init()
{
    uint8_t count;
    for (count = 0; !radio_transmit_schedule[count].end; count++);
    radio_transmit_entry_count = count;

    memset(&current_telemetry_data, 0, sizeof(current_telemetry_data));

    telemetry_collect(&current_telemetry_data);

    for (uint8_t i = 0; i < radio_transmit_entry_count; i++) {
        radio_transmit_entry *entry = &radio_transmit_schedule[i];
        switch (entry->data_mode) {
            case RADIO_DATA_MODE_CW:
                if (entry->messages == NULL) {
                    entry->messages = cw_message_templates;
                }
                break;
            case RADIO_DATA_MODE_PIP:
                entry->messages = pip_message_templates;
                break;
            case RADIO_DATA_MODE_APRS_1200:
                entry->messages = aprs_comment_templates;
                break;
            case RADIO_DATA_MODE_HORUS_V2:
            case RADIO_DATA_MODE_HORUS_V3:
                // No messages
                break;
            case RADIO_DATA_MODE_CATS:
                entry->messages = cats_comment_templates;
                break;
            case RADIO_DATA_MODE_FT8:
            case RADIO_DATA_MODE_JT65:
            case RADIO_DATA_MODE_JT9:
            case RADIO_DATA_MODE_JT4:
                entry->messages = ftjt_message_templates;
                break;
            case RADIO_DATA_MODE_FSQ_6:
            case RADIO_DATA_MODE_FSQ_4_5:
            case RADIO_DATA_MODE_FSQ_3:
            case RADIO_DATA_MODE_FSQ_2:
                entry->messages = fsq_comment_templates;
                break;
            case RADIO_DATA_MODE_WSPR:
                // No messages
                break;
            default:
                break;
        }
        if (entry->messages != NULL) {
            for (entry->message_count = 0; entry->messages[entry->message_count] != NULL; entry->message_count++);
        }
        if (entry->transmit_count == 0) {
            entry->transmit_count = 1;
        }
        entry->last_tx_slot = UINT32_MAX;
    }

    // radio_current_transmit_entry starts NULL; radio_find_ready_entry() will
    // select the first ready entry when radio_handle_main_loop() runs.
    radio_current_transmit_entry = NULL;

#ifdef RS41
    radio_init_si4032();
#endif
#ifdef DFM17
    radio_init_si4063();
#endif

    radio_module_initialized = true;
}
