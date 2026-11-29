#include <string.h>

#include "landed_logic.h"

static bool landed_has_3d_fix(const gps_data *gps)
{
    return gps->fix_ok && gps->fix == GPS_FIX_3D;
}

static bool landed_velocity_stationary(const landed_detector_config *config, const gps_data *gps)
{
    int32_t climb = gps->climb_cm_per_second;
    if (climb < 0) {
        climb = -climb;
    }
    return ((uint32_t) climb < config->climb_threshold_cm_s)
           && (gps->ground_speed_cm_per_second < config->speed_threshold_cm_s);
}

static int32_t landed_arm_altitude(const landed_detector *detector)
{
    if (detector->config->arm_relative_m > 0) {
        return detector->pad_altitude_m + detector->config->arm_relative_m;
    }
    return detector->config->arm_altitude_m;
}

void landed_detector_init(landed_detector *detector, const landed_detector_config *config)
{
    memset(detector, 0, sizeof(*detector));
    detector->config = config;
    detector->phase = LANDED_PHASE_INACTIVE;
}

void landed_detector_rearm(landed_detector *detector)
{
    detector->phase = LANDED_PHASE_ARMED;
    detector->descended = false;
    detector->stationary_counter = 0;
    detector->alt_window_valid = false;
    detector->max_altitude_m = INT32_MIN;
    detector->max_altitude_time = detector->seconds;
}

static landed_detector_event landed_confirm(landed_detector *detector, landed_detector_event event)
{
    detector->phase = LANDED_PHASE_LANDED;
    return event;
}

// Altitude-stable method: the altitude stays within the window for the configured time
static bool landed_altitude_stable(landed_detector *detector, const gps_data *gps, int32_t altitude_m)
{
    const landed_detector_config *config = detector->config;
    if (!landed_has_3d_fix(gps)) {
        detector->alt_window_valid = false;
        return false;
    }
    int32_t delta = altitude_m - detector->alt_window_reference_m;
    if (delta < 0) {
        delta = -delta;
    }
    if (!detector->alt_window_valid || (uint32_t) delta > config->alt_window_m) {
        detector->alt_window_valid = true;
        detector->alt_window_reference_m = altitude_m;
        detector->alt_window_start = detector->seconds;
        return false;
    }
    return detector->seconds - detector->alt_window_start >= config->alt_stable_seconds;
}

landed_detector_event landed_detector_update(landed_detector *detector, const gps_data *gps)
{
    const landed_detector_config *config = detector->config;
    int32_t altitude_m = gps->altitude_mm / 1000;
    bool has_fix = GPS_HAS_FIX(*gps);

    detector->seconds++;

    if (has_fix) {
        detector->has_last_fix = true;
        detector->last_latitude_degrees_10000000 = gps->latitude_degrees_10000000;
        detector->last_longitude_degrees_10000000 = gps->longitude_degrees_10000000;
    }

    switch (detector->phase) {
        case LANDED_PHASE_INACTIVE:
            if (config->test_seconds > 0 && detector->seconds >= config->test_seconds) {
                detector->phase = LANDED_PHASE_STABILIZING;
                detector->descended = true;
                detector->stationary_counter = 1;
                return LANDED_EVENT_NONE;
            }
            if (config->arm_relative_m > 0 && !detector->pad_altitude_valid) {
                if (!landed_has_3d_fix(gps)) {
                    return LANDED_EVENT_NONE;
                }
                detector->pad_altitude_valid = true;
                detector->pad_altitude_m = altitude_m;
            }
            if (has_fix && altitude_m > landed_arm_altitude(detector)) {
                landed_detector_rearm(detector);
                detector->max_altitude_m = altitude_m;
                return LANDED_EVENT_ARMED;
            }
            return LANDED_EVENT_NONE;

        case LANDED_PHASE_ARMED:
        case LANDED_PHASE_STABILIZING:
            break;

        case LANDED_PHASE_LANDED:
        default:
            return LANDED_EVENT_NONE;
    }

    // Track the apogee
    if (has_fix && altitude_m > detector->max_altitude_m) {
        detector->max_altitude_m = altitude_m;
        detector->max_altitude_time = detector->seconds;
    }

    if ((config->method & LANDED_DETECT_ALTITUDE_STABLE) && landed_altitude_stable(detector, gps, altitude_m)) {
        return landed_confirm(detector, LANDED_EVENT_LANDED_ALTITUDE_STABLE);
    }

    if (config->method & LANDED_DETECT_VELOCITY) {
        if (detector->phase == LANDED_PHASE_ARMED) {
            if (has_fix) {
                detector->descended = altitude_m < landed_arm_altitude(detector);
                if (detector->descended && landed_velocity_stationary(config, gps)) {
                    detector->phase = LANDED_PHASE_STABILIZING;
                    detector->stationary_counter = 1;
                }
            }
        } else {
            bool still = config->test_seconds > 0 || (has_fix && landed_velocity_stationary(config, gps));
            if (!still) {
                detector->phase = LANDED_PHASE_ARMED;
                detector->stationary_counter = 0;
            } else {
                detector->stationary_counter++;
                if (detector->stationary_counter >= config->stationary_seconds) {
                    return landed_confirm(detector, LANDED_EVENT_LANDED_VELOCITY);
                }
            }
        }
    }

    if (config->apogee_timeout_seconds > 0
        && detector->seconds - detector->max_altitude_time >= config->apogee_timeout_seconds) {
        return landed_confirm(detector, LANDED_EVENT_LANDED_APOGEE_TIMEOUT);
    }

    return LANDED_EVENT_NONE;
}

uint8_t landed_stage_index(const landed_stage *stages, uint8_t stage_count, uint32_t elapsed_seconds)
{
    uint8_t index = 0;
    uint32_t stage_end = 0;
    for (uint8_t i = 0; i < stage_count && stages[i].interval_seconds > 0; i++) {
        index = i;
        if (stages[i].duration_seconds == 0) {
            break;
        }
        stage_end += stages[i].duration_seconds;
        if (elapsed_seconds < stage_end) {
            break;
        }
        // Past this stage: move on if a next stage exists, otherwise the last stage lasts forever
    }
    return index;
}
