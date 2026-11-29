#ifndef __CONFIG_H
#define __CONFIG_H

// When a generated configuration is present (built from config.yaml by the config
// generator / Docker build), use it instead of the defaults below. The build system
// defines RS41NG_USE_GENERATED_CONFIG only when src/config_generated.h exists.
// config_generated.h is a self-contained replacement for the body of this file and
// also includes config_internal.h, so we skip the defaults entirely in that case.
#ifdef RS41NG_USE_GENERATED_CONFIG
#include "config_generated.h"
#else

// Note: these defines for radiosonde type (RS41, DFM17) are no longer used in this config file.  They are defined in your compile
// command line as noted in the README.md.  Do not set them here.  

/**
 * Basic configuration
 */

// Set the tracker amateur radio call sign here.  Note, if you want a SSID or SUFFIX, those are added by separate defines below.
#define CALLSIGN "4FSKTEST"

// Delay after transmission for modes that do not use time synchronization. Zero delay allows continuous transmit mode for Horus Binary. Max value: 200000 milliseconds or 200 seconds
#define RADIO_POST_TRANSMIT_DELAY_MS 500

// The COUNT settings define the number of times that each type of transmission is repeated

// It is strongly recommended to use Horus Binary V3 and the latest version of Horus GUI or WebHorus (horus.sondehub.org) for reception.

#define RADIO_TX_CW false
#define RADIO_TX_CW_COUNT 1
#define RADIO_TX_PIP false
#define RADIO_TX_PIP_COUNT 1
#define RADIO_TX_APRS false
#define RADIO_TX_APRS_COUNT 1
#define RADIO_TX_APRS_9600 false
#define RADIO_TX_APRS_9600_COUNT 1
#define RADIO_TX_HORUS_V2 false
#define RADIO_TX_HORUS_V2_COUNT 1
#define RADIO_TX_HORUS_V3 true
#define RADIO_TX_HORUS_V3_COUNT 5
#define RADIO_TX_CATS false
#define RADIO_TX_CATS_COUNT 1
#define RADIO_TX_RS41 false
#define RADIO_TX_RS41_COUNT 1
#define RADIO_TX_LONG_TONE false
#define RADIO_TX_LONG_TONE_COUNT 1
#define RADIO_TX_LONG_TONE_DURATION_SECONDS 10

// Continuous transmit mode can be enabled for *either* Horus V2 or V3, but not both. This disables all other transmission modes.
#define RADIO_TX_HORUS_V2_CONTINUOUS false
#define RADIO_TX_HORUS_V3_CONTINUOUS false
// Continuous transmit mode for the native RS41 format (see the RS41 mode settings below). This disables all other transmission modes.
#define RADIO_TX_RS41_CONTINUOUS false

// Transmit frequencies for the transmitter modes
#define RADIO_TX_FREQUENCY_CW        432501000
#define RADIO_TX_FREQUENCY_PIP       432501000
#define RADIO_TX_FREQUENCY_APRS_1200 432500000
#define RADIO_TX_FREQUENCY_APRS_9600 432500000
// Use a frequency offset to place FSK tones slightly above the defined frequency for SSB reception
#define RADIO_TX_FREQUENCY_HORUS_V2  432501000
#define RADIO_TX_FREQUENCY_HORUS_V3  432501000
#define RADIO_TX_FREQUENCY_CATS      434100000
#define RADIO_TX_FREQUENCY_LONG_TONE 432501000
// Native RS41 mode frequency. Must be inside the window of the selected RS41_BAND_PROFILE.
#define RADIO_TX_FREQUENCY_RS41     434475000

// Enable this setting to require a GPS fix before transmitting after power-on. If GPS fix has already been established, losing lock will
// not prevent the radio from transmitting
#define RADIO_TX_WAIT_FOR_GPS_LOCK false

// Fox Mode -- disables GPS and follows transmit scheme above
// Use RADIO_POST_TRANSMIT_DELAY_MS to define wait periods between transmissions
// Use CW, PIP and LONG_TONE settings 
#define ENABLE_FOX_MODE false
// Change CW modes (CW, PIP, LONG_TONE) to be FM modulated
#define ENABLE_FM_CW false
// Delay in ms for FM CW transmit
#define FM_CW_TX_DELAY 500 
// Frequency in Hz of FM CW tone
#define FM_TONE_FREQ 1000

// Enable transmitting Horus V3 on an additional frequency
// NOTE: It is recommended to use continuous mode or to change the _COUNT parameter to 1 if using this mode
// #define RADIO_TX_FREQUENCY_HORUS_V3_ALT  432701000

