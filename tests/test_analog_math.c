#include "diagnostics.h"
#include <assert.h>
#include <stdio.h>

static void test_center_and_extremes(void) {
    PS2TestAnalogStick s;
    ps2test_normalize_stick(128, 128, 0.10f, &s);
    assert(s.x > -0.05f && s.x < 0.05f);
    assert(s.y > -0.05f && s.y < 0.05f);
    ps2test_normalize_stick(0, 255, 0.10f, &s);
    assert(s.x <= -0.95f);
    assert(s.y >= 0.95f);
    ps2test_normalize_stick(255, 0, 0.10f, &s);
    assert(s.x >= 0.95f);
    assert(s.y <= -0.95f);
}

static void test_deadzone(void) {
    PS2TestAnalogStick s;
    ps2test_normalize_stick(132, 128, 0.15f, &s);
    assert(s.x == 0.0f && s.y == 0.0f);
    ps2test_normalize_stick(200, 128, 0.15f, &s);
    assert(s.x > 0.2f);
}

static void test_drift(void) {
    PS2TestAnalogStick samples[4];
    PS2TestDriftStats st;
    ps2test_normalize_stick(132, 130, 0.0f, &samples[0]);
    ps2test_normalize_stick(131, 129, 0.0f, &samples[1]);
    ps2test_normalize_stick(133, 130, 0.0f, &samples[2]);
    ps2test_normalize_stick(132, 129, 0.0f, &samples[3]);
    ps2test_compute_drift(samples, 4, 0.10f, &st);
    assert(st.max_distance >= 0.0f);
    assert(st.drift_exceeded == 0);
}

int main(void) {
    test_center_and_extremes();
    test_deadzone();
    test_drift();
    printf("analog_math_ok\n");
    return 0;
}
