#include "analog_test.h"

#include <math.h>
#include "ps2test_compat.h"

static float ps2t_clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

float ps2t_analog_normalize_axis(uint8_t raw, uint8_t center)
{
    /* Preserve raw (caller keeps it). Map [0,center] -> [-1,0], [center,255] -> [0,1]. */
    if (raw == center) {
        return 0.0f;
    }
    if (raw < center) {
        float denom = (float)(center - (uint8_t)PS2T_ANALOG_RAW_MIN);
        if (denom <= 0.0f) {
            return 0.0f;
        }
        return -((float)(center - raw) / denom);
    }
    {
        float denom = (float)((uint8_t)PS2T_ANALOG_RAW_MAX - center);
        if (denom <= 0.0f) {
            return 0.0f;
        }
        return (float)(raw - center) / denom;
    }
}

float ps2t_analog_magnitude(float x, float y)
{
    return sqrtf((x * x) + (y * y));
}

float ps2t_analog_angle_rad(float x, float y)
{
    return atan2f(y, x);
}

void ps2t_analog_apply_radial_deadzone(float *x, float *y, float deadzone)
{
    float mag;
    float scaled;
    float nx;
    float ny;
    float dz;

    if (!x || !y) {
        return;
    }
    if (!isfinite(*x) || !isfinite(*y)) {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }
    if (!isfinite(deadzone)) {
        deadzone = 0.0f;
    }
    dz = ps2t_clampf(deadzone, 0.0f, 0.9999f);
    mag = ps2t_analog_magnitude(*x, *y);
    if (!isfinite(mag) || mag <= dz) {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }
    /* Rescale so the region just outside deadzone starts at 0 and full deflection reaches 1. */
    scaled = (mag - dz) / (1.0f - dz);
    if (scaled > 1.0f) {
        scaled = 1.0f;
    }
    nx = (*x / mag) * scaled;
    ny = (*y / mag) * scaled;
    *x = nx;
    *y = ny;
}

void ps2t_analog_sample_build(ps2t_analog_sample_t *out,
                              uint8_t raw_x,
                              uint8_t raw_y,
                              uint8_t center_x,
                              uint8_t center_y,
                              float deadzone)
{
    float nx;
    float ny;

    if (!out) {
        return;
    }
    out->raw_x = raw_x;
    out->raw_y = raw_y;
    out->center_x = center_x;
    out->center_y = center_y;
    nx = ps2t_analog_normalize_axis(raw_x, center_x);
    ny = ps2t_analog_normalize_axis(raw_y, center_y);
    ps2t_analog_apply_radial_deadzone(&nx, &ny, deadzone);
    out->nx = nx;
    out->ny = ny;
    out->magnitude = ps2t_analog_magnitude(nx, ny);
    out->angle_rad = ps2t_analog_angle_rad(nx, ny);
}

void ps2t_analog_center_offset_compute(ps2t_analog_center_offset_t *out,
                                       uint8_t measured_center_x,
                                       uint8_t measured_center_y)
{
    if (!out) {
        return;
    }
    out->center_x = measured_center_x;
    out->center_y = measured_center_y;
    out->offset_x = (int16_t)((int16_t)measured_center_x - (int16_t)PS2T_ANALOG_RAW_CENTER);
    out->offset_y = (int16_t)((int16_t)measured_center_y - (int16_t)PS2T_ANALOG_RAW_CENTER);
}

void ps2t_analog_drift_init(ps2t_analog_drift_stats_t *st)
{
    if (!st) {
        return;
    }
    st->mean_x = 0.0f;
    st->mean_y = 0.0f;
    st->min_x = 0.0f;
    st->max_x = 0.0f;
    st->min_y = 0.0f;
    st->max_y = 0.0f;
    st->m2_x = 0.0f;
    st->m2_y = 0.0f;
    st->count = 0u;
}

void ps2t_analog_drift_add(ps2t_analog_drift_stats_t *st, float nx, float ny)
{
    if (!st || !isfinite(nx) || !isfinite(ny)) {
        return;
    }
    if (st->count == 0u) {
        st->mean_x = nx;
        st->mean_y = ny;
        st->min_x = nx;
        st->max_x = nx;
        st->min_y = ny;
        st->max_y = ny;
        st->m2_x = 0.0f;
        st->m2_y = 0.0f;
        st->count = 1u;
        return;
    }
    {
        float dx = nx - st->mean_x;
        float dy = ny - st->mean_y;
        st->count++;
        st->mean_x += dx / (float)st->count;
        st->mean_y += dy / (float)st->count;
        st->m2_x += dx * (nx - st->mean_x);
        st->m2_y += dy * (ny - st->mean_y);
    }
    if (nx < st->min_x) st->min_x = nx;
    if (nx > st->max_x) st->max_x = nx;
    if (ny < st->min_y) st->min_y = ny;
    if (ny > st->max_y) st->max_y = ny;
}

void ps2t_analog_drift_finalize(const ps2t_analog_drift_stats_t *st,
                                float *center_offset_x,
                                float *center_offset_y,
                                float *stddev_x,
                                float *stddev_y)
{
    if (center_offset_x) *center_offset_x = st ? st->mean_x : 0.0f;
    if (center_offset_y) *center_offset_y = st ? st->mean_y : 0.0f;
    if (!st || st->count == 0u) {
        if (stddev_x) *stddev_x = 0.0f;
        if (stddev_y) *stddev_y = 0.0f;
        return;
    }
    if (stddev_x) *stddev_x = sqrtf((st->m2_x > 0.0f ? st->m2_x : 0.0f) / (float)st->count);
    if (stddev_y) *stddev_y = sqrtf((st->m2_y > 0.0f ? st->m2_y : 0.0f) / (float)st->count);
}
