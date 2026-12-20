#include "diagnostics.h"

#include <math.h>
#include "ps2test_compat.h"

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

float ps2test_radial_magnitude(float x, float y) {
    return sqrtf((x * x) + (y * y));
}

float ps2test_angle_deg(float x, float y) {
    float deg = atan2f(y, x) * (180.0f / 3.14159265358979323846f);
    if (deg < 0.0f) deg += 360.0f;
    return deg;
}

void ps2test_normalize_axis(uint8_t raw, float dead_zone, PS2TestAnalogAxis *out) {
    float centered;
    float norm;
    if (!out) return;
    if (dead_zone < 0.0f) dead_zone = 0.0f;
    if (dead_zone >= 1.0f) dead_zone = 0.99f;
    out->raw = raw;
    out->centered = (int16_t)((int)raw - 128);
    centered = ((float)raw - PS2TEST_ANALOG_CENTER) / PS2TEST_ANALOG_CENTER;
    centered = clampf(centered, -1.0f, 1.0f);
    if (fabsf(centered) <= dead_zone) {
        norm = 0.0f;
    } else {
        float sign = centered < 0.0f ? -1.0f : 1.0f;
        norm = (fabsf(centered) - dead_zone) / (1.0f - dead_zone);
        norm = clampf(norm, 0.0f, 1.0f) * sign;
    }
    out->normalized = norm;
}

void ps2test_normalize_stick(uint8_t raw_x, uint8_t raw_y, float dead_zone, PS2TestAnalogStick *out) {
    PS2TestAnalogAxis ax;
    PS2TestAnalogAxis ay;
    if (!out) return;
    ps2test_normalize_axis(raw_x, dead_zone, &ax);
    ps2test_normalize_axis(raw_y, dead_zone, &ay);
    out->raw_x = raw_x;
    out->raw_y = raw_y;
    out->centered_x = ax.centered;
    out->centered_y = ay.centered;
    out->x = ax.normalized;
    out->y = ay.normalized;
    out->magnitude = ps2test_radial_magnitude(out->x, out->y);
    out->angle_deg = ps2test_angle_deg(out->x, out->y);
}

