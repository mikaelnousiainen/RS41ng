#ifndef __CONFIG_INTERNAL_H
#define __CONFIG_INTERNAL_H

#define GPS_SERIAL_PORT_BAUD_RATE 38400

// The external serial port baud rate must be higher than the GPS serial port baud rate (38400)
#define EXTERNAL_SERIAL_PORT_BAUD_RATE 115200

#define RADIO_PAYLOAD_MAX_LENGTH 512
#define RADIO_SYMBOL_DATA_MAX_LENGTH 256
#ifdef RS41_RSM4x4
// RSM4x4 has more space for the payload message
#define RADIO_PAYLOAD_MESSAGE_MAX_LENGTH 128
#else
#define RADIO_PAYLOAD_MESSAGE_MAX_LENGTH 64
#endif

#define RADIO_APRS_PAYLOAD_MAX_LENGTH 192

#define HORUS_UNCODED_BUFFER_SIZE 128
#define HORUS_CODED_BUFFER_SIZE 256

// PARIS: 50 dot durations, 20 WPM -> 60ms per unit
#define MORSE_WPM_TO_SYMBOL_RATE(wpm) (1000 / (60 * 20 / wpm))

// Experimental fast frequency change routine for Si5351, not tested
#define SI5351_FAST_ENABLE false

// Bench test: auto-enter STABILIZING after this many seconds of uptime,
// bypassing the altitude arm and descent checks.  Set to 0 for flight mode.
#define LANDED_MODE_TEST_SECONDS 0

// GPS sleep test: put GPS to sleep after this many seconds of uptime.
// Radio and everything else continues normally.  Set to 0 to disable.
#define GPS_SLEEP_TEST_SECONDS 0

// Number of consecutive failed GPS init attempts before the red error strobe is
// armed at startup. A cold GPS commonly needs a retry or two to ACK, which is
// normal, so the first few failures stay silent to avoid a spurious 5s strobe.
#define GPS_INIT_RED_LED_RETRY_THRESHOLD 3

#include <stdbool.h>

// System error codes and the set_error_code() / clear_error_code() API
#include "errors.h"

// Transmit the system error code in Horus v3 as an "err" extra sensor field.
// Defaults to off here so generated configs (config_generated.h) that don't set
// it still build; manual config.h overrides this.
#ifndef HORUS_V3_TX_ERROR_CODE
#define HORUS_V3_TX_ERROR_CODE 0
#endif

extern volatile bool system_initialized;

extern char *cw_message_templates[];
extern char *pip_message_templates[];
extern char *aprs_comment_templates[];
extern char *cats_comment_templates[];
extern char *fsq_comment_templates[];
extern char *ftjt_message_templates[];

#ifdef __cplusplus
extern "C" {
#endif

void set_green_led(bool enabled);
void set_red_led(bool enabled);

#ifdef __cplusplus
}
#endif

typedef enum _sensor_type {
    NO_EXT_SENSOR = 0,
    SENSOR_BMP280,
    SENSOR_BME280,
    SENSOR_BME68X,
    SENSOR_BME690,
} sensor_type;


/**
 * Landed mode extensions: defaults for older or generated configurations and build-time checks.
 */
#define LANDED_MODE_DETECT_VELOCITY 1
#define LANDED_MODE_DETECT_ALTITUDE_STABLE 2
#define LANDED_MODE_DETECT_BOTH 3