// RS41 only: Built-in Si4032 radio chip transmission configuration
// Si4032 transmit power: 0..7
// 0 = -1dBm, 1 = 2dBm, 2 = 5dBm (~3 mW), 3 = 8dBm (~6 mW), 4 = 11dBm (~12 mW), 5 = 14dBm (25 mW), 6 = 17dBm (50 mW), 7 = 20dBm (100 mW)
// @ 3.0V, 0: 12mA, 1: 16mA, 2: 19mA, 3: 26mA, 4: 34mA, 5: 45mA, 6: 57mA, 7: 73mA
// This defaults to 5 (14 dBm, 25 mW), which is a good setting for Horus 4FSK transmissions and it saves power.
// For APRS usage, you might want to use maximum power setting of 7 (20 dBm, 100 mW). Note that this setting reduces battery life.
// See the README for details about power consumption.
#define RADIO_SI4032_TX_POWER 5


/**
 * DFM-17 only: Built-in Si4063 radio chip transmission configuration
 */

// Si4063 transmit power: 0..127
/*
Setting, measured RF output power, relative DC power draw
7, 0 dBm (~0mW), 0 mW DC
10, 3.3 dBm (~2mW), 26 mW DC
14, 6.2 dBm (~4mW), 54 mW DC
22, 10.2 dBm (~10mW), 114 mW DC
32, 13.2 dBm (~20mW), 186 mW DC <-- Recommended
48, 16.7 dBm (~47mW), 294 mW DC
80, 20.1 dBm (~100mW), 462 mW DC
127, 21.5 dBm (~141mW), 558 mW DC
*/
#define RADIO_SI4063_TX_POWER 32

// Use crystal capacitance LUT to better maintain frequency stability over temperature. 
// Recommended for temperature below 0C
#define RADIO_SI4063_TX_CORRECT true

// Append processor and crystal capacitance values to Horus v3 telem
#define TX_DFM_ADDITIONAL_TELEM true

/* General Settings */

// Disabling LEDs will save power
// Green LED: Blinking when not ready for flight (no GPS lock), solid when ready for flight (GPS locked)
// Yellow LED (DFM only): always on -- power LED (per label)
// Red LED: Illuminated only for errors.
#define LEDS_ENABLE true
// Change the behavior of the red LED to illuminate when transmitting
#define LEDS_ENABLE_RED_TX false

// Disable LEDs above the specified altitude (in meters) to save power. Set to zero to disable this behavior.
#define LEDS_DISABLE_ALTITUDE_METERS 2000

// Allow powering off the sonde by pressing the button for over a second
#define ALLOW_POWER_OFF false

// Number of character pairs to include in locator
#define LOCATOR_PAIR_COUNT_FULL 6 // max. 6 (12 characters WWL)

// Threshold for time-synchronized modes regarding how far from scheduled transmission time the transmission is still allowed
#define RADIO_TIME_SYNC_THRESHOLD_MS 2000

// Number of leap seconds to add to the raw GPS time reported by the GPS chip (see https://timetoolsltd.com/gps/what-is-gps-time/ for more info)
// This value is used by default, but if the received GPS data contains indication about leap seconds, that one is used instead.
#define GPS_TIME_LEAP_SECONDS 18

// Enable this setting to require 3D fix (altitude required, enable for airborne use), otherwise 2D fix is enough
#define GPS_REQUIRE_3D_FIX true

// Enable power-saving features of the GPS chip to save power.
// This option should be safe to enable, as it enters a selective power saving mode.
// If the GPS chip loses fix, it will enter a higher power state automatically.
// Note that power saving mode is only enabled after the GPS chip has acquired good GPS fix for the first time.
// It is not necessary to use power saving on short flights (e.g. less than 6 hours).
// Based on measurements Mark VK5QI, enabling this reduces power consumption by about 30-40 mA (~50%) to around 30-50 mA,
// where the consumption is 70-90 mA when power saving is not enabled and any radio transmitters are idle.
// See the README for details about power consumption.
// NOTE: THIS IS NOT YET RECOMMENDED FOR THE RSM4X4-series PCBs! The u-blox M10050 does not properly enter a power-saving tracking state,
// so no power savings are realized. The power saving mode requires Beidou B1C constellation to be disabled, so it provides no benefits, only problems.
// RS41 RSM4x4 notes (u-blox MAX-10 series): https://content.u-blox.com/sites/default/files/MAX-M10S_IntegrationManual_UBX-20053088.pdf section 3.6.2
#define GPS_POWER_SAVING_ENABLE false

// Enable NMEA output from GPS via external serial port.
// On RS41, this uses USART3 (PB10/PB11) which shares pins with the I²C bus (Si5351 and sensors).
// On DFM17, this can use USART1 (PA9/PA10 on Mini-USB header) or USART3 (PB10/PB11 on 4-pin PCB header). USART1 does not conflict with I²C.
#define GPS_NMEA_OUTPUT_VIA_SERIAL_PORT_ENABLE false

