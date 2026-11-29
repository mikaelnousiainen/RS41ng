#include <string.h>

#include "rs41_encoder.h"
#include "rs41_geo.h"

bool rs41_id_is_valid(const char *id, bool require_callsign)
{
    size_t length = strlen(id);
    if (length == 0 || length > RS41_ID_LENGTH) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        char c = id[i];
        bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        if (!ok) {
            return false;
        }
    }
    if (require_callsign && strcmp(id, "4FSKTEST") == 0) {
        return false;
    }
    return true;
}

bool rs41_id_looks_like_vaisala_serial(const char *id)
{
    if (strlen(id) != RS41_ID_LENGTH) {
        return false;
    }
    char first = id[0];
    if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z'))) {
        return false;
    }
    for (size_t i = 1; i < RS41_ID_LENGTH; i++) {
        if (id[i] < '0' || id[i] > '9') {
            return false;
        }
    }
    return true;
}

void rs41_format_id(char out[RS41_ID_LENGTH], const char *id, char padding)
{
    size_t i = 0;
    for (; i < RS41_ID_LENGTH && id[i] != '\0'; i++) {
        char c = id[i];
        out[i] = (c >= 'a' && c <= 'z') ? (char) (c - 'a' + 'A') : c;
    }
    for (; i < RS41_ID_LENGTH; i++) {
        out[i] = padding;
    }
}

static void rs41_encode_gpspos(rs41_gpspos *gpspos, const rs41_encoder_input *input)
{
    memset(gpspos, 0, sizeof(*gpspos));
    gpspos->satellite_count = input->satellite_count;

    uint32_t pdop_10 = input->pdop_100 / 10;
    gpspos->pdop_10 = (uint8_t) (pdop_10 > 255 ? 255 : pdop_10);

    if (!input->has_position) {
        return;
    }

    double latitude = input->latitude_degrees_10000000 / 10000000.0;
    double longitude = input->longitude_degrees_10000000 / 10000000.0;
    double altitude = input->altitude_mm / 1000.0;
    double x, y, z;

    rs41_geodetic_to_ecef(latitude, longitude, altitude, &x, &y, &z);
    gpspos->ecef_x_cm = (int32_t) (x * 100.0 + (x >= 0 ? 0.5 : -0.5));
    gpspos->ecef_y_cm = (int32_t) (y * 100.0 + (y >= 0 ? 0.5 : -0.5));
    gpspos->ecef_z_cm = (int32_t) (z * 100.0 + (z >= 0 ? 0.5 : -0.5));

    rs41_ground_track_to_ecef_velocity(latitude, longitude,
            (double) input->ground_speed_cm_per_second,
            input->heading_degrees_100000 / 100000.0,
            (double) input->climb_cm_per_second,
            &gpspos->ecef_vx_cm_per_second, &gpspos->ecef_vy_cm_per_second, &gpspos->ecef_vz_cm_per_second);

    // Speed accuracy is not reported by the GPS drivers: send a nominal 0.5 m/s
    gpspos->speed_accuracy_decimeters_per_second = 5;
}

uint16_t rs41_encode(uint8_t *buffer, const rs41_encoder_input *input, const rs41_calib_config *calib)
{
    uint8_t *frame = buffer + RS41_PREAMBLE_LENGTH;
    rs41_frame_init(frame);

    // The blocks are written one at a time from small structures to keep stack usage low
    {
        rs41_status status;
        memset(&status, 0, sizeof(status));
        status.frame_number = input->frame_number;
        memcpy(status.id, input->id, RS41_ID_LENGTH);
        uint16_t decivolts = (uint16_t) ((input->battery_voltage_millivolts + 50) / 100);
        status.battery_voltage_decivolts = decivolts;
        status.flight_status = 0;
        if (input->in_flight) {
            status.flight_status |= RS41_FLIGHT_STATUS_IN_FLIGHT;
            if (input->has_position && input->climb_cm_per_second < 0) {
                status.flight_status |= RS41_FLIGHT_STATUS_DESCENDING;
            }
        }
        status.pcb_temperature_celsius = input->pcb_temperature_celsius;
        status.tx_power = input->tx_power;
        status.subframe_index = (uint8_t) (input->frame_number % RS41_SUBFRAME_COUNT);
        rs41_calib_row(calib, status.subframe_index, status.subframe);
        rs41_frame_write_status(frame, &status);
    }

    {
        rs41_meas meas;
        memset(&meas, 0, sizeof(meas));
        rs41_frame_write_meas(frame, &meas);
    }

    {
        rs41_gpsinfo gpsinfo;
        memset(&gpsinfo, 0, sizeof(gpsinfo));
        gpsinfo.week = input->gps_week;
        gpsinfo.time_of_week_millis = input->gps_time_of_week_millis;
        rs41_frame_write_gpsinfo(frame, &gpsinfo);
    }

    rs41_frame_write_gpsraw_empty(frame);

    {
        rs41_gpspos gpspos;
        rs41_encode_gpspos(&gpspos, input);
        rs41_frame_write_gpspos(frame, &gpspos);
    }

    rs41_frame_write_empty(frame);

    return rs41_frame_finalize(buffer);
}
