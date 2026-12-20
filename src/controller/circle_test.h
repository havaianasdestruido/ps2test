#ifndef PS2TEST_CIRCLE_TEST_H
#define PS2TEST_CIRCLE_TEST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PS2T_CIRCLE_MAX_SAMPLES 512
#define PS2T_CIRCLE_MAX_SEGMENTS 32

typedef struct {
    float x; /* normalized X [-1,1] */
    float y; /* normalized Y [-1,1] */
    uint32_t timestamp_ms;
} ps2t_circle_sample_t;

typedef struct {
    ps2t_circle_sample_t samples[PS2T_CIRCLE_MAX_SAMPLES];
    uint16_t count;
} ps2t_circle_trajectory_t;

typedef struct {
    uint16_t start_index;
    uint16_t end_index;
    float max_deviation; /* max |radius - mean_radius| within segment */
} ps2t_circle_deviation_segment_t;

typedef struct {
    uint16_t count;
    float mean_radius;
    float min_radius;
    float max_radius;
    float max_radial_deviation;
    float mean_radial_deviation;
    float rms_radial_deviation;
    float center_offset_x; /* centroid X (offset from origin) */
    float center_offset_y; /* centroid Y */
    float total_sweep_rad; /* absolute angular sweep, radians */
    float max_angular_gap_rad;
    uint16_t discontinuity_count;
    uint16_t full_rotations; /* floor(total_sweep / 2*pi) */
    uint8_t full_rotation;   /* 1 if at least one full rotation detected */
    uint8_t return_to_center; /* 1 if last sample is near origin */
    uint8_t closed_loop;      /* 1 if end is near start */
    ps2t_circle_deviation_segment_t segments[PS2T_CIRCLE_MAX_SEGMENTS];
    uint16_t segment_count;
} ps2t_circle_metrics_t;

/* Initialize/reset trajectory. */
void ps2t_circle_trajectory_init(ps2t_circle_trajectory_t *t);

/* Record a sample. Returns 1 on success, 0 if full/invalid. */
int ps2t_circle_trajectory_add(ps2t_circle_trajectory_t *t, float x, float y, uint32_t timestamp_ms);

/* Compute metrics from a recorded trajectory.
 * deviation_threshold: radial deviation above this is reported as localized segment (e.g. 0.1).
 * gap_threshold_rad: angular gap above this is reported as max/gap issue (e.g. 0.35 rad).
 * discontinuity_jump: XY jump above this is counted as discontinuity (e.g. 0.35).
 * return_center_threshold: magnitude below this at end means return-to-center (e.g. 0.2).
 */
void ps2t_circle_compute_metrics(const ps2t_circle_trajectory_t *t,
                                 float deviation_threshold,
                                 float gap_threshold_rad,
                                 float discontinuity_jump,
                                 float return_center_threshold,
                                 ps2t_circle_metrics_t *out);

/* Helper: compute centroid (centering offset) of trajectory. */
void ps2t_circle_compute_centroid(const ps2t_circle_trajectory_t *t, float *cx, float *cy);

/* Helper: full rotation detection from total sweep (radians). */
uint16_t ps2t_circle_full_rotations(float total_sweep_rad);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_CIRCLE_TEST_H */
