#ifndef PS2TEST_CONTROLLER_DIAGRAM_H
#define PS2TEST_CONTROLLER_DIAGRAM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Button indices for diagram (up to 16). */
enum {
    CTRL_BTN_SELECT = 0,
    CTRL_BTN_L3,
    CTRL_BTN_R3,
    CTRL_BTN_START,
    CTRL_BTN_UP,
    CTRL_BTN_RIGHT,
    CTRL_BTN_DOWN,
    CTRL_BTN_LEFT,
    CTRL_BTN_L2,
    CTRL_BTN_R2,
    CTRL_BTN_L1,
    CTRL_BTN_R1,
    CTRL_BTN_TRIANGLE,
    CTRL_BTN_CIRCLE,
    CTRL_BTN_CROSS,
    CTRL_BTN_SQUARE,
    CTRL_BTN_COUNT = 16
};

/* Bitmask per button: bit index = enum value. */
typedef struct {
    uint32_t buttons_mask; /* bit set = pressed */
} controller_diagram_state_t;

/* Draw controller diagram with 16 button circles. (x,y) is top-left origin of layout. */
void controller_diagram_draw(int x, int y, const controller_diagram_state_t *state,
                             uint32_t rgba_frame, uint32_t rgba_pressed);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_CONTROLLER_DIAGRAM_H */
