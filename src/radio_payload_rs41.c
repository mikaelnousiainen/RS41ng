#include <stdint.h>
#include <string.h>

#include "config.h"
#include "telemetry.h"
#include "payload.h"
#include "log.h"
#include "radio_payload_rs41.h"
#include "codecs/rs41/rs41_encoder.h"

#if RADIO_TX_RS41

// Climb rate above which the tracker reports itself as in flight
#define RS41_IN_FLIGHT_CLIMB_THRESHOLD_CM_S 200

static uint16_t rs41_frame_number = 0;
static bool rs41_in_flight = false;

// Last valid position, sent again while the GPS has no fix
static bool rs41_has_last_position = false;
static int32_t rs41_last_latitude_degrees_10000000;
static int32_t rs41_last_longitude_degrees_10000000;
static int32_t rs41_last_altitude_mm;

static const rs41_calib_config rs41_calib = {
        .frequency_khz = RADIO_TX_FREQUENCY_RS41 / 1000,
        .firmware_version = RS41_CALIB_FIRMWARE_VERSION,
        .sonde_type = "RS41-SG",
};

uint16_t radio_rs41_encode(uint8_t *payload, uint16_t length, telemetry_data *telemetry_data, char *message)
{
    (void) message;

    if (length < RS41_ONAIR_LENGTH) {
        return 0;
    }

    // Refuse to transmit with an invalid ID (for the HAM profile: a missing call sign),
    // and the call sign used for the CW identification
    if (!rs41_id_is_valid(RS41_ID, RS41_BAND_PROFILE == RS41_BAND_HAM)
        || (RS41_BAND_PROFILE == RS41_BAND_HAM && !rs41_id_is_valid(CALLSIGN, true))) {
        log_error("RS41: invalid RS41_ID, not transmitting\n");
        set_error_code(ERROR_RS41_INVALID_ID);
        return 0;
    }

    gps_data *gps = &telemetry_data->gps;
    rs41_encoder_input input;
    memset(&input, 0, sizeof(input));

    input.frame_number = rs41_frame_number++;
    rs41_format_id(input.id, RS41_ID, RS41_ID_PADDING);

    input.battery_voltage_millivolts = telemetry_data->battery_voltage_millivolts;
    input.pcb_temperature_celsius = (int8_t) (telemetry_data->internal_temperature_celsius_100 / 100);
    input.tx_power = RS41_TX_POWER;

    input.satellite_count = gps->satellites_visible;
    input.pdop_100 = gps->position_dilution_of_precision;
    input.gps_week = gps->week > 0 ? (uint16_t) gps->week : 0;
    input.gps_time_of_week_millis = gps->time_of_week_millis;

    if (GPS_HAS_FIX(*gps)) {
        input.has_position = true;
        input.latitude_degrees_10000000 = gps->latitude_degrees_10000000;
        input.longitude_degrees_10000000 = gps->longitude_degrees_10000000;
        input.altitude_mm = gps->altitude_mm;
        input.ground_speed_cm_per_second = gps->ground_speed_cm_per_second;
        input.heading_degrees_100000 = gps->heading_degrees_100000;
        input.climb_cm_per_second = gps->climb_cm_per_second;

        rs41_has_last_position = true;
        rs41_last_latitude_degrees_10000000 = gps->latitude_degrees_10000000;
        rs41_last_longitude_degrees_10000000 = gps->longitude_degrees_10000000;
        rs41_last_altitude_mm = gps->altitude_mm;

        int32_t climb = gps->climb_cm_per_second;
        if (climb > RS41_IN_FLIGHT_CLIMB_THRESHOLD_CM_S || climb < -RS41_IN_FLIGHT_CLIMB_THRESHOLD_CM_S) {
            rs41_in_flight = true;
        }
    } else if (rs41_has_last_position) {
        // Keep the last known position so receivers keep showing it; the velocity is unknown
        input.has_position = true;
        input.latitude_degrees_10000000 = rs41_last_latitude_degrees_10000000;
        input.longitude_degrees_10000000 = rs41_last_longitude_degrees_10000000;
        input.altitude_mm = rs41_last_altitude_mm;
    }

    // Before the first fix there is no position to send: report 0 satellites with the zero
    // position, otherwise receivers (e.g. MySondyGo) show the tracker at 0 N 0 E
    if (!input.has_position) {
        input.satellite_count = 0;
    }

    input.in_flight = rs41_in_flight;

    return rs41_encode(payload, &input, &rs41_calib);
}

payload_encoder radio_rs41_payload_encoder = {
        .encode = radio_rs41_encode,
};

#endif
