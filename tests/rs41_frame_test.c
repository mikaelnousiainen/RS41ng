#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>

#include "codecs/rs41/rs41_frame.h"
#include "codecs/rs41/rs41_geo.h"
#include "codecs/rs41/rs41_calib.h"
#include "codecs/rs41/rs41_encoder.h"

// Independent GF(2^8) multiplication (polynomial 0x11D) without lookup tables
static uint8_t gf_multiply_slow(uint8_t a, uint8_t b)
{
    uint16_t result = 0;
    uint16_t aa = a;
    while (b) {
        if (b & 1) {
            result ^= aa;
        }
        aa <<= 1;
        if (aa & 0x100) {
            aa ^= 0x11D;
        }
        b >>= 1;
    }
    return (uint8_t) result;
}

// Evaluates codeword (data followed by parity, highest degree first) at alpha^root
static uint8_t codeword_syndrome(const uint8_t *data, size_t length, const uint8_t *parity, uint8_t root)
{
    uint8_t x = 1;
    for (uint8_t i = 0; i < root; i++) {
        x = gf_multiply_slow(x, 2);
    }
    uint8_t sum = 0;
    for (size_t i = 0; i < length; i++) {
        sum = gf_multiply_slow(sum, x) ^ data[i];
    }
    for (size_t i = 0; i < RS41_RS_PARITY_LENGTH; i++) {
        sum = gf_multiply_slow(sum, x) ^ parity[i];
    }
    return sum;
}

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t) (p[0] | (p[1] << 8));
}

static int32_t get_i32(const uint8_t *p)
{
    return (int32_t) ((uint32_t) p[0] | ((uint32_t) p[1] << 8) | ((uint32_t) p[2] << 16) | ((uint32_t) p[3] << 24));
}

static void ecef_to_geodetic(double x, double y, double z, double *lat, double *lon, double *alt)
{
    const double a = 6378137.0;
    const double f = 1.0 / 298.257223563;
    const double e2 = f * (2.0 - f);
    double p = sqrt(x * x + y * y);
    double phi = atan2(z, p * (1.0 - e2));
    double n = a;
    for (int i = 0; i < 10; i++) {
        n = a / sqrt(1.0 - e2 * sin(phi) * sin(phi));
        phi = atan2(z + e2 * n * sin(phi), p);
    }
    *lat = phi * 180.0 / M_PI;
    *lon = atan2(y, x) * 180.0 / M_PI;
    *alt = p / cos(phi) - n;
}

// Undoes whitening as a receiver does: bit reversal, then XOR with the mask
static void dewhiten(const uint8_t *onair_frame, uint8_t *plain)
{
    uint8_t zeros[RS41_FRAME_LENGTH];
    memset(zeros, 0, sizeof(zeros));
    // Whitening zeros yields the reversed mask; reversing it again gives the mask itself
    rs41_frame_whiten(zeros, RS41_FRAME_LENGTH);
    for (int i = 0; i < RS41_FRAME_LENGTH; i++) {
        plain[i] = rs41_reverse_bits(onair_frame[i]) ^ rs41_reverse_bits(zeros[i]);
    }
}

static void check_block(const uint8_t *plain, uint16_t offset, uint8_t id, uint8_t length)
{
    assert(plain[offset] == id);
    assert(plain[offset + 1] == length);
    assert(get_u16(plain + offset + 2 + length) == rs41_crc16(plain + offset + 2, length));
}

static void test_crc(void)
{
    // CRC-16/CCITT-FALSE check value
    const char *check = "123456789";
    assert(rs41_crc16((const uint8_t *) check, strlen(check)) == 0x29B1);
    assert(rs41_crc16(NULL, 0) == 0xFFFF);
    printf("crc ok\n");
}

static void test_reed_solomon(void)
{
    uint8_t data[RS41_RS_STREAM_DATA_LENGTH];
    uint8_t parity[RS41_RS_PARITY_LENGTH];
    srand(41);
    for (int round = 0; round < 20; round++) {
        for (size_t i = 0; i < sizeof(data); i++) {
            data[i] = (uint8_t) rand();
        }
        rs41_rs_encode(data, sizeof(data), parity);
        for (uint8_t root = 0; root < RS41_RS_PARITY_LENGTH; root++) {
            assert(codeword_syndrome(data, sizeof(data), parity, root) == 0);
        }
        // A single corrupted byte must give a non-zero syndrome
        data[round] ^= 0x5A;
        assert(codeword_syndrome(data, sizeof(data), parity, 0) != 0);
    }
    printf("reed-solomon ok\n");
}

static void test_reverse_bits(void)
{
    assert(rs41_reverse_bits(0x01) == 0x80);
    assert(rs41_reverse_bits(0x86) == 0x61);
    for (int v = 0; v < 256; v++) {
        assert(rs41_reverse_bits(rs41_reverse_bits((uint8_t) v)) == v);
    }
    printf("reverse bits ok\n");
}

