#ifndef __RS41_ENCODER_H
#define __RS41_ENCODER_H

#include <stdbool.h>
#include <stdint.h>

#include "rs41_frame.h"
#include "rs41_calib.h"

/*
 * Builds a complete on-air RS41 frame from plain tracker values.
 * Kept free of RS41ng types so that it can be tested on the host.
 */

typedef struct _rs41_encoder_input {
    uint16_t frame_number;
    char id[RS41_ID_LENGTH + 1];

    uint16_t battery_voltage_millivolts;
    int8_t pcb_temperature_celsius;
    uint8_t tx_power;

    // Position: when has_position is false, the position and velocity are sent as zero
    bool has_position;
    int32_t latitude_degrees_10000000;
    int32_t longitude_degrees_10000000;
    int32_t altitude_mm;
    uint32_t ground_speed_cm_per_second;
    int32_t heading_degrees_100000;
    int32_t climb_cm_per_second;
    uint8_t satellite_count;
    uint16_t pdop_100;

    // GPS time
    uint16_t gps_week;
    uint32_t gps_time_of_week_millis;

    bool in_flight;
} rs41_encoder_input;

/**
 * Writes the 360-byte on-air frame to buffer (buffer must hold RS41_ONAIR_LENGTH bytes).
 * The calibration subframe sent is frame_number modulo 51.
 * Returns the number of bytes written.
 */
uint16_t rs41_encode(uint8_t *buffer, const rs41_encoder_input *input, const rs41_calib_config *calib);

/**
 * Checks an ID: 1 to 8 characters from A-Z, a-z, 0-9 and '-'.
 * With require_callsign set, the RS41ng placeholder call sign "4FSKTEST" is also rejected.
 */
bool rs41_id_is_valid(const char *id, bool require_callsign);

/** Returns true for IDs shaped like a real Vaisala serial (a letter followed by 7 digits). */
bool rs41_id_looks_like_vaisala_serial(const char *id);

/** Copies an ID into the 8-byte field, uppercased, right-padded with the given character. */
void rs41_format_id(char out[RS41_ID_LENGTH], const char *id, char padding);

#endif
