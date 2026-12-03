#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "landed_logic.h"

// Simulated GPS, one sample per second

typedef struct {
    landed_detector detector;
    gps_data gps;
    uint32_t t;
    uint32_t armed_at;
    uint32_t landed_at;
    landed_detector_event landed_event;
} sim;

static uint32_t rng = 12345;

static int32_t noise(int32_t amplitude)
{
    rng = rng * 1103515245 + 12345;
    return (int32_t) ((rng >> 16) % (2 * amplitude + 1)) - amplitude;
}

static void sim_init(sim *s, const landed_detector_config *config)
{
    memset(s, 0, sizeof(*s));
    landed_detector_init(&s->detector, config);
}

// Runs `seconds` samples; altitude moves linearly from alt0 to alt1 (meters), with GPS noise
static void sim_run(sim *s, uint32_t seconds, int32_t alt0_m, int32_t alt1_m, bool fix,
        uint32_t speed_cm_s, int32_t alt_noise_m, int32_t speed_noise_cm_s)
{
    for (uint32_t i = 0; i < seconds; i++) {
        int32_t alt_m = alt0_m + (int32_t) (((int64_t) (alt1_m - alt0_m) * i) / (seconds > 1 ? seconds - 1 : 1));
        int32_t climb_cm_s = seconds > 1 ? (alt1_m - alt0_m) * 100 / (int32_t) seconds : 0;
        memset(&s->gps, 0, sizeof(s->gps));
        s->gps.fix_ok = fix;
        s->gps.fix = fix ? GPS_FIX_3D : GPS_FIX_NO_FIX;
        s->gps.latitude_degrees_10000000 = 508000000 + (int32_t) s->t;
        s->gps.longitude_degrees_10000000 = 43000000;
        s->gps.altitude_mm = (alt_m + noise(alt_noise_m)) * 1000;
        int32_t speed = (int32_t) speed_cm_s + noise(speed_noise_cm_s);
        s->gps.ground_speed_cm_per_second = (uint32_t) (speed < 0 ? 0 : speed);
        s->gps.climb_cm_per_second = climb_cm_s + noise(speed_noise_cm_s);
        s->t++;

        landed_detector_event e = landed_detector_update(&s->detector, &s->gps);
        if (e == LANDED_EVENT_ARMED && s->armed_at == 0) {
            s->armed_at = s->t;
        }
        if (e >= LANDED_EVENT_LANDED_VELOCITY && s->landed_at == 0) {
            s->landed_at = s->t;
            s->landed_event = e;
        }
    }
}

// Rocket flight: 10 min on the pad at 50 m, boost to 1500 m (GPS lost for 3 s), descent at
// 7 m/s, landing at landing_alt_m. Returns the touchdown time.
static uint32_t sim_rocket_flight(sim *s, int32_t landing_alt_m, bool fix_after_landing)
{
    sim_run(s, 600, 50, 50, true, 20, 3, 20);
    sim_run(s, 3, 50, 300, false, 10000, 0, 0);
    sim_run(s, 7, 300, 1500, true, 5000, 0, 0);
    uint32_t descent = (uint32_t) ((1500 - landing_alt_m) / 7);
    sim_run(s, descent, 1500, landing_alt_m, true, 300, 3, 50);
    uint32_t touchdown = s->t;
    // On the ground: altitude noise +/-4 m, speed noise up to 60 cm/s
    sim_run(s, 1800, landing_alt_m, landing_alt_m, fix_after_landing, 25, 4, 35);
    return touchdown;
}

static landed_detector_config rocket_config(uint8_t method, uint32_t apogee_timeout_s)
{
    landed_detector_config c = {
            .arm_altitude_m = 5000,
            .arm_relative_m = 50,
            .method = method,
            .climb_threshold_cm_s = 50,
            .speed_threshold_cm_s = 50,
            .stationary_seconds = 60,
            .alt_window_m = 10,
            .alt_stable_seconds = 120,
            .apogee_timeout_seconds = apogee_timeout_s,
            .test_seconds = 0,
    };
    return c;
}

