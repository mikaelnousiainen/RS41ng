#ifndef __RS41_FRAME_H
#define __RS41_FRAME_H

/*
 * Vaisala RS41 telemetry frame encoder (standard 320-byte frame, type 0x0F).
 *
 * The frame layout follows the publicly documented RS41 format as decoded by
 * open-source receivers (rs1729 rs41mod, radiosonde_auto_rx, rdzTTGOsonde):
 *
 *   0x000  8 B  header 86 35 F4 40 93 DF 1A 60
 *   0x008 48 B  Reed-Solomon parity, 2 interleaved RS(255,231) codewords
 *   0x038  1 B  frame type (0x0F = standard frame)
 *   0x039       blocks: [id][length][payload][CRC16 little-endian]
 *
 * On air the frame is whitened, bit-reversed per byte (the RS41 sends each byte
 * LSB first while the radio FIFO shifts MSB first) and preceded by a preamble of
 * 40 bytes of 0x55: 360 bytes in total, 0.6 s at 4800 baud.
 *
 * Pure C99 without hardware dependencies, so it also builds in the native tests.
 */

#include <stddef.h>
#include <stdint.h>

#define RS41_FRAME_LENGTH 320
#define RS41_PREAMBLE_LENGTH 40
#define RS41_ONAIR_LENGTH (RS41_PREAMBLE_LENGTH + RS41_FRAME_LENGTH)

#define RS41_RS_PARITY_LENGTH 24
#define RS41_RS_STREAM_DATA_LENGTH 132

#define RS41_FRAME_TYPE_STANDARD 0x0F

#define RS41_BLOCK_STATUS_ID 0x79
#define RS41_BLOCK_STATUS_OFFSET 0x039
#define RS41_BLOCK_STATUS_LENGTH 40

#define RS41_BLOCK_MEAS_ID 0x7A
#define RS41_BLOCK_MEAS_OFFSET 0x065
#define RS41_BLOCK_MEAS_LENGTH 42

#define RS41_BLOCK_GPSINFO_ID 0x7C
#define RS41_BLOCK_GPSINFO_OFFSET 0x093
#define RS41_BLOCK_GPSINFO_LENGTH 30

#define RS41_BLOCK_GPSRAW_ID 0x7D
#define RS41_BLOCK_GPSRAW_OFFSET 0x0B5
#define RS41_BLOCK_GPSRAW_LENGTH 89

#define RS41_BLOCK_GPSPOS_ID 0x7B
#define RS41_BLOCK_GPSPOS_OFFSET 0x112
#define RS41_BLOCK_GPSPOS_LENGTH 21

#define RS41_BLOCK_EMPTY_ID 0x76
#define RS41_BLOCK_EMPTY_OFFSET 0x12B
#define RS41_BLOCK_EMPTY_LENGTH 17

#define RS41_ID_LENGTH 8
#define RS41_SUBFRAME_LENGTH 16
#define RS41_SUBFRAME_COUNT 51

#define RS41_GPSINFO_SV_COUNT 12

// STATUS flight status bits
#define RS41_FLIGHT_STATUS_IN_FLIGHT 0x01
#define RS41_FLIGHT_STATUS_DESCENDING 0x02

typedef struct _rs41_status {
    uint16_t frame_number;
    char id[RS41_ID_LENGTH];
    uint16_t battery_voltage_decivolts;
    uint8_t flight_status;
    int8_t pcb_temperature_celsius;
    uint16_t humidity_heater_pwm;
    uint8_t tx_power;
    uint8_t subframe_index;
    uint8_t subframe[RS41_SUBFRAME_LENGTH];
} rs41_status;

typedef struct _rs41_meas {
    // 24-bit raw measurement counts: temperature, reference 1, reference 2,
    // humidity, reference 1, reference 2, humidity sensor temperature, reference 1, reference 2,
    // pressure, reference 1, reference 2
    uint32_t counts[12];
    int16_t pressure_sensor_temperature;
} rs41_meas;

typedef struct _rs41_gpsinfo_sv {
    uint8_t sv_id;
    uint8_t quality;
} rs41_gpsinfo_sv;

typedef struct _rs41_gpsinfo {
    uint16_t week;
    uint32_t time_of_week_millis;
    rs41_gpsinfo_sv sv[RS41_GPSINFO_SV_COUNT];
} rs41_gpsinfo;

typedef struct _rs41_gpspos {
    int32_t ecef_x_cm;
    int32_t ecef_y_cm;
    int32_t ecef_z_cm;
    int16_t ecef_vx_cm_per_second;
    int16_t ecef_vy_cm_per_second;
    int16_t ecef_vz_cm_per_second;
    uint8_t satellite_count;
    uint8_t speed_accuracy_decimeters_per_second;
    uint8_t pdop_10;
} rs41_gpspos;

uint16_t rs41_crc16(const uint8_t *data, size_t length);

/**
 * Systematic RS(255,231) encoder, GF(2^8) polynomial 0x11D, first consecutive root 0,
 * primitive element 1. The data is a shortened codeword of at most 231 symbols.
 * parity[0] is the highest-degree parity symbol.
 */
void rs41_rs_encode(const uint8_t *data, size_t length, uint8_t parity[RS41_RS_PARITY_LENGTH]);

uint8_t rs41_reverse_bits(uint8_t value);

/** Clears the frame and writes the header and the frame type. */
void rs41_frame_init(uint8_t *frame);

void rs41_frame_write_block(uint8_t *frame, uint16_t offset, uint8_t id, const uint8_t *payload, uint8_t length);

void rs41_frame_write_status(uint8_t *frame, const rs41_status *status);
void rs41_frame_write_meas(uint8_t *frame, const rs41_meas *meas);
void rs41_frame_write_gpsinfo(uint8_t *frame, const rs41_gpsinfo *gpsinfo);
/** Writes GPSRAW with an all-zero payload (no raw measurements). */
void rs41_frame_write_gpsraw_empty(uint8_t *frame);
void rs41_frame_write_gpspos(uint8_t *frame, const rs41_gpspos *gpspos);
void rs41_frame_write_empty(uint8_t *frame);

/** Computes the Reed-Solomon parity over 0x038..0x13F and stores it at 0x008..0x037. */
void rs41_frame_write_parity(uint8_t *frame);

/** Whitens and bit-reverses the frame in place, producing the bytes for an MSB-first radio FIFO. */
void rs41_frame_whiten(uint8_t *frame, size_t length);

/**
 * Builds the on-air buffer in place: the caller has written the blocks into
 * buffer + RS41_PREAMBLE_LENGTH (after rs41_frame_init on that location).
 * Adds parity, whitening and the preamble. Returns RS41_ONAIR_LENGTH.
 */
uint16_t rs41_frame_finalize(uint8_t *buffer);

#endif