static void test_calib(void)
{
    uint8_t row[RS41_SUBFRAME_LENGTH];
    rs41_calib_config config = {.frequency_khz = 403010, .firmware_version = 0x5000, .sonde_type = "RS41-SG"};

    // Decoder formula: 400000 + 40 * row[3] + ((row[2] & 0xC0) * 10) / 64
    rs41_calib_row(&config, 0, row);
    assert(400000 + 40 * row[3] + ((row[2] & 0xC0) * 10) / 64 == 403010);

    config.frequency_khz = 434475;
    rs41_calib_row(&config, 0, row);
    assert(row[2] == 0 && row[3] == 0);

    rs41_calib_row(&config, 0x21, row);
    assert(memcmp(row + 8, "RS41-SG", 7) == 0);

    rs41_calib_row(&config, 0x02, row);
    assert(row[7] == 0xFF && row[8] == 0xFF && row[11] == 0x00);

    rs41_calib_row(&config, 0x32, row);
    assert(row[0] == 0xFF && row[1] == 0xFF);
    printf("calibration rows ok\n");
}

static void test_velocity(void)
{
    int16_t vx, vy, vz;
    // At lat 0, lon 0: east = +Y, north = +Z, up = +X
    rs41_ground_track_to_ecef_velocity(0, 0, 1000, 90, 0, &vx, &vy, &vz);
    assert(vx == 0 && vy == 1000 && vz == 0);
    rs41_ground_track_to_ecef_velocity(0, 0, 1000, 0, -300, &vx, &vy, &vz);
    assert(vx == -300 && vy == 0 && vz == 1000);
    // Mach 1 is clamped to the int16 range
    rs41_ground_track_to_ecef_velocity(0, 0, 40000, 0, 0, &vx, &vy, &vz);
    assert(vz == 32767);
    printf("velocity ok\n");
}

static void test_format_id(void)
{
    char id[RS41_ID_LENGTH];
    rs41_format_id(id, "on4abc", ' ');
    assert(memcmp(id, "ON4ABC  ", 8) == 0);
    rs41_format_id(id, "ROCKET0123", ' ');
    assert(memcmp(id, "ROCKET01", 8) == 0);
    rs41_format_id(id, "R-1", '\0');
    assert(memcmp(id, "R-1\0\0\0\0\0", 8) == 0);
    assert(rs41_id_is_valid("ROCKET01", false));
    assert(rs41_id_is_valid("ON4ABC-1", true));
    assert(!rs41_id_is_valid("", false));
    assert(!rs41_id_is_valid("ROCKET012", false));
    assert(!rs41_id_is_valid("ON4 ABC", false));
    assert(rs41_id_is_valid("4FSKTEST", false));
    assert(!rs41_id_is_valid("4FSKTEST", true));
    assert(rs41_id_looks_like_vaisala_serial("T1234567"));
    assert(!rs41_id_looks_like_vaisala_serial("ROCKET01"));
    assert(!rs41_id_looks_like_vaisala_serial("T123456"));
    printf("format id ok\n");
}

static void make_input(rs41_encoder_input *input)
{
    memset(input, 0, sizeof(*input));
    input->frame_number = 1234;
    rs41_format_id(input->id, "ROCKET01", ' ');
    input->battery_voltage_millivolts = 2960;
    input->pcb_temperature_celsius = 21;
    input->tx_power = 3;
    input->has_position = true;
    input->latitude_degrees_10000000 = 508503000;
    input->longitude_degrees_10000000 = 43517000;
    input->altitude_mm = 1523400;
    input->ground_speed_cm_per_second = 1250;
    input->heading_degrees_100000 = 4500000;
    input->climb_cm_per_second = -850;
    input->satellite_count = 9;
    input->pdop_100 = 145;
    input->gps_week = 2447;
    input->gps_time_of_week_millis = 123456000;
    input->in_flight = true;
}

static const rs41_calib_config test_calib_config = {
        .frequency_khz = 434475,
        .firmware_version = 0x5000,
        .sonde_type = "RS41-SG",
};

