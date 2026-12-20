#ifndef PS2TEST_ANALOG_VISUALIZATION_H
#define PS2TEST_ANALOG_VISUALIZATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ANALOG_VIZ_TRAIL_MAX 32

typedef struct {
    float nx;            /* normalized X, -1.0 .. 1.0 */
    float ny;            /* normalized Y, -1.0 .. 1.0 */
    float deadzone;      /* dead-zone radius 0.0 .. 1.0 */
    float deviation;     /* deviation from ideal circle 0.0 .. 1.0 (for overlay color) */
} analog_viz_stick_t;

typedef struct {
    float pts[ANALOG_VIZ_TRAIL_MAX][2]; /* nx, ny */
    uint8_t head;  /* next write index */
    uint8_t count; /* number of valid points (<= ANALOG_VIZ_TRAIL_MAX) */
} analog_viz_trail_t;

/* Reset/initialize history trail. */
void analog_viz_trail_init(analog_viz_trail_t *trail);
/* Push a normalized point into history trail (ring buffer). */
void analog_viz_trail_push(analog_viz_trail_t *trail, float nx, float ny);

/* Draw full analog visualization for one stick.
 * (x,y) top-left of the drawing box, half_size is half of the square size (radius in pixels).
 * Draws: square + circle reference, crosshairs, center, normalized marker, dead-zone circle,
 * history trail and deviation-colored circle segment overlay.
 */
void analog_visualization_draw_stick(int x, int y, int half_size,
                                     const analog_viz_stick_t *stick,
                                     const analog_viz_trail_t *trail);

/* Map deviation (0=good,1=bad) to a color (green->yellow->red), alpha forced to 0xFF. */
uint32_t analog_viz_deviation_color(float deviation);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_ANALOG_VISUALIZATION_H */
