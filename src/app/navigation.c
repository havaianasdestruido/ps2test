#include <stddef.h>

#include "navigation.h"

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

    /* Exit is a held chord; everything else is edge-triggered. */
    if ((buttons & (PS2TEST_BTN_SELECT | PS2TEST_BTN_START)) ==
        (PS2TEST_BTN_SELECT | PS2TEST_BTN_START)) {
        nav->previous_buttons = buttons;
        return NAV_ACTION_EXIT;
    }

    pressed = buttons & ~nav->previous_buttons;
    nav->previous_buttons = buttons;

    if ((pressed & (PS2TEST_BTN_L1 | PS2TEST_BTN_LEFT)) != 0u) {
        action = NAV_ACTION_PORT_PREV;
    } else if ((pressed & (PS2TEST_BTN_R1 | PS2TEST_BTN_RIGHT)) != 0u) {
        action = NAV_ACTION_PORT_NEXT;
    } else if ((pressed & PS2TEST_BTN_TRIANGLE) != 0u) {
        action = NAV_ACTION_TOGGLE_RAW;
    } else if ((pressed & PS2TEST_BTN_SQUARE) != 0u) {
        action = NAV_ACTION_NEXT_LANGUAGE;
    } else if ((pressed & PS2TEST_BTN_CIRCLE) != 0u) {
        action = NAV_ACTION_TOGGLE_TITLE_SAFE;
    }

    return action;
}