// Select the USART for external serial output on DFM17: 1 = USART1 (PA9/PA10), 3 = USART3 (PB10/PB11)
// USART1 is recommended as it does not share pins with the I²C bus.
// This setting is ignored on RS41 (always USART3).
#define DFM17_USART_EXT_PORT 1

#if defined(RS41) && (GPS_NMEA_OUTPUT_VIA_SERIAL_PORT_ENABLE) && ((RADIO_SI5351_ENABLE) || (SENSOR_BMP280_ENABLE))
#error GPS NMEA output via serial port cannot be enabled simultaneously with the I2C bus on RS41 (shared PB10/PB11 pins).
#endif

#if defined(DFM17) && (GPS_NMEA_OUTPUT_VIA_SERIAL_PORT_ENABLE) && (DFM17_USART_EXT_PORT == 3) && ((RADIO_SI5351_ENABLE) || (SENSOR_BMP280_ENABLE))
#error GPS NMEA output via USART3 cannot be enabled simultaneously with the I2C bus on DFM17 (shared PB10/PB11 pins).
#endif

/**
 * Landed mode battery conservation settings
 *
 * When enabled, landed mode conserves battery after the balloon has landed.
 * It is armed when altitude exceeds the arm threshold during ascent, then
 * requires the altitude to drop back below the arm threshold before landing
 * detection begins (prevents false triggers during float).  After landing
 * (velocity near zero for the stationary period), the GPS and radio are put
 * to sleep.  Periodically the system wakes, acquires a fix, transmits all
 * enabled modes once, then sleeps again.  An auto-detected geofence around
 * the landing site disables landed mode if the unit moves; it can re-enter
 * landed mode if it settles again (with a new geofence center).
 */
#define LANDED_MODE_ENABLE false
// Altitude in meters that must be exceeded during ascent to arm landed mode.
#define LANDED_MODE_ARM_ALTITUDE_METERS 5000
// Maximum absolute vertical speed in cm/s to consider "stationary" (50 = 0.5 m/s)
#define LANDED_MODE_CLIMB_THRESHOLD_CM_S 50
// Maximum ground speed in cm/s to consider "stationary" (50 = 0.5 m/s)
#define LANDED_MODE_SPEED_THRESHOLD_CM_S 50
// Number of consecutive seconds the unit must be stationary before entering landed mode.
#define LANDED_MODE_STATIONARY_SECONDS 600
// Sleep duration in seconds between wake-transmit cycles while in landed mode.
#define LANDED_MODE_SLEEP_SECONDS 300
// Maximum time in seconds to wait for GPS fix after waking before transmitting anyway.
#define LANDED_MODE_GPS_FIX_TIMEOUT_SECONDS 120
// Safety maximum time in seconds for the transmit cycle (normally the cycle completes on its own).
#define LANDED_MODE_TRANSMIT_SECONDS 30
// Geofence radius in meters from the landing point.  If the unit moves beyond this radius,
// landed mode is disabled (returns to armed).  Set to 0 to disable the geofence.
#define LANDED_MODE_GEOFENCE_RADIUS_METERS 100

// Emit a PIP at this interval (seconds) while sleeping, without waking the GPS.
// Uses the existing PIP radio infrastructure (morse 'E' character).
#define LANDED_MODE_PIP_ENABLE true
#define LANDED_MODE_PIP_INTERVAL_SECONDS 10
// When true, LEDs are forced off during landed sleep/acquire states and only
// enabled during TRANSMITTING or PIPPING to conserve power.
#define LANDED_MODE_LEDS_TRANSMIT_ONLY true

