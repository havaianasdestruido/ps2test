#include "controller_diagram.h"
#include "renderer.h"

#include <stddef.h>

typedef struct {
    int dx;
    int dy;
    int r;
} btn_pos_t;

static const btn_pos_t k_btn_pos[CTRL_BTN_COUNT] = {
    /* SELECT */ {120, 60, 8},
    /* L3     */ {90, 150, 10},
    /* R3     */ {230, 150, 10},
    /* START  */ {200, 60, 8},
    /* UP     */ {60, 70, 10},
    /* RIGHT  */ {80, 90, 10},
    /* DOWN   */ {60, 110, 10},
    /* LEFT   */ {40, 90, 10},
    /* L2     */ {40, 20, 10},
    /* R2     */ {280, 20, 10},
    /* L1     */ {40, 50, 10},
    /* R1     */ {280, 50, 10},
    /* TRIANGLE*/{260, 70, 12},
    /* CIRCLE  */{300, 110, 12},
    /* CROSS   */{260, 150, 12},
    /* SQUARE  */{220, 110, 12},
};

void controller_diagram_draw(int x, int y, const controller_diagram_state_t *state,
                             uint32_t rgba_frame, uint32_t rgba_pressed) {
    uint32_t mask = (state != NULL) ? state->buttons_mask : 0u;

    /* Draw outline frame (simple box) */
    renderer_draw_rect(x, y, 340, 190, rgba_frame);

    for (int i = 0; i < CTRL_BTN_COUNT; i++) {
        int cx = x + k_btn_pos[i].dx;
        int cy = y + k_btn_pos[i].dy;
        int r = k_btn_pos[i].r;
        int pressed = (mask >> i) & 1u;
        uint32_t col = pressed ? rgba_pressed : rgba_frame;
        renderer_draw_circle(cx, cy, r, col);
        if (pressed) {
            renderer_fill_circle(cx, cy, (r > 2) ? (r - 2) : 1, rgba_pressed);
        }
    }

}

