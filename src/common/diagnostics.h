#ifndef PS2TEST_DIAGNOSTICS_H
#define PS2TEST_DIAGNOSTICS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PS2TEST_ANALOG_CENTER 127.5f
#define PS2TEST_ANALOG_MAX 255.0f

typedef struct {
    uint8_t raw;
    int16_t centered;
    float normalized;
} PS2TestAnalogAxis;

typedef struct {
    uint8_t raw_x;
    uint8_t raw_y;
    int16_t centered_x;
    int16_t centered_y;
    float x;
    float y;
    float magnitude;
    float angle_deg;
} PS2TestAnalogStick;

typedef struct {
    float avg_x;
    float avg_y;
    float max_distance;
    float noise;
    int settled;
    int drift_exceeded;
} PS2TestDriftStats;

typedef struct {
    uint32_t timestamp_ms;
    float x;
    float y;
} PS2TestCircleSample;

typedef struct {
    uint16_t start_index;
    uint16_t end_index;
    float max_deviation;
} PS2TestCircleDeviation;

typedef struct {
    float center_x;
    float center_y;
    float radius;
    float max_deviation;
    float mean_abs_deviation;
    float rms_deviation;
    float min_radius;
    float max_radius;
    float angular_coverage_deg;
    float largest_gap_deg;
    int rotations;
    int incomplete;
} PS2TestCircleResult;

void ps2test_normalize_axis(uint8_t raw, float dead_zone, PS2TestAnalogAxis *out);
void ps2test_normalize_stick(uint8_t raw_x, uint8_t raw_y, float dead_zone, PS2TestAnalogStick *out);
float ps2test_radial_magnitude(float x, float y);
float ps2test_angle_deg(float x, float y);
void ps2test_compute_drift(const PS2TestAnalogStick *samples, size_t count, float threshold, PS2TestDriftStats *out);
int ps2test_circle_analyze(const PS2TestCircleSample *samples, size_t count,
                           float reference_radius,
                           PS2TestCircleResult *result,
                           PS2TestCircleDeviation *deviations,
                           size_t deviation_cap,
                           size_t *deviation_count);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_DIAGNOSTICS_H */
