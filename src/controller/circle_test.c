#include "circle_test.h"

#include <math.h>
#include "ps2test_compat.h"
#include <stddef.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float ps2t_fabsf(float v)
{
    return (v < 0.0f) ? -v : v;
}

static float ps2t_sqrtf(float v)
{
    return sqrtf(v);
}

static float ps2t_atan2f(float y, float x)
{
    return atan2f(y, x);
}

static float ps2t_clamp_angle_delta(float d)
{
    const float two_pi = (float)(2.0 * M_PI);
    /* Normalize delta to [-pi, pi] for unwrap without risking an unbounded loop. */
    if (!isfinite(d)) {
        return 0.0f;
    }
    d = fmodf(d, two_pi);
    if (d > (float)M_PI) d -= two_pi;
    if (d < -(float)M_PI) d += two_pi;
    return d;
}

void ps2t_circle_trajectory_init(ps2t_circle_trajectory_t *t)
{
    if (!t) {
        return;
    }
    t->count = 0u;
}

int ps2t_circle_trajectory_add(ps2t_circle_trajectory_t *t, float x, float y, uint32_t timestamp_ms)
{
    if (!t || !isfinite(x) || !isfinite(y)) {
        return 0;
    }
    if (t->count >= PS2T_CIRCLE_MAX_SAMPLES) {
        return 0;
    }
    t->samples[t->count].x = x;
    t->samples[t->count].y = y;
    t->samples[t->count].timestamp_ms = timestamp_ms;
    t->count++;
    return 1;
}

void ps2t_circle_compute_centroid(const ps2t_circle_trajectory_t *t, float *cx, float *cy)
{
    float sx = 0.0f;
    float sy = 0.0f;
    uint16_t i;

    if (cx) *cx = 0.0f;
    if (cy) *cy = 0.0f;
    if (!t || t->count == 0u) {
        return;
    }
    for (i = 0u; i < t->count; ++i) {
        sx += t->samples[i].x;
        sy += t->samples[i].y;
    }
    if (cx) *cx = sx / (float)t->count;
    if (cy) *cy = sy / (float)t->count;
}

uint16_t ps2t_circle_full_rotations(float total_sweep_rad)
{
    float a;
    if (!isfinite(total_sweep_rad)) {
        return 0u;
    }
    a = ps2t_fabsf(total_sweep_rad);
    return (uint16_t)(a / (float)(2.0 * M_PI));
}

static float ps2t_dist(float x1, float y1, float x2, float y2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    return ps2t_sqrtf((dx * dx) + (dy * dy));
}