void ps2test_compute_drift(const PS2TestAnalogStick *samples, size_t count, float threshold, PS2TestDriftStats *out) {
    size_t i;
    size_t valid = 0;
    float sx = 0.0f, sy = 0.0f;
    float var = 0.0f;
    if (!out) return;
    out->avg_x = out->avg_y = out->max_distance = out->noise = 0.0f;
    out->settled = 0;
    out->drift_exceeded = 0;
    if (!samples || count == 0) return;
    if (!isfinite(threshold) || threshold < 0.0f) threshold = 0.0f;
    for (i = 0; i < count; ++i) {
        float d;
        if (!isfinite(samples[i].x) || !isfinite(samples[i].y)) continue;
        d = ps2test_radial_magnitude(samples[i].x, samples[i].y);
        sx += samples[i].x;
        sy += samples[i].y;
        if (d > out->max_distance) out->max_distance = d;
        valid++;
    }
    if (valid == 0) return;
    out->avg_x = sx / (float)valid;
    out->avg_y = sy / (float)valid;
    for (i = 0; i < count; ++i) {
        float dx, dy;
        if (!isfinite(samples[i].x) || !isfinite(samples[i].y)) continue;
        dx = samples[i].x - out->avg_x;
        dy = samples[i].y - out->avg_y;
        var += (dx * dx) + (dy * dy);
    }
    out->noise = sqrtf(var / (float)valid);
    out->settled = out->noise <= (threshold * 0.5f) ? 1 : 0;
    out->drift_exceeded = ps2test_radial_magnitude(out->avg_x, out->avg_y) > threshold ? 1 : 0;
}
int ps2test_circle_analyze(const PS2TestCircleSample *samples, size_t count,
                           float reference_radius,
                           PS2TestCircleResult *result,
                           PS2TestCircleDeviation *deviations,
                           size_t deviation_cap,
                           size_t *deviation_count) {
    size_t i;
    float sumx = 0.0f, sumy = 0.0f;
    float sum_r = 0.0f;
    float sum_dev = 0.0f;
    float sum_dev2 = 0.0f;
    float prev_a = 0.0f;
    float total_sweep = 0.0f;
    int have_prev = 0;
    int in_dev = 0;
    uint16_t dev_start = 0;
    float dev_max = 0.0f;
    unsigned char bins[36];
    if (deviation_count) *deviation_count = 0;
    if (!result) return -1;
    result->center_x = result->center_y = 0.0f;
    result->radius = reference_radius;
    result->max_deviation = result->mean_abs_deviation = result->rms_deviation = 0.0f;
    result->min_radius = 0.0f;
    result->max_radius = 0.0f;
    result->angular_coverage_deg = 0.0f;
    result->largest_gap_deg = 360.0f;
    result->rotations = 0;
    result->incomplete = 1;
    if (!samples || count < 8) return -1;
    if (!isfinite(reference_radius)) reference_radius = 0.0f;
    for (i = 0; i < count; ++i) {
        if (!isfinite(samples[i].x) || !isfinite(samples[i].y)) return -1;
    }
    for (i = 0; i < 36; ++i) bins[i] = 0;
    for (i = 0; i < count; ++i) { sumx += samples[i].x; sumy += samples[i].y; }
    result->center_x = sumx / (float)count;
    result->center_y = sumy / (float)count;
    for (i = 0; i < count; ++i) {
        float dx = samples[i].x - result->center_x;
        float dy = samples[i].y - result->center_y;
        float r = ps2test_radial_magnitude(dx, dy);
        float a = ps2test_angle_deg(dx, dy);
        int bin = (int)(a / 10.0f);
        if (bin < 0) bin = 0;
        if (bin >= 36) bin = bin % 36;
        bins[bin] = 1;
        if (i == 0 || r < result->min_radius) result->min_radius = r;
        if (i == 0 || r > result->max_radius) result->max_radius = r;
        sum_r += r;
        if (have_prev) {
            float delta = a - prev_a;
            if (delta > 180.0f) delta -= 360.0f;
            if (delta < -180.0f) delta += 360.0f;
            total_sweep += delta;
        }
        prev_a = a;
        have_prev = 1;
    }
    if (reference_radius > 0.05f) result->radius = reference_radius;
    else result->radius = sum_r / (float)count;
    if (result->radius < 0.001f) result->radius = 0.001f;
    for (i = 0; i < count; ++i) {
        float dx = samples[i].x - result->center_x;
        float dy = samples[i].y - result->center_y;
        float r = ps2test_radial_magnitude(dx, dy);
        float dev = r - result->radius;
        float absdev = fabsf(dev);
        sum_dev += absdev;
        sum_dev2 += dev * dev;
        if (absdev > result->max_deviation) result->max_deviation = absdev;
        if (absdev > (result->radius * 0.12f)) {
            if (!in_dev) {
                in_dev = 1;
                dev_start = (i > 0xFFFFu) ? 0xFFFFu : (uint16_t)i;
                dev_max = absdev;
            } else if (absdev > dev_max) {
                dev_max = absdev;
            }
        } else if (in_dev) {
            if (deviations && deviation_count && (*deviation_count) < deviation_cap) {
                deviations[*deviation_count].start_index = dev_start;
                deviations[*deviation_count].end_index = ((i - 1) > 0xFFFFu) ? 0xFFFFu : (uint16_t)(i - 1);
                deviations[*deviation_count].max_deviation = dev_max;
                (*deviation_count)++;
            }
            in_dev = 0;
        }
    }
    if (in_dev && deviations && deviation_count && (*deviation_count) < deviation_cap) {
        deviations[*deviation_count].start_index = dev_start;
        deviations[*deviation_count].end_index = ((count - 1) > 0xFFFFu) ? 0xFFFFu : (uint16_t)(count - 1);
        deviations[*deviation_count].max_deviation = dev_max;
        (*deviation_count)++;
    }
    result->mean_abs_deviation = sum_dev / (float)count;
    result->rms_deviation = sqrtf(sum_dev2 / (float)count);
    {
        int covered = 0;
        int gap = 0, max_gap = 0;
        int j;
        for (j = 0; j < 72; ++j) { /* two passes for wrap */
            int idx = j % 36;
            if (bins[idx]) { covered += (j < 36) ? 1 : 0; gap = 0; }
            else { gap++; if (gap > max_gap) max_gap = gap; }
        }
        result->angular_coverage_deg = ((float)covered / 36.0f) * 360.0f;
        result->largest_gap_deg = ((float)max_gap / 36.0f) * 360.0f;
        if (result->largest_gap_deg > 360.0f) result->largest_gap_deg = 360.0f;
    }
    result->rotations = (int)(fabsf(total_sweep) / 360.0f);
    result->incomplete = (fabsf(total_sweep) < 300.0f || result->angular_coverage_deg < 300.0f) ? 1 : 0;
    return 0;
}
