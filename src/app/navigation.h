#ifndef PS2TEST_NAVIGATION_H
#define PS2TEST_NAVIGATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Button mapping uses the PS2SDK PAD_* bits directly (see navigation.c).
 * navigation_update() takes the raw pad button word unchanged. */

typedef enum {
    NAV_ACTION_NONE = 0,
    NAV_ACTION_EXIT,
    NAV_ACTION_SCREEN_PREV,
    NAV_ACTION_SCREEN_NEXT,
    NAV_ACTION_PORT_PREV,
    NAV_ACTION_PORT_NEXT,
    NAV_ACTION_SETTINGS_PREV,
    NAV_ACTION_SETTINGS_NEXT,
    NAV_ACTION_SETTINGS_APPLY,
    NAV_ACTION_TOGGLE_RAW,
    NAV_ACTION_NEXT_LANGUAGE,
    NAV_ACTION_TOGGLE_TITLE_SAFE
} NavAction;

/* Kept deliberately small: navigation derives edge-triggered actions from a
 * button word and has no PS2SDK or hardware dependency. */
typedef struct {
    uint32_t previous_buttons;
} NavigationState;

void     navigation_init(NavigationState *nav);
NavAction navigation_update(NavigationState *nav, uint32_t buttons);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_NAVIGATION_H */
