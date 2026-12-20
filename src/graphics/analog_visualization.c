#include "analog_visualization.h"
#include "renderer.h"

#include <stddef.h>
#include <math.h>

static float clampf(float v, float lo, float hi) {
    if (!(v >= lo)) return lo;
    if (v > hi) return hi;
    return v;
}

void analog_viz_trail_init(analog_viz_trail_t *trail) {
    if (trail == NULL) return;
    trail->head = 0;
    trail->count = 0;
    for (uint8_t i = 0; i < ANALOG_VIZ_TRAIL_MAX; i++) {
        trail->pts[i][0] = 0.0f;
        trail->pts[i][1] = 0.0f;
    }
}

void analog_viz_trail_push(analog_viz_trail_t *trail, float nx, float ny) {
    if (trail == NULL) return;
    trail->pts[trail->head][0] = clampf(nx, -1.0f, 1.0f);
    trail->pts[trail->head][1] = clampf(ny, -1.0f, 1.0f);
    trail->head = (uint8_t)((trail->head + 1u) % ANALOG_VIZ_TRAIL_MAX);
    if (trail->count < ANALOG_VIZ_TRAIL_MAX) trail->count++;
}

uint32_t analog_viz_deviation_color(float deviation) {
    /* 0.0 = green, 0.5 = yellow, 1.0 = red */
    float d = clampf(deviation, 0.0f, 1.0f);
    uint8_t r, g, b;
    if (d <= 0.5f) {
        float t = d / 0.5f;
        r = (uint8_t)(t * 255.0f);
        g = 255;
    } else {
        float t = (d - 0.5f) / 0.5f;
        r = 255;
        g = (uint8_t)((1.0f - t) * 255.0f);
    }
    b = 0;
    return ((uint32_t)r << 24) | ((uint32_t)g << 16) | ((uint32_t)b << 8) | 0xFFu;
}

static void draw_history_trail(int cx, int cy, int half_size, const analog_viz_trail_t *trail, uint32_t rgba_trail_base) {
    if (trail == NULL || trail->count == 0) return;
    /* Oldest to newest; fade alpha by age */
    uint8_t start = (trail->count == ANALOG_VIZ_TRAIL_MAX) ? trail->head : 0;
    for (uint8_t i = 0; i < trail->count; i++) {
        uint8_t idx = (uint8_t)((start + i) % ANALOG_VIZ_TRAIL_MAX);
        float nx = trail->pts[idx][0];
        float ny = trail->pts[idx][1];
        int px = cx + (int)(nx * (float)half_size);
        int py = cy + (int)(ny * (float)half_size);
        /* fade: older = dimmer */
        float age = (float)(i + 1) / (float)trail->count; /* 0..1 newest=1 */
        uint8_t a = (uint8_t)(40.0f + age * 180.0f);
        uint32_t col = (rgba_trail_base & 0xFFFFFF00u) | a;
        /* small 2x2 marker */
        renderer_fill_rect(px - 1, py - 1, 2, 2, col);
    }
}

static void draw_deviation_segment_overlay(int cx, int cy, int radius, float angle_rad, float deviation) {
    /* Draw a small arc segment on the reference circle around the stick angle, colored by deviation. */
    uint32_t col = analog_viz_deviation_color(deviation);
    /* segment width +/- 18 degrees */
    const float half_span = 0.314159f; /* ~18 deg in radians */
    const int steps = 24;
    float a0 = angle_rad - half_span;
    float step = (2.0f * half_span) / (float)steps;
    for (int i = 0; i < steps; i++) {
        float a1 = a0 + (float)i * step;
        float a2 = a1 + step;
        int x1 = cx + (int)(cosf(a1) * (float)radius);
        int y1 = cy + (int)(sinf(a1) * (float)radius);
        int x2 = cx + (int)(cosf(a2) * (float)radius);
        int y2 = cy + (int)(sinf(a2) * (float)radius);
        renderer_draw_line(x1, y1, x2, y2, col);
    }
}

void analog_visualization_draw_stick(int x, int y, int half_size,
                                     const analog_viz_stick_t *stick,
                                     const analog_viz_trail_t *trail) {
    if (stick == NULL || half_size <= 0) return;

    const uint32_t frame_col = 0x808080FFu;
    const uint32_t axis_col  = 0x404040FFu;
    const uint32_t center_col = 0xFFFFFFFFu;
    const uint32_t marker_col = 0x00D0FFFFu;
    const uint32_t dz_col = 0xFF800060u; /* semi-transparent-ish orange encoded in RGBA32 */
    const uint32_t trail_col = 0x00FF88FFu;

    int cx = x + half_size;
    int cy = y + half_size;
    int size = half_size * 2;

    /* Square reference */
    renderer_draw_rect(x, y, size, size, frame_col);

    /* Circle reference */
    renderer_draw_circle(cx, cy, half_size, frame_col);

    /* Crosshairs */
    renderer_draw_line(cx, y, cx, y + size - 1, axis_col);
    renderer_draw_line(x, cy, x + size - 1, cy, axis_col);

    /* Center point */
    renderer_fill_rect(cx - 1, cy - 1, 3, 3, center_col);

    /* Dead-zone circle */
    float dz = clampf(stick->deadzone, 0.0f, 1.0f);
    int dz_r = (int)(dz * (float)half_size);
    if (dz_r > 0) {
        renderer_draw_circle(cx, cy, dz_r, dz_col);
    }

    /* History trail */
    draw_history_trail(cx, cy, half_size, trail, trail_col);

    /* Normalized marker and deviation-colored segment overlay */
    float nx = clampf(stick->nx, -1.0f, 1.0f);
    float ny = clampf(stick->ny, -1.0f, 1.0f);
    int mx = cx + (int)(nx * (float)half_size);
    int my = cy + (int)(ny * (float)half_size);

    /* Deviation-colored circle segment overlay on reference circle at marker angle */
    float angle = atan2f(ny, nx);
    /* only draw if marker is off-center enough to have a meaningful angle */
    if ((nx * nx + ny * ny) > 0.0001f) {
        draw_deviation_segment_overlay(cx, cy, half_size, angle, stick->deviation);
    }

    /* Marker (cross + dot) */
    renderer_draw_line(mx - 4, my, mx + 4, my, marker_col);
    renderer_draw_line(mx, my - 4, mx, my + 4, marker_col);
    renderer_fill_rect(mx - 1, my - 1, 3, 3, marker_col);
}