// Arm relative to the launch site: when > 0, landed mode arms when the altitude exceeds the altitude of the
// first 3D fix after power-on plus this many meters, instead of LANDED_MODE_ARM_ALTITUDE_METERS.
// Rocket preset: 50
#define LANDED_MODE_ARM_RELATIVE_METERS 0
// Landing detection: LANDED_MODE_DETECT_VELOCITY (speed and climb below the thresholds for
// LANDED_MODE_STATIONARY_SECONDS after descending below the arm altitude),
// LANDED_MODE_DETECT_ALTITUDE_STABLE (altitude within +/- LANDED_MODE_ALT_STABLE_WINDOW_METERS for
// LANDED_MODE_ALT_STABLE_SECONDS; also detects a landing above the arm altitude, e.g. on a hill)
// or LANDED_MODE_DETECT_BOTH. Rocket preset: ALTITUDE_STABLE
#define LANDED_MODE_DETECT_METHOD LANDED_MODE_DETECT_VELOCITY
#define LANDED_MODE_ALT_STABLE_WINDOW_METERS 10
#define LANDED_MODE_ALT_STABLE_SECONDS 120
// When > 0: treat as landed this many minutes after the highest altitude if no landing was detected,
// e.g. when the GPS has no fix on the ground. Rocket preset: 10
#define LANDED_MODE_APOGEE_TIMEOUT_MINUTES 0
// Post-landing schedule: up to 4 stages of {interval, duration}, used in order; a duration of 0 or
// the last used stage lasts forever, an interval of 0 means the stage is not used. Stages with an
// interval below LANDED_MODE_GPS_SLEEP_MIN_INTERVAL_SECONDS keep the GPS on and transmit once per
// interval (1 = transmit as before landing); longer stages use the sleep / wake cycle with the
// interval as the wake period. A stage 1 interval of 0 means LANDED_MODE_SLEEP_SECONDS, so the default
// is a single stage of LANDED_MODE_SLEEP_SECONDS (the original behaviour).
// Rocket preset: 1 s for 1 h, 5 s for 1 h, 10 s for 4 h, then 60 s forever.
#define LANDED_MODE_STAGE1_INTERVAL_SECONDS 0
#define LANDED_MODE_STAGE1_DURATION_SECONDS 0
#define LANDED_MODE_STAGE2_INTERVAL_SECONDS 0
#define LANDED_MODE_STAGE2_DURATION_SECONDS 0
#define LANDED_MODE_STAGE3_INTERVAL_SECONDS 0
#define LANDED_MODE_STAGE3_DURATION_SECONDS 0
#define LANDED_MODE_STAGE4_INTERVAL_SECONDS 0
#define LANDED_MODE_STAGE4_DURATION_SECONDS 0
#define LANDED_MODE_GPS_SLEEP_MIN_INTERVAL_SECONDS 60
// Messages sent per mode on each landed transmission (wake-up or short-interval slot). Rocket preset: 3
#define LANDED_MODE_TRANSMIT_COUNT 1
// When the GPS wakes up but gets no fix, transmit anyway instead of staying silent. Modes that keep
// the last position (such as the native RS41 mode) then send the landing position. Rocket preset: true
#define LANDED_MODE_TX_CACHED_ON_NO_FIX false


/* Mode specific settings */

/**
 * APRS mode settings
 *
 * APRS SSID:
 *
 * '0' = (-0) Your primary station usually fixed and message capable
 * '1' = (-1) generic additional station, digi, mobile, wx, etc
 * '2' = (-2) generic additional station, digi, mobile, wx, etc
 * '3' = (-3) generic additional station, digi, mobile, wx, etc
 * '4' = (-4) generic additional station, digi, mobile, wx, etc
 * '5' = (-5) Other networks (Dstar, Iphones, Androids, Blackberry's etc)
 * '6' = (-6) Special activity, Satellite ops, camping or 6 meters, etc
 * '7' = (-7) walkie talkies, HT's or other human portable
 * '8' = (-8) boats, sailboats, RV's or second main mobile
 * '9' = (-9) Primary Mobile (usually message capable)
 * 'A' = (-10) internet, Igates, echolink, winlink, AVRS, APRN, etc
 * 'B' = (-11) balloons, aircraft, spacecraft, etc
 * 'C' = (-12) APRStt, DTMF, RFID, devices, one-way trackers*, etc
 * 'D' = (-13) Weather stations
 * 'E' = (-14) Truckers or generally full time drivers
 * 'F' = (-15) generic additional station, digi, mobile, wx, etc
 */

#define APRS_CALLSIGN CALLSIGN
#define APRS_SSID 'B'
// See APRS symbol table documentation in: http://www.aprs.org/symbols/symbolsX.txt
#define APRS_SYMBOL_TABLE '/' // '/' denotes primary and '\\' denotes alternate APRS symbol table
#define APRS_SYMBOL 'O'
// Maximum length: depends on the packet contents, but keeping this under 100 characters is usually safe.
// Note that many hardware APRS receivers show a limited number of APRS comment characters, such as 43 or 67 chars.
// The max APRS packet length (including all settings below) cannot exceed 192 characters. 
#define APRS_COMMENT "https://amateur.sondehub.org/" CALLSIGN
#define APRS_RELAYS "" // No spaces. This is where you can define "WIDE1-1,WIDE2-1" etc, but it is highly discouraged for balloons.
#define APRS_DESTINATION "APZ41N"
#define APRS_DESTINATION_SSID '0'
// Generate an APRS weather report instead of a position report. This will override the APRS symbol with the weather station symbol.
#define APRS_WEATHER_REPORT_ENABLE false

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define APRS_TIME_SYNC_SECONDS 0
#define APRS_9600_TIME_SYNC_SECONDS 0
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define APRS_TIME_SYNC_OFFSET_SECONDS 0
#define APRS_9600_TIME_SYNC_OFFSET_SECONDS 0

/**
 * Common Horus 4FSK mode settings
 */

