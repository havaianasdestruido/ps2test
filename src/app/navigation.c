#include <stddef.h>

#include <pad.h>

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

    /* Held START+SELECT chord exits from any screen. */
    if ((buttons & (PAD_SELECT | PAD_START)) == (PAD_SELECT | PAD_START)) {
        nav->previous_buttons = buttons;
        return NAV_ACTION_EXIT;
    }

    pressed = buttons & ~nav->previous_buttons;
    nav->previous_buttons = buttons;

    /* L1/R1 cycle diagnostic screens; D-pad left/right switch pad port. */
    if ((pressed & PAD_L1) != 0u) {
        action = NAV_ACTION_SCREEN_PREV;
    } else if ((pressed & PAD_R1) != 0u) {
        action = NAV_ACTION_SCREEN_NEXT;
    } else if ((pressed & PAD_LEFT) != 0u) {
        action = NAV_ACTION_PORT_PREV;
    } else if ((pressed & PAD_RIGHT) != 0u) {
        action = NAV_ACTION_PORT_NEXT;
    } else if ((pressed & PAD_UP) != 0u) {
        action = NAV_ACTION_SETTINGS_PREV;
    } else if ((pressed & PAD_DOWN) != 0u) {
        action = NAV_ACTION_SETTINGS_NEXT;
    } else if ((pressed & PAD_CROSS) != 0u) {
        action = NAV_ACTION_SETTINGS_APPLY;
    } else if ((pressed & PAD_TRIANGLE) != 0u) {
        action = NAV_ACTION_TOGGLE_RAW;
    } else if ((pressed & PAD_SQUARE) != 0u) {
        action = NAV_ACTION_NEXT_LANGUAGE;
    } else if ((pressed & PAD_CIRCLE) != 0u) {
        action = NAV_ACTION_TOGGLE_TITLE_SAFE;
    }

    return action;
}