static void test_rocket_altitude_stable_hill_landing(void)
{
    // Lands on a hill 70 m above the pad, i.e. above pad + 50 m: no "drop below arm altitude"
    landed_detector_config c = rocket_config(LANDED_DETECT_ALTITUDE_STABLE, 0);
    sim s;
    sim_init(&s, &c);
    uint32_t touchdown = sim_rocket_flight(&s, 120, true);
    printf("rocket, altitude-stable, hill: armed at %u s, touchdown %u s, landed at %u s (event %d)\n",
            s.armed_at, touchdown, s.landed_at, s.landed_event);
    assert(s.armed_at > 600 && s.armed_at < 615);
    assert(s.landed_event == LANDED_EVENT_LANDED_ALTITUDE_STABLE);
    assert(s.landed_at >= touchdown + 120 && s.landed_at < touchdown + 200);
}

static void test_rocket_velocity_hill_landing_needs_fallback(void)
{
    // Velocity method alone never confirms a landing above the arm altitude ...
    landed_detector_config c = rocket_config(LANDED_DETECT_VELOCITY, 0);
    sim s;
    sim_init(&s, &c);
    sim_rocket_flight(&s, 120, true);
    printf("rocket, velocity, hill: landed at %u s\n", s.landed_at);
    assert(s.landed_at == 0);

    // ... the apogee timeout catches it
    c = rocket_config(LANDED_DETECT_VELOCITY, 600);
    sim_init(&s, &c);
    sim_rocket_flight(&s, 120, true);
    uint32_t apogee = 600 + 3 + 7;
    printf("rocket, velocity + apogee timeout, hill: landed at %u s (apogee ~%u s, event %d)\n",
            s.landed_at, apogee, s.landed_event);
    assert(s.landed_event == LANDED_EVENT_LANDED_APOGEE_TIMEOUT);
    assert(s.landed_at >= apogee + 600 && s.landed_at <= apogee + 602);
}

static void test_rocket_no_fix_after_landing(void)
{
    // Lands in a ditch: no fix after touchdown. Only the apogee timeout can confirm the landing.
    landed_detector_config c = rocket_config(LANDED_DETECT_BOTH, 600);
    sim s;
    sim_init(&s, &c);
    uint32_t touchdown = sim_rocket_flight(&s, 40, false);
    printf("rocket, no fix after landing: touchdown %u s, landed at %u s (event %d)\n",
            touchdown, s.landed_at, s.landed_event);
    assert(s.landed_event == LANDED_EVENT_LANDED_APOGEE_TIMEOUT);
    // The landing position is the last fix before touchdown
    assert(s.detector.has_last_fix);
    assert(s.detector.last_latitude_degrees_10000000 == 508000000 + (int32_t) touchdown - 1);
}

static void test_rocket_pad_never_lands(void)
{
    // Sitting on the pad for a long time must not count as a landing
    landed_detector_config c = rocket_config(LANDED_DETECT_BOTH, 600);
    sim s;
    sim_init(&s, &c);
    sim_run(&s, 7200, 50, 50, true, 20, 4, 30);
    assert(s.armed_at == 0 && s.landed_at == 0);
    printf("rocket on the pad for 2 h: not armed, not landed\n");
}

static void test_balloon_default_behaviour(void)
{
    // Existing RS41ng defaults: absolute arming at 5000 m, velocity method, 600 s stationary
    landed_detector_config c = {
            .arm_altitude_m = 5000,
            .arm_relative_m = 0,
            .method = LANDED_DETECT_VELOCITY,
            .climb_threshold_cm_s = 50,
            .speed_threshold_cm_s = 50,
            .stationary_seconds = 600,
            .alt_window_m = 10,
            .alt_stable_seconds = 120,
            .apogee_timeout_seconds = 0,
    };
    sim s;
    sim_init(&s, &c);
    sim_run(&s, 600, 30, 30, true, 10, 3, 10);        // launch site
    sim_run(&s, 6000, 30, 30000, true, 800, 0, 0);    // ascent at 5 m/s
    sim_run(&s, 3000, 30000, 200, true, 1500, 0, 0);  // descent
    uint32_t touchdown = s.t;
    sim_run(&s, 300, 200, 200, true, 10, 3, 10);      // landed
    sim_run(&s, 5, 200, 200, true, 300, 0, 0);        // picked up by the wind: movement resets the count
    uint32_t moved = s.t;
    sim_run(&s, 1200, 200, 200, true, 10, 3, 10);
    printf("balloon defaults: armed at %u s, touchdown %u s, landed at %u s\n", s.armed_at, touchdown, s.landed_at);
    assert(s.armed_at > 600 && s.armed_at < 600 + 6000);
    assert(s.landed_event == LANDED_EVENT_LANDED_VELOCITY);
    assert(s.landed_at >= moved + 600 && s.landed_at <= moved + 602);
}

