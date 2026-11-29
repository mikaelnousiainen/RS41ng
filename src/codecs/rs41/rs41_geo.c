#include <math.h>

#include "rs41_geo.h"

#define RS41_WGS84_SEMI_MAJOR_AXIS 6378137.0
#define RS41_WGS84_FLATTENING (1.0 / 298.257223563)
#define RS41_PI 3.14159265358979323846
#define RS41_DEGREES_TO_RADIANS (RS41_PI / 180.0)

void rs41_geodetic_to_ecef(double latitude_degrees, double longitude_degrees, double altitude_meters,
        double *x_meters, double *y_meters, double *z_meters)
{
    const double e2 = RS41_WGS84_FLATTENING * (2.0 - RS41_WGS84_FLATTENING);
    double lat = latitude_degrees * RS41_DEGREES_TO_RADIANS;
    double lon = longitude_degrees * RS41_DEGREES_TO_RADIANS;
    double sin_lat = sin(lat);
    double cos_lat = cos(lat);

    // Radius of curvature in the prime vertical
    double n = RS41_WGS84_SEMI_MAJOR_AXIS / sqrt(1.0 - e2 * sin_lat * sin_lat);

    *x_meters = (n + altitude_meters) * cos_lat * cos(lon);
    *y_meters = (n + altitude_meters) * cos_lat * sin(lon);
    *z_meters = (n * (1.0 - e2) + altitude_meters) * sin_lat;
}

void rs41_enu_to_ecef_velocity(double latitude_degrees, double longitude_degrees,
        double east, double north, double up,
        double *vx, double *vy, double *vz)
{
    double lat = latitude_degrees * RS41_DEGREES_TO_RADIANS;
    double lon = longitude_degrees * RS41_DEGREES_TO_RADIANS;
    double sin_lat = sin(lat);
    double cos_lat = cos(lat);
    double sin_lon = sin(lon);
    double cos_lon = cos(lon);

    *vx = -sin_lon * east - sin_lat * cos_lon * north + cos_lat * cos_lon * up;
    *vy = cos_lon * east - sin_lat * sin_lon * north + cos_lat * sin_lon * up;
    *vz = cos_lat * north + sin_lat * up;
}

static int16_t rs41_clamp_int16(double value)
{
    if (value > 32767.0) {
        return 32767;
    }
    if (value < -32768.0) {
        return -32768;
    }
    return (int16_t) lround(value);
}

void rs41_ground_track_to_ecef_velocity(double latitude_degrees, double longitude_degrees,
        double ground_speed_cm_per_second, double heading_degrees, double climb_cm_per_second,
        int16_t *vx, int16_t *vy, int16_t *vz)
{
    double heading = heading_degrees * RS41_DEGREES_TO_RADIANS;
    double east = ground_speed_cm_per_second * sin(heading);
    double north = ground_speed_cm_per_second * cos(heading);
    double x, y, z;

    rs41_enu_to_ecef_velocity(latitude_degrees, longitude_degrees, east, north, climb_cm_per_second, &x, &y, &z);

    *vx = rs41_clamp_int16(x);
    *vy = rs41_clamp_int16(y);
    *vz = rs41_clamp_int16(z);
}
