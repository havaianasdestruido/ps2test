#ifndef PS2TEST_ANALOG_TEST_H
#define PS2TEST_ANALOG_TEST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PS2T_ANALOG_RAW_CENTER 0x80u
#define PS2T_ANALOG_RAW_MIN 0x00u
#define PS2T_ANALOG_RAW_MAX 0xFFu

typedef struct {
    uint8_t raw_x;
    uint8_t raw_y;
    uint8_t center_x; /* calibrated center (expected 0x80 when unknown) */
    uint8_t center_y;
    float nx;         /* normalized to [-1, 1], preserving direction from center */
    float ny;         /* normalized to [-1, 1] */
    float magnitude;  /* radial magnitude after deadzone (0..~1) */
    float angle_rad;  /* angle in radians, atan2(ny, nx) */
} ps2t_analog_sample_t;

typedef struct {
    uint8_t center_x;
    uint8_t center_y;
    int16_t offset_x; /* center_x - PS2T_ANALOG_RAW_CENTER */
    int16_t offset_y; /* center_y - PS2T_ANALOG_RAW_CENTER */
} ps2t_analog_center_offset_t;

/* Normalize a single raw axis (0..255) to [-1, 1] using the given center.
 * Values below center map toward -1, above toward +1. Raw is not modified.
 */
float ps2t_analog_normalize_axis(uint8_t raw, uint8_t center);

/* Apply radial deadzone. When magnitude <= deadzone, outputs become 0.
 * When magnitude > deadzone, rescales remaining range to preserve full-scale reach.
 * deadzone is clamped to [0, 1). */
void ps2t_analog_apply_radial_deadzone(float *x, float *y, float deadzone);

/* Radial magnitude and angle for normalized coordinates. */
float ps2t_analog_magnitude(float x, float y);
float ps2t_analog_angle_rad(float x, float y);

/* Build a sample: preserves raw, normalizes using center, applies radial deadzone,
 * computes magnitude and angle. */
void ps2t_analog_sample_build(ps2t_analog_sample_t *out,
                              uint8_t raw_x,
                              uint8_t raw_y,
                              uint8_t center_x,
                              uint8_t center_y,
                              float deadzone);

/* Compute center offset from measured center bytes. */
void ps2t_analog_center_offset_compute(ps2t_analog_center_offset_t *out,
                                       uint8_t measured_center_x,
                                       uint8_t measured_center_y);

/* Compute drift statistics over normalized samples: mean gives center offset in normalized
 * space, min/max/range and stddev describe observed drift. */
typedef struct {
    float mean_x;
    float mean_y;
    float min_x;
    float max_x;
    float min_y;
    float max_y;
    float m2_x; /* Welford M2 accumulator for population variance */
    float m2_y;
    uint32_t count;
} ps2t_analog_drift_stats_t;

void ps2t_analog_drift_init(ps2t_analog_drift_stats_t *st);
void ps2t_analog_drift_add(ps2t_analog_drift_stats_t *st, float nx, float ny);
void ps2t_analog_drift_finalize(const ps2t_analog_drift_stats_t *st,
                                float *center_offset_x,
                                float *center_offset_y,
                                float *stddev_x,
                                float *stddev_y);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_ANALOG_TEST_H */