static void test_encoder(void)
{
    uint8_t buffer[RS41_ONAIR_LENGTH];
    uint8_t plain[RS41_FRAME_LENGTH];
    rs41_encoder_input input;
    make_input(&input);

    assert(rs41_encode(buffer, &input, &test_calib_config) == RS41_ONAIR_LENGTH);
    for (int i = 0; i < RS41_PREAMBLE_LENGTH; i++) {
        assert(buffer[i] == 0x55);
    }

    dewhiten(buffer + RS41_PREAMBLE_LENGTH, plain);

    const uint8_t header[8] = {0x86, 0x35, 0xF4, 0x40, 0x93, 0xDF, 0x1A, 0x60};
    assert(memcmp(plain, header, 8) == 0);
    assert(plain[0x038] == RS41_FRAME_TYPE_STANDARD);

    check_block(plain, RS41_BLOCK_STATUS_OFFSET, RS41_BLOCK_STATUS_ID, RS41_BLOCK_STATUS_LENGTH);
    check_block(plain, RS41_BLOCK_MEAS_OFFSET, RS41_BLOCK_MEAS_ID, RS41_BLOCK_MEAS_LENGTH);
    check_block(plain, RS41_BLOCK_GPSINFO_OFFSET, RS41_BLOCK_GPSINFO_ID, RS41_BLOCK_GPSINFO_LENGTH);
    check_block(plain, RS41_BLOCK_GPSRAW_OFFSET, RS41_BLOCK_GPSRAW_ID, RS41_BLOCK_GPSRAW_LENGTH);
    check_block(plain, RS41_BLOCK_GPSPOS_OFFSET, RS41_BLOCK_GPSPOS_ID, RS41_BLOCK_GPSPOS_LENGTH);
    check_block(plain, RS41_BLOCK_EMPTY_OFFSET, RS41_BLOCK_EMPTY_ID, RS41_BLOCK_EMPTY_LENGTH);
    // The blocks fill the frame exactly
    assert(RS41_BLOCK_EMPTY_OFFSET + 2 + RS41_BLOCK_EMPTY_LENGTH + 2 == RS41_FRAME_LENGTH);

    // STATUS fields at the offsets receivers read
    assert(get_u16(plain + 0x03B) == 1234);
    assert(memcmp(plain + 0x03D, "ROCKET01", 8) == 0);
    assert(get_u16(plain + 0x045) == 30);
    assert(plain[0x052] == 1234 % 51);

    // GPSINFO time
    assert(get_u16(plain + 0x095) == 2447);
    assert((uint32_t) get_i32(plain + 0x097) == 123456000);

    // GPSPOS round trip, within 0.5 m
    double lat, lon, alt;
    ecef_to_geodetic(get_i32(plain + 0x114) / 100.0, get_i32(plain + 0x118) / 100.0, get_i32(plain + 0x11C) / 100.0,
            &lat, &lon, &alt);
    printf("decoded position %.7f %.7f %.2f\n", lat, lon, alt);
    assert(fabs(lat - 50.8503) * 111000.0 < 0.5);
    assert(fabs(lon - 4.3517) * 111000.0 * cos(lat * M_PI / 180.0) < 0.5);
    assert(fabs(alt - 1523.4) < 0.5);
    assert(plain[0x126] == 9);
    assert(plain[0x128] == 14);

    // Parity: each interleaved codeword must have zero syndromes
    for (int stream = 0; stream < 2; stream++) {
        uint8_t data[RS41_RS_STREAM_DATA_LENGTH];
        uint8_t parity[RS41_RS_PARITY_LENGTH];
        for (int i = 0; i < RS41_RS_STREAM_DATA_LENGTH; i++) {
            data[i] = plain[0x13E + stream - 2 * i];
        }
        for (int i = 0; i < RS41_RS_PARITY_LENGTH; i++) {
            parity[i] = plain[0x008 + stream * RS41_RS_PARITY_LENGTH + RS41_RS_PARITY_LENGTH - 1 - i];
        }
        for (uint8_t root = 0; root < RS41_RS_PARITY_LENGTH; root++) {
            assert(codeword_syndrome(data, sizeof(data), parity, root) == 0);
        }
    }

    // Without a position the position fields are zero but the satellite count is kept
    input.has_position = false;
    input.satellite_count = 2;
    rs41_encode(buffer, &input, &test_calib_config);
    dewhiten(buffer + RS41_PREAMBLE_LENGTH, plain);
    assert(get_i32(plain + 0x114) == 0 && get_i32(plain + 0x118) == 0 && get_i32(plain + 0x11C) == 0);
    assert(plain[0x126] == 2);

    printf("encoder ok\n");
}

// Writes a sequence of on-air frames to a file for end-to-end decoding with an external RS41 decoder
static int dump_frames(const char *path, int count)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        return 1;
    }
    rs41_encoder_input input;
    uint8_t buffer[RS41_ONAIR_LENGTH];
    make_input(&input);
    for (int i = 0; i < count; i++) {
        rs41_encode(buffer, &input, &test_calib_config);
        fwrite(buffer, 1, sizeof(buffer), file);
        input.frame_number++;
        input.gps_time_of_week_millis += 1000;
        input.altitude_mm -= 8500;
    }
    fclose(file);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 4 && strcmp(argv[1], "--dump") == 0) {
        return dump_frames(argv[2], atoi(argv[3]));
    }

    test_crc();
    test_reed_solomon();
    test_reverse_bits();
    test_calib();
    test_velocity();
    test_format_id();
    test_encoder();

    printf("All rs41_frame_test assertions passed\n");

    return 0;
}