#define HORUS_FREQUENCY_OFFSET_SI4032 0
#define HORUS_FREQUENCY_OFFSET_SI4063 0

/**
 * Horus V2 4FSK mode settings -- Horus V2 has been deprecated in favor of V3. Please use V3 whenever possible. 
 */

// NOTE: Payload ID 256 (4FSKTEST-V2) is for testing purposes only, and should not be used on an actual flight.
// Please request a new payload ID in GitHub according to the instructions at: https://github.com/projecthorus/horusdemodlib/wiki#how-do-i-transmit-it
#define HORUS_V2_PAYLOAD_ID 256
#define HORUS_V2_BAUD_RATE_SI4032 100
#define HORUS_V2_BAUD_RATE_SI4063 100
#define HORUS_V2_BAUD_RATE_SI5351 50
#define HORUS_V2_PREAMBLE_LENGTH 4
#define HORUS_V2_TONE_SPACING_HZ_SI5351 270

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define HORUS_V2_TIME_SYNC_SECONDS 0
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define HORUS_V2_TIME_SYNC_OFFSET_SECONDS 0

/**
 * Horus V3 4FSK mode settings
 */

// NOTE: Every character adds 6 bits to your packet size! Try and limit the callsign to 5-8 characters. 
// This value is set by the callsign above, but can be overridden here. 
#define HORUS_V3_PAYLOAD_CALLSIGN CALLSIGN
// This SUFFIX will appended to HORUS_V3_PAYLOAD_CALLSIGN.  Ex: "-11"
#define HORUS_V3_CALLSIGN_SUFFIX ""
#define HORUS_V3_BAUD_RATE_SI4032 100
#define HORUS_V3_BAUD_RATE_SI4063 100
#define HORUS_V3_BAUD_RATE_SI5351 50
#define HORUS_V3_PREAMBLE_LENGTH 4
#define HORUS_V3_TONE_SPACING_HZ_SI5351 270
#define HORUS_V3_NOHUB false // Disable uploading to SondeHub
// Transmit the system error code (see errors.h, also available as $err) as an "err" extra sensor field
#define HORUS_V3_TX_ERROR_CODE false

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define HORUS_V3_TIME_SYNC_SECONDS 0
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define HORUS_V3_TIME_SYNC_OFFSET_SECONDS 0

/**
 * Native RS41 mode settings
 *
 * Transmits genuine Vaisala RS41 telemetry frames (4800 baud 2-FSK), so that unmodified radiosonde
 * receivers (MySondyGo, rdzTTGOsonde, radiosonde_auto_rx) decode the tracker as an RS41.
 * Transmitting in the 400-406 MHz meteorological band is refused at build time.
 *
 * IMPORTANT: disable uploads to SondeHub / radiosondy in your receivers when tracking, so that the
 * tracker does not show up as a radiosonde on public maps. See docs/rs41-native-mode.md.
 */

// Band profile: RS41_BAND_ISM (license-free SRD band 434.040-434.790 MHz, max power step 3)
// or RS41_BAND_HAM (licensed amateurs, 430-440 MHz excluding the 435-438 MHz satellite segment).
#define RS41_BAND_PROFILE RS41_BAND_ISM
// The 8-character ID shown by receivers as the sonde serial. For the HAM profile this must be your call sign.
// Allowed characters: A-Z, 0-9 and '-'. Avoid IDs that look like real Vaisala serials (a letter followed by 7 digits).
#define RS41_ID "ROCKET01"
// Padding for IDs shorter than 8 characters
#define RS41_ID_PADDING ' '
// Si4032 TX power step for the RS41 mode (0-7). The ISM profile allows at most 3 (about +8 dBm).
#define RS41_TX_POWER 3
// Interval between frames in continuous mode (milliseconds, 1000-10000). One frame takes 600 ms.
#define RS41_FRAME_INTERVAL_MS 1000
// HAM profile only: CW identification "DE <CALLSIGN>" on the RS41 frequency at start-up and then every
// this many seconds (60-1800), using CW_SPEED_WPM. It takes the place of one RS41 frame.
#define RS41_CW_ID_INTERVAL_SECONDS 600

/**
 * CATS mode settings
 */
