#ifndef __RS41_GEO_H
#define __RS41_GEO_H

#include <stdint.h>

/** WGS-84 geodetic position to Earth-centred, Earth-fixed coordinates in metres. */
void rs41_geodetic_to_ecef(double latitude_degrees, double longitude_degrees, double altitude_meters,
        double *x_meters, double *y_meters, double *z_meters);

/** Rotates a local east/north/up velocity into the ECEF frame at the given position. */
void rs41_enu_to_ecef_velocity(double latitude_degrees, double longitude_degrees,
        double east, double north, double up,
        double *vx, double *vy, double *vz);

/**
 * Converts a GPS ground track (speed over ground, heading, climb rate) into ECEF velocity.
 * Heading is in degrees clockwise from north. Inputs and outputs in cm/s.
 */
void rs41_ground_track_to_ecef_velocity(double latitude_degrees, double longitude_degrees,
        double ground_speed_cm_per_second, double heading_degrees, double climb_cm_per_second,
        int16_t *vx, int16_t *vy, int16_t *vz);

#endif