void ps2t_circle_compute_metrics(const ps2t_circle_trajectory_t *t,
                                 float deviation_threshold,
                                 float gap_threshold_rad,
                                 float discontinuity_jump,
                                 float return_center_threshold,
                                 ps2t_circle_metrics_t *out)
{
    float cx = 0.0f;
    float cy = 0.0f;
    float sum_r = 0.0f;
    float sum_dev = 0.0f;
    float sum_dev_sq = 0.0f;
    float min_r = 0.0f;
    float max_r = 0.0f;
    float max_dev = 0.0f;
    float total_sweep = 0.0f;
    float max_gap = 0.0f;
    uint16_t i;
    uint16_t discontinuities = 0u;
    float prev_angle = 0.0f;
    int have_prev_angle = 0;
    uint16_t seg_count = 0u;
    int in_seg = 0;
    uint16_t seg_start = 0u;
    float seg_max_dev = 0.0f;

    if (!out) {
        return;
    }
    out->count = t ? t->count : 0u;
    out->mean_radius = 0.0f;
    out->min_radius = 0.0f;
    out->max_radius = 0.0f;
    out->max_radial_deviation = 0.0f;
    out->mean_radial_deviation = 0.0f;
    out->rms_radial_deviation = 0.0f;
    out->center_offset_x = 0.0f;
    out->center_offset_y = 0.0f;
    out->total_sweep_rad = 0.0f;
    out->max_angular_gap_rad = 0.0f;
    out->discontinuity_count = 0u;
    out->full_rotations = 0u;
    out->full_rotation = 0u;
    out->return_to_center = 0u;
    out->closed_loop = 0u;
    out->segment_count = 0u;

    if (!t || t->count == 0u) {
        return;
    }

    ps2t_circle_compute_centroid(t, &cx, &cy);
    out->center_offset_x = cx;
    out->center_offset_y = cy;

    /* Pass 1: radii and mean. */
    for (i = 0u; i < t->count; ++i) {
        float dx = t->samples[i].x - cx;
        float dy = t->samples[i].y - cy;
        float r = ps2t_sqrtf((dx * dx) + (dy * dy));
        if (i == 0u) {
            min_r = r;
            max_r = r;
        } else {
            if (r < min_r) min_r = r;
            if (r > max_r) max_r = r;
        }
        sum_r += r;
    }
    out->mean_radius = sum_r / (float)t->count;
    out->min_radius = min_r;
    out->max_radius = max_r;

    /* Pass 2: deviations, angular sweep/gaps, discontinuities, segments. */
    for (i = 0u; i < t->count; ++i) {
        float dx = t->samples[i].x - cx;
        float dy = t->samples[i].y - cy;
        float r = ps2t_sqrtf((dx * dx) + (dy * dy));
        float dev = ps2t_fabsf(r - out->mean_radius);

        sum_dev += dev;
        sum_dev_sq += dev * dev;
        if (dev > max_dev) {
            max_dev = dev;
        }

        /* Localized deviation segments (contiguous by sample order). */
        if (dev > deviation_threshold) {
            if (!in_seg) {
                in_seg = 1;
                seg_start = i;
                seg_max_dev = dev;
            } else if (dev > seg_max_dev) {
                seg_max_dev = dev;
            }
        } else {
            if (in_seg) {
                if (seg_count < PS2T_CIRCLE_MAX_SEGMENTS) {
                    out->segments[seg_count].start_index = seg_start;
                    out->segments[seg_count].end_index = (uint16_t)(i - 1u);
                    out->segments[seg_count].max_deviation = seg_max_dev;
                    seg_count++;
                }
                in_seg = 0;
                seg_max_dev = 0.0f;
            }
        }

        /* Angular sweep and gaps. Only meaningful when point is not at centroid. */
        {
            float mag = r;
            if (mag > 0.0001f) {
                float ang = ps2t_atan2f(dy, dx);
                if (!have_prev_angle) {
                    prev_angle = ang;
                    have_prev_angle = 1;
                } else {
                    float delta = ps2t_clamp_angle_delta(ang - prev_angle);
                    float ad = ps2t_fabsf(delta);
                    if (ad > max_gap) {
                        max_gap = ad;
                    }
                    /* A large angular jump is a gap (missing coverage), not covered sweep. */
                    if (gap_threshold_rad > 0.0f && ad > gap_threshold_rad) {
                        /* Do not count this jump as covered angular travel. */
                    } else {
                        total_sweep += ad;
                    }
                    prev_angle = ang;
                }
            }
        }

        if (i > 0u) {
            float jump = ps2t_dist(t->samples[i - 1u].x, t->samples[i - 1u].y,
                                   t->samples[i].x, t->samples[i].y);
            if (jump > discontinuity_jump) {
                discontinuities++;
            }
        }
    }

    if (in_seg) {
        if (seg_count < PS2T_CIRCLE_MAX_SEGMENTS) {
            out->segments[seg_count].start_index = seg_start;
            out->segments[seg_count].end_index = (uint16_t)(t->count - 1u);
            out->segments[seg_count].max_deviation = seg_max_dev;
            seg_count++;
        }
    }

    out->segment_count = seg_count;
    out->max_radial_deviation = max_dev;
    out->mean_radial_deviation = sum_dev / (float)t->count;
    out->rms_radial_deviation = ps2t_sqrtf(sum_dev_sq / (float)t->count);
    out->total_sweep_rad = total_sweep;
    out->max_angular_gap_rad = max_gap;
    out->discontinuity_count = discontinuities;
    out->full_rotations = ps2t_circle_full_rotations(total_sweep);
    out->full_rotation = (out->full_rotations >= 1u) ? 1u : 0u;

    /* Return to center: last sample near origin. */
    {
        float last_mag = ps2t_sqrtf((t->samples[t->count - 1u].x * t->samples[t->count - 1u].x) +
                                    (t->samples[t->count - 1u].y * t->samples[t->count - 1u].y));
        out->return_to_center = (last_mag <= return_center_threshold) ? 1u : 0u;
    }

    /* Closed loop: end near start (helps detect complete circle). */
    {
        float end_gap = ps2t_dist(t->samples[0].x, t->samples[0].y,
                                  t->samples[t->count - 1u].x, t->samples[t->count - 1u].y);
        out->closed_loop = (end_gap <= (deviation_threshold * 2.0f + 0.05f)) ? 1u : 0u;
    }

    /* Also consider max angular gap threshold as informational; full rotation already computed.
     * No mutation needed, but keep threshold param used for "large gap" detection context via out->max_angular_gap_rad. */
    (void)gap_threshold_rad;
}