// CATS is a new digital mode, vaguely meant to be a better APRS (but also much more powerful)
// While it offers a number of advantages, probably the best one for balloons is the rapid beacon rate.
// The protocol is meant to allow for a much higher channel capacity, so beaconing every second is totally fine.
// For more information, see here: https://cats.radio/
#define CATS_CALLSIGN CALLSIGN
// The CATS SSID value is a number from 0 to 255, used to differentiate between stations with the same call sign.
// There is no special meaning for the numbers (compared to APRS SSIDs).
// If you're relying on APRS gating, be sure to set an SSID below 100 or the APRS network may reject it.
#define CATS_SSID 11
// CATS icon
// Some common icons: 0 = no icon, 2 = car, 3 = house, 13 = balloon, 14 = airplane, 18 = person, 21 = satellite, 22 = computer
// See the CATS standard for more options https://gitlab.scd31.com/cats/cats-standard/builds/artifacts/master/file/standard.pdf?job=build
#define CATS_ICON 13
// The maximum CATS comment length supported by RS41ng is about 100 characters. The CATS standard allows for up to 255 characters.
#define CATS_COMMENT "RS41ng radiosonde firmware test"
#define CATS_REPORTED_TX_POWER_DBM 17
// CATS is balloon - You probably want this to be true for a balloon payload
// Set to false if you're using your radiosonde for something other than a balloon payload
// We don't want non-balloons showing up as balloons on FELINET!
#define CATS_IS_BALLOON true

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define CATS_TIME_SYNC_SECONDS 0
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define CATS_TIME_SYNC_OFFSET_SECONDS 0

/**
 * CW settings
 */

// CW speed in WPM, range 5 - 40
#define CW_SPEED_WPM 20

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define CW_TIME_SYNC_SECONDS 0
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define CW_TIME_SYNC_OFFSET_SECONDS 0

/**
 * Pip settings (short beep generated using CW to indicate presence of the transmitter)
 */

// Pip speed is defined as CW WPM, range 5 - 40
#define PIP_SPEED_WPM 18

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define PIP_TIME_SYNC_SECONDS 0
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define PIP_TIME_SYNC_OFFSET_SECONDS 0

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define LONG_TONE_TIME_SYNC_SECONDS 0
#define LONG_TONE_TIME_SYNC_OFFSET_SECONDS 0

/**
 * I2C Bus Settings
 */

// Define the I²C bus clock speed in Hz. (old RS41 only)
// The default of 100000 (= 100 kHz) should be used with the Si5351 clock generator to allow fast frequency changes.
// Note that some BMP280 sensors may require decreasing the clock speed to 10000 (= 10 kHz)
#define I2C_BUS_CLOCK_SPEED 100000

// The STM32L4 on the RSM4x4 series uses a timing configuration register: 
// 0x20422727 = 100KHz
// 0x9044A747 = 10KHz
#define I2C_BUS_TIMING 0x20422727

// I2C timing for 24 MHz PCLK1, 100 kHz standard mode (I2C2)
// PRESC=2, SCLDEL=4, SDADEL=2, SCLH=0x27(5µs), SCLL=0x27(5µs)
// 0x20422727
// I2C timing for 24 MHz PCLK1, 10 kHz asymmetric duty (I2C2)
// PRESC=9, SCLDEL=4, SDADEL=4, SCLH=0xA7(70µs), SCLL=0x47(30µs)
// Asymmetric duty cycle: 70% high / 30% low compensates for slow rise time with internal pull-ups
// 0x9044A747

// Enable use of an externally connected I²C BMP280/BME280 atmospheric sensor
// NOTE: Only BME280 sensors will report humidity. For BMP280 humidity readings will be zero.
#define SENSOR_BMP280_ENABLE false
// BMP280/BME280 I²C device address is usually 0x76 or 0x77.
#define SENSOR_BMP280_I2C_ADDRESS 0x77

// Enable use of a BME680/688/690 atmospheric sensor -- similar to BME280, but with Gas measurements
#define SENSOR_BME68X_ENABLE false
#define SENSOR_BME68X_I2C_ADDRESS 0x77
#define SENSOR_BME690_ENABLE false
#define SENSOR_BME690_I2C_ADDRESS 0x77

// BME680/688/690 gas measurement parameters
#define SENSOR_BME_6XX_GAS_MEASUREMENT false
// Gas heater duration in ms
#define SENSOR_BME_6XX_GAS_HEATER_DURATION 100
// Gas heater temperature in degrees C
#define SENSOR_BME_6XX_GAS_HEATER_TEMP 300


// Enable use of an externally connected I²C RadSens radiation sensor
#define SENSOR_RADSENS_ENABLE false
// Expected RadSens chip ID to verify initialization of the sensor, default is 0x7D.
#define SENSOR_RADSENS_CHIP_ID 0x7D
// RadSens I²C device address, default is 0x66.
#define SENSOR_RADSENS_I2C_ADDRESS 0x66
// Uncomment to set RadSens sensor sensitivity (imp/MKR). The default value is 105 imp/MKR.
// The value is stored in the non-volatile memory of the microcontroller.
#define SENSOR_RADSENS_SENSITIVITY 105

// Enable pulse counter via expansion header pin for use with devices like Geiger counters.
// This disables the external I²C bus and the serial port as the expansion header pin 2 (I2C2_SDA (PB11) / UART3 RX) is used for pulse input.
// Also changes the Horus 4FSK data format and adds a custom data field for pulse count.
// The pulse count will wrap to zero at 65535 as it is stored as a 16-bit unsigned integer value.
#define PULSE_COUNTER_ENABLE false