#ifndef LANDED_MODE_ARM_RELATIVE_METERS
#define LANDED_MODE_ARM_RELATIVE_METERS 0
#endif
#ifndef LANDED_MODE_DETECT_METHOD
#define LANDED_MODE_DETECT_METHOD LANDED_MODE_DETECT_VELOCITY
#endif
#ifndef LANDED_MODE_ALT_STABLE_WINDOW_METERS
#define LANDED_MODE_ALT_STABLE_WINDOW_METERS 10
#endif
#ifndef LANDED_MODE_ALT_STABLE_SECONDS
#define LANDED_MODE_ALT_STABLE_SECONDS 120
#endif
#ifndef LANDED_MODE_APOGEE_TIMEOUT_MINUTES
#define LANDED_MODE_APOGEE_TIMEOUT_MINUTES 0
#endif
#ifndef LANDED_MODE_STAGE1_INTERVAL_SECONDS
#define LANDED_MODE_STAGE1_INTERVAL_SECONDS 0
#endif
#ifndef LANDED_MODE_STAGE1_DURATION_SECONDS
#define LANDED_MODE_STAGE1_DURATION_SECONDS 0
#endif
#ifndef LANDED_MODE_STAGE2_INTERVAL_SECONDS
#define LANDED_MODE_STAGE2_INTERVAL_SECONDS 0
#endif
#ifndef LANDED_MODE_STAGE2_DURATION_SECONDS
#define LANDED_MODE_STAGE2_DURATION_SECONDS 0
#endif
#ifndef LANDED_MODE_STAGE3_INTERVAL_SECONDS
#define LANDED_MODE_STAGE3_INTERVAL_SECONDS 0
#endif
#ifndef LANDED_MODE_STAGE3_DURATION_SECONDS
#define LANDED_MODE_STAGE3_DURATION_SECONDS 0
#endif
#ifndef LANDED_MODE_STAGE4_INTERVAL_SECONDS
#define LANDED_MODE_STAGE4_INTERVAL_SECONDS 0
#endif
#ifndef LANDED_MODE_STAGE4_DURATION_SECONDS
#define LANDED_MODE_STAGE4_DURATION_SECONDS 0
#endif
#ifndef LANDED_MODE_GPS_SLEEP_MIN_INTERVAL_SECONDS
#define LANDED_MODE_GPS_SLEEP_MIN_INTERVAL_SECONDS 60
#endif
#ifndef LANDED_MODE_TRANSMIT_COUNT
#define LANDED_MODE_TRANSMIT_COUNT 1
#endif
#ifndef LANDED_MODE_TX_CACHED_ON_NO_FIX
#define LANDED_MODE_TX_CACHED_ON_NO_FIX false
#endif

#if LANDED_MODE_ENABLE
    #if LANDED_MODE_STAGE1_INTERVAL_SECONDS < 0
        #error "LANDED_MODE_STAGE1_INTERVAL_SECONDS must be 0 (use LANDED_MODE_SLEEP_SECONDS) or positive"
    #endif
    #if (LANDED_MODE_TRANSMIT_COUNT < 1) || (LANDED_MODE_TRANSMIT_COUNT > 10)
        #error "LANDED_MODE_TRANSMIT_COUNT must be between 1 and 10"
    #endif
    #if (LANDED_MODE_DETECT_METHOD < 1) || (LANDED_MODE_DETECT_METHOD > 3)
        #error "LANDED_MODE_DETECT_METHOD must be VELOCITY, ALTITUDE_STABLE or BOTH"
    #endif
#endif

/**
 * Native RS41 mode: defaults for settings missing from older or generated configurations,
 * and build-time checks of the band profile rules.
 */
#define RS41_BAND_ISM 1
#define RS41_BAND_HAM 2

#ifndef RADIO_TX_RS41
#define RADIO_TX_RS41 false
#endif
#ifndef RADIO_TX_RS41_COUNT
#define RADIO_TX_RS41_COUNT 1
#endif
#ifndef RADIO_TX_RS41_CONTINUOUS
#define RADIO_TX_RS41_CONTINUOUS false
#endif
#ifndef RADIO_TX_FREQUENCY_RS41
#define RADIO_TX_FREQUENCY_RS41 434475000
#endif
#ifndef RS41_BAND_PROFILE
#define RS41_BAND_PROFILE RS41_BAND_ISM
#endif
#ifndef RS41_ID
#define RS41_ID "ROCKET01"
#endif
#ifndef RS41_ID_PADDING
#define RS41_ID_PADDING ' '
#endif
#ifndef RS41_TX_POWER
#define RS41_TX_POWER 3
#endif
#ifndef RS41_FRAME_INTERVAL_MS
#define RS41_FRAME_INTERVAL_MS 1000
#endif
#ifndef RS41_CW_ID_INTERVAL_SECONDS
#define RS41_CW_ID_INTERVAL_SECONDS 600
#endif
#ifndef RS41_CALIB_FIRMWARE_VERSION
#define RS41_CALIB_FIRMWARE_VERSION 0
#endif

