#include <string.h>

#include "rs41_calib.h"

// Row offsets as used by open-source RS41 decoders
#define RS41_CALIB_ROW_FREQUENCY 0x00
#define RS41_CALIB_ROW_FIRMWARE 0x01
#define RS41_CALIB_ROW_KILL_TIMER 0x02
#define RS41_CALIB_ROW_SONDE_TYPE 0x21
#define RS41_CALIB_ROW_BURST_TIMER 0x31
#define RS41_CALIB_ROW_COUNTDOWN 0x32

void rs41_calib_row(const rs41_calib_config *config, uint8_t index, uint8_t row[RS41_SUBFRAME_LENGTH])
{
    memset(row, 0, RS41_SUBFRAME_LENGTH);

    switch (index) {
        case RS41_CALIB_ROW_FREQUENCY:
            if (config->frequency_khz >= RS41_CALIB_FREQUENCY_MIN_KHZ &&
                config->frequency_khz <= RS41_CALIB_FREQUENCY_MAX_KHZ) {
                // 400 MHz + byte 3 * 40 kHz + (bits 7..6 of byte 2) * 10 kHz
                uint32_t offset_khz = config->frequency_khz - RS41_CALIB_FREQUENCY_MIN_KHZ;
                row[3] = (uint8_t) (offset_khz / 40);
                row[2] = (uint8_t) (((offset_khz % 40) / 10) << 6);
            }
            break;
        case RS41_CALIB_ROW_FIRMWARE:
            row[5] = (uint8_t) config->firmware_version;
            row[6] = (uint8_t) (config->firmware_version >> 8);
            break;
        case RS41_CALIB_ROW_KILL_TIMER:
            // Kill timer disabled (0xFFFF), burst kill off
            row[7] = 0xFF;
            row[8] = 0xFF;
            row[11] = 0x00;
            break;
        case RS41_CALIB_ROW_SONDE_TYPE:
            if (config->sonde_type != NULL) {
                size_t length = strlen(config->sonde_type);
                memcpy(row + 8, config->sonde_type, length > 8 ? 8 : length);
            }
            break;
        case RS41_CALIB_ROW_COUNTDOWN:
            // Countdown inactive (0xFFFF)
            row[0] = 0xFF;
            row[1] = 0xFF;
            break;
        default:
            break;
    }
}