// Pulse counter pin modes
#define PULSE_COUNTER_PIN_MODE_FLOATING 0
#define PULSE_COUNTER_PIN_MODE_INTERNAL_PULL_UP 1
#define PULSE_COUNTER_PIN_MODE_INTERNAL_PULL_DOWN 2

// Enable the internal pull-up or pull-down resistor on expansion header pin 2 (I2C2_SDA (PB11) / UART3 RX)
// This is necessary if the pulse counter needs to count pulses where the pin is pulled low (ground) or high (VCC) during the pulse.
// Set to "floating" if the circuit that generates the pulses already has a pull-up or a pull-down resistor.
#define PULSE_COUNTER_PIN_MODE PULSE_COUNTER_PIN_MODE_INTERNAL_PULL_UP

// Pulse counter interrupt edges
#define PULSE_COUNTER_INTERRUPT_EDGE_FALLING 1
#define PULSE_COUNTER_INTERRUPT_EDGE_RISING 2

// Set the edge of the pulse where the interrupt is triggered: falling or rising.
#define PULSE_COUNTER_INTERRUPT_EDGE PULSE_COUNTER_INTERRUPT_EDGE_FALLING

/**
 * External Si5351 radio chip transmission configuration
 */

// Enable use of an externally connected I²C Si5351 clock generator chip for HF radio transmissions
#define RADIO_SI5351_ENABLE false

// Si5351 transmit power: 0..3
// Si5351 drive strength: 0 = 2mA, 1 = 4mA, 2 = 6mA, 3 = 8mA
#define RADIO_SI5351_TX_POWER 3

// Which modes to transmit using an externally connected Si5351 chip in the I²C bus
// The COUNT settings define the number of times that each type of transmission is repeated
#define RADIO_SI5351_TX_CW true
#define RADIO_SI5351_TX_CW_COUNT 1
#define RADIO_SI5351_TX_PIP false
#define RADIO_SI5351_TX_PIP_COUNT 6
#define RADIO_SI5351_TX_HORUS_V2 false
#define RADIO_SI5351_TX_HORUS_V2_COUNT 4
#define RADIO_SI5351_TX_HORUS_V3 true
#define RADIO_SI5351_TX_HORUS_V3_COUNT 4
#define RADIO_SI5351_TX_JT9 false
#define RADIO_SI5351_TX_JT9_COUNT 1
#define RADIO_SI5351_TX_JT65 false
#define RADIO_SI5351_TX_JT65_COUNT 1
#define RADIO_SI5351_TX_JT4 false
#define RADIO_SI5351_TX_JT4_COUNT 1
#define RADIO_SI5351_TX_WSPR false
#define RADIO_SI5351_TX_WSPR_COUNT 1
#define RADIO_SI5351_TX_FSQ false
#define RADIO_SI5351_TX_FSQ_COUNT 1
#define RADIO_SI5351_TX_FT8 false
#define RADIO_SI5351_TX_FT8_COUNT 1

// Transmit frequencies for the Si5351 transmitter modes
#define RADIO_SI5351_TX_FREQUENCY_CW         3595000UL
#define RADIO_SI5351_TX_FREQUENCY_PIP        3595000UL
#define RADIO_SI5351_TX_FREQUENCY_HORUS_V2   3608000UL
#define RADIO_SI5351_TX_FREQUENCY_HORUS_V3   3608000UL
#define RADIO_SI5351_TX_FREQUENCY_JT9        14085000UL    // Was: 14078700UL
#define RADIO_SI5351_TX_FREQUENCY_JT65       14085000UL    // Was: 14078300UL
#define RADIO_SI5351_TX_FREQUENCY_JT4        14085000UL    // Was: 14078500UL
#define RADIO_SI5351_TX_FREQUENCY_WSPR       14085000UL    // Was: 14097200UL
#define RADIO_SI5351_TX_FREQUENCY_FSQ        3608350UL    // Was: 7105350UL     // Base freq is 1350 Hz higher than dial freq in USB
#define RADIO_SI5351_TX_FREQUENCY_FT8        14085000UL    // Was: 14075000UL

/**
 * WSPR settings
 */
#define WSPR_CALLSIGN CALLSIGN
#define WSPR_LOCATOR_FIXED_ENABLED false
#define WSPR_LOCATOR_FIXED "AA00"
#define WSPR_DBM 10

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define WSPR_TIME_SYNC_SECONDS 120
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define WSPR_TIME_SYNC_OFFSET_SECONDS 1

/**
 * FSQ settings
 */
#define FSQ_CALLSIGN_FROM CALLSIGN

