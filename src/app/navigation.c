#include <stddef.h>

#include "navigation.h"

/* Bit values mirror PS2SDK libpad PAD_* definitions. Keeping them local makes
 * navigation portable for host-side tests. Buttons are active-low in raw pad
 * data; app.c passes the raw word and navigation uses bit presence where the
 * constants are defined by the raw mask convention (0 = pressed). */
#define PAD_SELECT  0x0001u
#define PAD_L3      0x0002u
#define PAD_R3      0x0004u
#define PAD_START   0x0008u
#define PAD_UP      0x0010u
#define PAD_DOWN    0x0040u
#define PAD_LEFT    0x0080u
#define PAD_RIGHT   0x0020u
#define PAD_L1      0x0400u
#define PAD_R1      0x0800u
#define PAD_TRIANGLE 0x1000u
#define PAD_CIRCLE  0x2000u
#define PAD_CROSS   0x4000u
#define PAD_SQUARE  0x8000u

void navigation_init(NavigationState *nav)
{
    if (nav != NULL) {
        nav->previous_buttons = 0u;
    }
}

NavAction navigation_update(NavigationState *nav, uint32_t buttons)
{
    uint32_t pressed;
    NavAction action = NAV_ACTION_NONE;

    if (nav == NULL) {
        return NAV_ACTION_NONE;
    }

    /* Held START+SELECT chord exits from any screen. */
    /* Raw PS2 pad bits are active-low. Zero means "no controller data"; do not
     * interpret that as every button held. */
    if (buttons == 0u) {
        nav->previous_buttons = buttons;
        return NAV_ACTION_NONE;
    }

    if (((~buttons) & (PAD_SELECT | PAD_START)) ==
        (PAD_SELECT | PAD_START)) {
        nav->previous_buttons = buttons;
        return NAV_ACTION_EXIT;
    }

    /* New press = bit currently low that was high on the previous frame. */
    pressed = (~buttons) & nav->previous_buttons;
    nav->previous_buttons = buttons;

    /* L1/R1 cycle diagnostic screens; D-pad left/right switch pad port.
     * Other buttons are owned by the active screen's input handler so the
     * same button can perform different actions in different tests. */
    if ((pressed & PAD_L1) != 0u) {
        action = NAV_ACTION_SCREEN_PREV;
    } else if ((pressed & PAD_R1) != 0u) {
        action = NAV_ACTION_SCREEN_NEXT;
    } else if ((pressed & PAD_LEFT) != 0u) {
        action = NAV_ACTION_PORT_PREV;
    } else if ((pressed & PAD_RIGHT) != 0u) {
        action = NAV_ACTION_PORT_NEXT;
    }

    return action;
}
