#ifndef __RS41_CALIB_H
#define __RS41_CALIB_H

#include <stdint.h>

#include "rs41_frame.h"

/*
 * Synthetic RS41 configuration / calibration data.
 *
 * A real RS41 sends 51 subframes of 16 bytes, one per frame, in the STATUS block.
 * Receivers collect them for the sensor calibration and for informational fields.
 * This tracker has no factory calibration, so the rows are generated: only the
 * fields with a known meaning are filled in, everything else is zero.
 */

typedef struct _rs41_calib_config {
    // Frequency in kHz. The field can only represent 400.000 to 410.200 MHz;
    // values outside that range are sent as zero.
    uint32_t frequency_khz;
    uint16_t firmware_version;
    // Sonde type string, up to 8 characters, e.g. "RS41-SG"
    const char *sonde_type;
} rs41_calib_config;

#define RS41_CALIB_FREQUENCY_MIN_KHZ 400000
#define RS41_CALIB_FREQUENCY_MAX_KHZ 410200

/** Fills one 16-byte subframe row (index 0..50). */
void rs41_calib_row(const rs41_calib_config *config, uint8_t index, uint8_t row[RS41_SUBFRAME_LENGTH]);

#endif