#define FSQ_SUBMODE RADIO_DATA_MODE_FSQ_3

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define FSQ_TIME_SYNC_SECONDS 0
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define FSQ_TIME_SYNC_OFFSET_SECONDS 0

/**
 * FT/JT mode settings
 */

// Schedule transmission every 15 seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
#define FT8_TIME_SYNC_SECONDS 15
// Delay transmission for 1 second after the scheduled time.
#define FT8_TIME_SYNC_OFFSET_SECONDS 1

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define JT9_TIME_SYNC_SECONDS 60
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define JT9_TIME_SYNC_OFFSET_SECONDS 1

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define JT4_TIME_SYNC_SECONDS 60
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define JT4_TIME_SYNC_OFFSET_SECONDS 1

// Schedule transmission every N seconds, counting from beginning of an hour (based on GPS time). Set to zero to disable time sync.
// See the README file for more detailed documentation about time sync and its offset setting
#define JT65_TIME_SYNC_SECONDS 60
// Delay transmission for an N second offset, counting from the scheduled time set with TIME_SYNC_SECONDS.
#define JT65_TIME_SYNC_OFFSET_SECONDS 1

/**
 * Advanced GPS settings - Do not modify if you are not sure what you are doing!
 * The default settings are suitable for high-altitude balloon flights.
 */

// GPS Dynamic Platform model: (default: 6 - Airborne <1g)
// - 0 Portable
// - 2 Stationary
// - 3 Pedestrian
// - 4 Automotive
// - 5 Sea
// - 6 Airborne with <1g Acceleration
// - 7 Airborne with <2g Acceleration
// - 8 Airborne with <4g Acceleration
#define GPS_DYNAMIC_MODEL 6

// GPS Position Fixing Mode: (default: 2 - 3D only)
// - 1: 2D only
// - 2: 3D only
// - 3: Auto 2D/3D
#define GPS_POSITION_FIXING_MODE 2

// Measurement Rate in milliseconds (default: 1000)
// GPS measurements are taken every GPS_MEASUREMENT_RATE milliseconds
// The UBX-G6010 in the older RS41 radiosondes (PCB revisions 4x1 and 4x2) should support rates up to 5 Hz (200 ms).
// * Values < 200ms do not seem to work (not accepted by the GPS chip). 1000ms is a good value for most flights.
// * The RSM4x4 platform does not seem to accept values above 1000
#define GPS_MEASUREMENT_RATE 1000

// Rate for GPS message updates sent by the GPS chip (default: 1, send message for every measurement done)
// Message rate is defined as the number of measurements between messages.
// For example:
// * Rate of 1 will lead to updates for every measurement (e.g. every second if measurement rate is set to 1000 ms)
// * Rate of 5 will lead to updates for every 5th measurement (e.g. every 5 seconds if measurement rate is set to 1000 ms)
#define GPS_POSITION_MESSAGE_RATE 1
#define GPS_TIME_MESSAGE_RATE 1

#if (PULSE_COUNTER_ENABLE) && ((GPS_NMEA_OUTPUT_VIA_SERIAL_PORT_ENABLE) || (RADIO_SI5351_ENABLE) || (SENSOR_BMP280_ENABLE) || (SENSOR_BME690_ENABLE))
#error Pulse counter cannot be enabled simultaneously with GPS NMEA output or I2C bus sensors.
#endif

/* Debug settings */

// Enable semihosting to receive debug logs during development
// See the README for details on how to set up debugging and debug logs with GDB
// NOTE: Semihosting has to be disabled when the radiosonde is not connected to an STM32 programmer dongle, otherwise the firmware will not run.
// #define SEMIHOSTING_ENABLE
// #define LOGGING_ENABLE
// GPS logging will affect timing during transmissions -- do not expect to decode Horus or APRS packets if enabled
// #define GPS_LOGGING_ENABLE
// Radio logging -- enable additional logging messages related to the transmissions 
// #define RADIO_LOGGING_ENABLE
// Transmit the button ADC value (useful for RS41s when debugging power button performance)
// #define DEBUG_TX_BUTTON_ADC

// NOTE: These options may be selected as define flags in the compiler! See the README for more info. Use these to keep your IDE happy when developing. 
// Define radiosonde type. Remove the "//" comment to select either RS41 or DFM17.
// #define RS41
// #define DFM17
// #define RS41_RSM4x4 // Uncomment for RS41 RSM4x4/4x5 PCBs (newer, STM32L412-series)

#if !defined(RS41) && !defined(DFM17)
#error "No hardware type specified. Please define RS41 or DFM17."
#endif
#if defined(RS41) && defined(DFM17)
#error "Please define either RS41 or DFM17."
#endif


#include "config_internal.h"

#endif // RS41NG_USE_GENERATED_CONFIG

#endif // __CONFIG_H