// On-air duration of one RS41 frame: 360 bytes at 4800 baud
#define RS41_FRAME_AIRTIME_MS 600

#if RADIO_TX_RS41_CONTINUOUS && !RADIO_TX_RS41
#undef RADIO_TX_RS41
#define RADIO_TX_RS41 true
#endif

#if RADIO_TX_RS41
    #ifdef DFM17
        #error "The native RS41 mode needs the Si4032 transmitter and is not supported on DFM17"
    #endif
    #if RADIO_TX_RS41_CONTINUOUS && (RADIO_TX_HORUS_V2_CONTINUOUS || RADIO_TX_HORUS_V3_CONTINUOUS)
        #error "Only one continuous transmit mode can be enabled: RS41, Horus V2 or Horus V3"
    #endif
    #if (RADIO_TX_FREQUENCY_RS41 >= 400000000) && (RADIO_TX_FREQUENCY_RS41 <= 406000000)
        #error "RS41 mode: transmitting in the 400-406 MHz meteorological band is not allowed"
    #endif
    #if RS41_BAND_PROFILE == RS41_BAND_ISM
        // ERC Rec 70-03 Annex 1: 434.040-434.790 MHz, 10 mW ERP, 100 % duty cycle for <= 25 kHz bandwidth.
        // The window keeps the whole 25 kHz channel inside the band.
        #if (RADIO_TX_FREQUENCY_RS41 < 434052500) || (RADIO_TX_FREQUENCY_RS41 > 434777500)
            #error "RS41 mode, ISM profile: frequency must be between 434.0525 and 434.7775 MHz"
        #endif
        #if (RS41_TX_POWER < 0) || (RS41_TX_POWER > 3)
            #error "RS41 mode, ISM profile: RS41_TX_POWER must be 0-3 (10 mW ERP limit)"
        #endif
        // The landed-mode PIP beacon uses its own frequency (default 432.501 MHz, not license-free)
        #if LANDED_MODE_ENABLE && LANDED_MODE_PIP_ENABLE && \
            ((RADIO_TX_FREQUENCY_PIP < 434052500) || (RADIO_TX_FREQUENCY_PIP > 434777500))
            #error "RS41 mode, ISM profile: landed-mode PIP would transmit outside 434.0525-434.7775 MHz; set LANDED_MODE_PIP_ENABLE false or RADIO_TX_FREQUENCY_PIP inside the window"
        #endif
    #elif RS41_BAND_PROFILE == RS41_BAND_HAM
        #if (RADIO_TX_FREQUENCY_RS41 < 430000000) || (RADIO_TX_FREQUENCY_RS41 > 440000000)
            #error "RS41 mode, HAM profile: frequency must be between 430 and 440 MHz"
        #endif
        #if (RADIO_TX_FREQUENCY_RS41 >= 435000000) && (RADIO_TX_FREQUENCY_RS41 <= 438000000)
            #error "RS41 mode, HAM profile: 435-438 MHz is reserved for satellites"
        #endif
        #if (RADIO_TX_FREQUENCY_RS41 < 432500000) || (RADIO_TX_FREQUENCY_RS41 > 435000000)
            #warning "RS41 mode, HAM profile: frequency outside 432.5-435 MHz, check your band plan"
        #endif
        #if (RS41_TX_POWER < 0) || (RS41_TX_POWER > 7)
            #error "RS41 mode: RS41_TX_POWER must be 0-7"
        #endif
        #if (RS41_CW_ID_INTERVAL_SECONDS < 60) || (RS41_CW_ID_INTERVAL_SECONDS > 1800)
            #error "RS41 mode, HAM profile: RS41_CW_ID_INTERVAL_SECONDS must be 60-1800"
        #endif
    #else
        #error "RS41 mode: RS41_BAND_PROFILE must be RS41_BAND_ISM or RS41_BAND_HAM"
    #endif
    #if (RS41_FRAME_INTERVAL_MS < 1000) || (RS41_FRAME_INTERVAL_MS > 10000)
        #error "RS41 mode: RS41_FRAME_INTERVAL_MS must be between 1000 and 10000"
    #endif
#endif

#endif
