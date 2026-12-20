#include "diagnostics.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void fill_circle(PS2TestCircleSample *s, size_t n, float rad, float noise) {
    size_t i;
    for (i = 0; i < n; ++i) {
        float a = (float)i * 6.28318530718f / (float)n;
        float r = rad + (i % 3 == 0 ? noise : (i % 3 == 1 ? -noise : 0.0f));
        s[i].timestamp_ms = (uint32_t)(i * 16);
        s[i].x = cosf(a) * r;
        s[i].y = sinf(a) * r;
    }
}

int main(void) {
    PS2TestCircleSample s[128];
    PS2TestCircleResult r;
    PS2TestCircleDeviation d[8];
    size_t dc = 0;
    fill_circle(s, 128, 0.8f, 0.0f);
    assert(ps2test_circle_analyze(s, 128, 0.8f, &r, d, 8, &dc) == 0);
    assert(r.incomplete == 0);
    assert(r.angular_coverage_deg >= 350.0f);
    assert(r.max_deviation < 0.05f);
    assert(r.incomplete == 0);
    fill_circle(s, 128, 0.8f, 0.05f);
    assert(ps2test_circle_analyze(s, 128, 0.8f, &r, d, 8, &dc) == 0);
    assert(r.rms_deviation > 0.0f);
    assert(dc == 0);
    printf("circle_accuracy_ok\n");
    return 0;
}
