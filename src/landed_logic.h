#ifndef __LANDED_LOGIC_H
#define __LANDED_LOGIC_H

/*
 * Landed mode decision logic without hardware dependencies, so it can be tested on the host:
 * arming, landing detection and the post-landing stage schedule. landed.c drives it once per
 * second and performs the GPS / radio actions.
 */

#include <stdbool.h>
#include <stdint.h>

#include "gps.h"

// Landing detection methods (bit mask)
#define LANDED_DETECT_VELOCITY 0x01
#define LANDED_DETECT_ALTITUDE_STABLE 0x02
#define LANDED_DETECT_BOTH (LANDED_DETECT_VELOCITY | LANDED_DETECT_ALTITUDE_STABLE)

#define LANDED_MAX_STAGES 4

typedef struct _landed_detector_config {
    // Arm when the altitude exceeds this absolute altitude (used when arm_relative_m is 0)
    int32_t arm_altitude_m;
    // When > 0: arm when the altitude exceeds the pad altitude (first 3D fix) plus this many meters
    int32_t arm_relative_m;
    uint8_t method;
    // VELOCITY: speed and |climb| below the thresholds for stationary_seconds, after descending below the arm altitude
    uint32_t climb_threshold_cm_s;
    uint32_t speed_threshold_cm_s;
    uint32_t stationary_seconds;
    // ALTITUDE_STABLE: altitude within +/- alt_window_m for alt_stable_seconds (3D fix)
    uint32_t alt_window_m;
    uint32_t alt_stable_seconds;
    // When > 0: treat as landed this many seconds after the highest altitude, if not detected before
    uint32_t apogee_timeout_seconds;
    // Bench test: when > 0, force the velocity confirmation phase after this many seconds without arming
    uint32_t test_seconds;
} landed_detector_config;

typedef enum _landed_detector_phase {
    LANDED_PHASE_INACTIVE = 0,  // not armed yet
    LANDED_PHASE_ARMED,         // armed, watching for a landing
    LANDED_PHASE_STABILIZING,   // velocity method: counting stationary seconds
    LANDED_PHASE_LANDED,        // landing confirmed
} landed_detector_phase;

typedef enum _landed_detector_event {
    LANDED_EVENT_NONE = 0,
    LANDED_EVENT_ARMED,
    LANDED_EVENT_LANDED_VELOCITY,
    LANDED_EVENT_LANDED_ALTITUDE_STABLE,
    LANDED_EVENT_LANDED_APOGEE_TIMEOUT,
} landed_detector_event;

typedef struct _landed_detector {
    const landed_detector_config *config;
    landed_detector_phase phase;
    uint32_t seconds;               // detector clock, one tick per update

    bool pad_altitude_valid;
    int32_t pad_altitude_m;

    bool descended;                 // below the arm altitude again (velocity method)
    uint32_t stationary_counter;

    bool alt_window_valid;
    int32_t alt_window_reference_m;
    uint32_t alt_window_start;

    int32_t max_altitude_m;
    uint32_t max_altitude_time;

    // Last valid fix, used as the landing position
    bool has_last_fix;
    int32_t last_latitude_degrees_10000000;
    int32_t last_longitude_degrees_10000000;
} landed_detector;

void landed_detector_init(landed_detector *detector, const landed_detector_config *config);

/** Advances the detector by one second with the latest GPS data. */
landed_detector_event landed_detector_update(landed_detector *detector, const gps_data *gps);

/** Returns to the armed phase, e.g. after the tracker left the landing geofence. */
void landed_detector_rearm(landed_detector *detector);

typedef struct _landed_stage {
    uint32_t interval_seconds;  // 0 = stage not used
    uint32_t duration_seconds;  // 0 = forever
} landed_stage;

/**
 * Returns the index of the stage active elapsed_seconds after landing. Stages are used in order
 * up to the first unused one (interval 0); the last used stage, or one with duration 0, lasts forever.
 */
uint8_t landed_stage_index(const landed_stage *stages, uint8_t stage_count, uint32_t elapsed_seconds);

#endif