static void test_bench_test_hook(void)
{
    landed_detector_config c = rocket_config(LANDED_DETECT_VELOCITY, 0);
    c.arm_relative_m = 0;
    c.stationary_seconds = 30;
    c.test_seconds = 20;
    sim s;
    sim_init(&s, &c);
    // Indoors without a fix: forced into the confirmation phase after 20 s, landed 30 s later
    sim_run(&s, 100, 0, 0, false, 0, 0, 0);
    printf("bench test hook: landed at %u s\n", s.landed_at);
    assert(s.landed_event == LANDED_EVENT_LANDED_VELOCITY);
    assert(s.landed_at == 20 + 29);
}

static void test_rearm_after_geofence(void)
{
    landed_detector_config c = rocket_config(LANDED_DETECT_ALTITUDE_STABLE, 0);
    sim s;
    sim_init(&s, &c);
    uint32_t touchdown = sim_rocket_flight(&s, 120, true);
    assert(s.landed_at > touchdown);
    // Carried away: landed_detector_rearm, then it settles again and is detected again
    landed_detector_rearm(&s.detector);
    s.landed_at = 0;
    sim_run(&s, 60, 120, 90, true, 150, 0, 0);
    sim_run(&s, 300, 90, 90, true, 20, 3, 20);
    printf("re-armed after geofence exit: landed again at %u s\n", s.landed_at);
    assert(s.landed_event == LANDED_EVENT_LANDED_ALTITUDE_STABLE && s.landed_at > 0);
}

static void test_stage_schedule(void)
{
    // Rocket preset: 1 s for 60 min, 5 s for 60 min, 10 s for 4 h, then 60 s forever
    landed_stage stages[LANDED_MAX_STAGES] = {{1, 3600}, {5, 3600}, {10, 14400}, {60, 0}};
    assert(landed_stage_index(stages, 4, 0) == 0);
    assert(landed_stage_index(stages, 4, 3599) == 0);
    assert(landed_stage_index(stages, 4, 3600) == 1);
    assert(landed_stage_index(stages, 4, 7199) == 1);
    assert(landed_stage_index(stages, 4, 7200) == 2);
    assert(landed_stage_index(stages, 4, 21599) == 2);
    assert(landed_stage_index(stages, 4, 21600) == 3);
    assert(landed_stage_index(stages, 4, 1000000) == 3);

    // Existing behaviour: a single stage {300 s, forever}
    landed_stage single[LANDED_MAX_STAGES] = {{300, 0}, {0, 0}, {0, 0}, {0, 0}};
    assert(landed_stage_index(single, 4, 0) == 0);
    assert(landed_stage_index(single, 4, 99999) == 0);

    // The last used stage lasts forever even with a duration
    landed_stage two[LANDED_MAX_STAGES] = {{1, 100}, {10, 100}, {0, 0}, {0, 0}};
    assert(landed_stage_index(two, 4, 150) == 1);
    assert(landed_stage_index(two, 4, 5000) == 1);
    printf("stage schedule ok\n");
}

int main(void)
{
    test_rocket_altitude_stable_hill_landing();
    test_rocket_velocity_hill_landing_needs_fallback();
    test_rocket_no_fix_after_landing();
    test_rocket_pad_never_lands();
    test_balloon_default_behaviour();
    test_bench_test_hook();
    test_rearm_after_geofence();
    test_stage_schedule();
    printf("All landed_logic_test assertions passed\n");
    return 0;
}
